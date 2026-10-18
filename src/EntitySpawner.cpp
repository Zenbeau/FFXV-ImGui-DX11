#include <Windows.h>
#include "globals.h"
#include "EntitySpawner.h"
#include "TrainerLog.h"
#include "TrainerLayout.h"
#include "entity_catalog.h"
#include "../ext/ImGui/imgui.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <mmsystem.h>

struct GameString
{
	char* data{};
	uint32_t reserved{};
	uint32_t flags{};
};

static_assert(sizeof(GameString) == 0x10);

enum class MonsterSpawnState
{
	Idle,
	QueuedForGameThread,
	LoadingResource,
	WaitingForCharacter,
	WaitingForActor,
	Succeeded,
	Failed
};

struct MonsterSpawnRequest
{
	std::atomic<MonsterSpawnState> state{ MonsterSpawnState::Idle };
	void* resourceHandle{};
	uint32_t requestId{ 0xFFFFFFFF };
	uintptr_t spawnedActor{};
	alignas(8) uint8_t spawnedActorReference[0x10]{};
	uintptr_t actorTeam{};
	alignas(8) uint8_t actorTeamReference[0x10]{};
	bool actorTeamConfigured{};
	bool actorTeamMemberAdded{};
	uint32_t battleTeamId{};
	uintptr_t battleTeam{};
	// Experimental preset observed on the working debug-menu Garula encounter.
	uint32_t battleParameterId{ 0x01017CD6 };
	uintptr_t ownerActor{};
	uint32_t contextId{};
	uint32_t characterEntryFixId{ 0x0100B351 };
	uint32_t parameterOverrideId{};
	uint32_t actorType{};
	std::string displayName{};
	ULONGLONG startedAt{};
	double spawnPosition[3]{};
	float spawnYaw{};
	uint8_t actorFlags{};
	std::string path{};
	std::string error{};
};

static MonsterSpawnRequest monsterSpawn{};
static SRWLOCK monsterSpawnLock = SRWLOCK_INIT;
static std::atomic<bool> spawnShutdownRequested{ false };
static bool spawnShutdownComplete{}; // Protected by monsterSpawnLock.

// Native callbacks never wait on the render thread or recursively enter setup.
struct SpawnLock
{
	bool acquired = TryAcquireSRWLockExclusive(&monsterSpawnLock) != FALSE;
	~SpawnLock() { if (acquired) ReleaseSRWLockExclusive(&monsterSpawnLock); }
};

static bool IsSpawnBusy(MonsterSpawnState state)
{
	return state == MonsterSpawnState::QueuedForGameThread ||
		state == MonsterSpawnState::LoadingResource ||
		state == MonsterSpawnState::WaitingForCharacter ||
		state == MonsterSpawnState::WaitingForActor;
}

static bool IsActorReferenceValid(void* reference)
{
	using IsValidFn = bool(__fastcall*)(void*);
	return reinterpret_cast<IsValidFn>(moduleBase + 0x63AD750)(reference);
}

static uintptr_t GetCharacterResourceManager()
{
	const uintptr_t root = *reinterpret_cast<uintptr_t*>(moduleBase + 0x45DF7B0);
	return root ? *reinterpret_cast<uintptr_t*>(root + 0x68) : 0;
}

static uintptr_t GetActorRequestManager()
{
	return *reinterpret_cast<uintptr_t*>(moduleBase + 0x45DAB20);
}

static uintptr_t GetActorManager()
{
	return *reinterpret_cast<uintptr_t*>(moduleBase + 0x45DAB78);
}

static void ReleaseCharacterResource()
{
	if (!monsterSpawn.resourceHandle)
		return;
	const uintptr_t manager = GetCharacterResourceManager();
	if (manager)
	{
		using ReleaseResourceFn = void(__fastcall*)(uintptr_t, void*);
		reinterpret_cast<ReleaseResourceFn>(moduleBase + 0x113A2A0)(manager, monsterSpawn.resourceHandle);
	}
	monsterSpawn.resourceHandle = nullptr;
}

static void ReleaseCompletedActorRequest()
{
	if (monsterSpawn.requestId == 0xFFFFFFFF)
		return;
	const uintptr_t manager = GetActorRequestManager();
	if (manager)
	{
		using ReleaseRequestFn = void(__fastcall*)(uintptr_t, uint32_t*);
		reinterpret_cast<ReleaseRequestFn>(moduleBase + 0x7F290)(manager, &monsterSpawn.requestId);
	}
	monsterSpawn.requestId = 0xFFFFFFFF;
}

static void ReleaseActorTeamReference()
{
	if (*reinterpret_cast<uint32_t*>(monsterSpawn.actorTeamReference) == 0 &&
		*reinterpret_cast<uintptr_t*>(monsterSpawn.actorTeamReference + 8) == 0)
		return;
	using MakeActorReferenceFn = void(__fastcall*)(void*, uintptr_t);
	reinterpret_cast<MakeActorReferenceFn>(moduleBase + 0x5DC4060)(
		monsterSpawn.actorTeamReference, 0);
	monsterSpawn.actorTeam = 0;
}

static void ReleaseSpawnedActorReference()
{
	if (*reinterpret_cast<uint32_t*>(monsterSpawn.spawnedActorReference) == 0 &&
		*reinterpret_cast<uintptr_t*>(monsterSpawn.spawnedActorReference + 8) == 0)
		return;
	using MakeActorReferenceFn = void(__fastcall*)(void*, uintptr_t);
	reinterpret_cast<MakeActorReferenceFn>(moduleBase + 0x5DC4060)(
		monsterSpawn.spawnedActorReference, 0);
}

static bool BeginDefaultActorTeamRequest()
{
	const uintptr_t requestManager = GetActorRequestManager();
	if (!requestManager)
		return false;

	using CreateDefaultTeamRequestFn = void* (__fastcall*)();
	using SubmitActorRequestFn = uint32_t* (__fastcall*)(uintptr_t, uint32_t*, void*, uintptr_t);

	// The engine factory owns allocation (including its native tag) and construction.
	void* request = reinterpret_cast<CreateDefaultTeamRequestFn>(moduleBase + 0x65F5290)();
	if (!request)
		return false;

	monsterSpawn.requestId = 0xFFFFFFFF;
	reinterpret_cast<SubmitActorRequestFn>(moduleBase + 0x5BA22E0)(
		requestManager, &monsterSpawn.requestId, request, 0);
	return monsterSpawn.requestId != 0xFFFFFFFF;
}

static void DestroyGameString(GameString& value)
{
	if (value.data && (value.flags & 0x01000000) != 0)
	{
		using GameFreeFn = void(__fastcall*)(void*);
		reinterpret_cast<GameFreeFn>(moduleBase + 0x2DBBB50)(value.data);
	}
	value = {};
}

static bool CompleteDefaultActorTeamSetup()
{
	const uintptr_t requestManager = GetActorRequestManager();
	if (!requestManager || monsterSpawn.requestId == 0xFFFFFFFF || !monsterSpawn.spawnedActor)
		return false;

	if (!monsterSpawn.actorTeamConfigured)
	{
		using GetRequestResultFn = uintptr_t(__fastcall*)(uintptr_t, uint32_t*);
		using CastActorTeamFn = uintptr_t(__fastcall*)(uintptr_t);
		const uintptr_t result = reinterpret_cast<GetRequestResultFn>(moduleBase + 0x5BA3B20)(
			requestManager, &monsterSpawn.requestId);
		if (!result)
		{
			monsterSpawn.error = "The game could not create the entity's ActorTeam.";
			return false;
		}

		// Promote the borrowed result to the same persistent ActorReference held
		// by SequenceActionSCActorCreate between its separate update stages.
		using MakeActorReferenceFn = void(__fastcall*)(void*, uintptr_t);
		using IsActorReferenceValidFn = bool(__fastcall*)(void*);
		using ResolveActorReferenceFn = uintptr_t(__fastcall*)(void*);
		reinterpret_cast<MakeActorReferenceFn>(moduleBase + 0x5DC4060)(
			monsterSpawn.actorTeamReference, result);
		if (!reinterpret_cast<IsActorReferenceValidFn>(moduleBase + 0x63AD750)(
			monsterSpawn.actorTeamReference))
			return false;
		uintptr_t canonicalTeamActor = 0;
		const uintptr_t teamControlBlock = *reinterpret_cast<uintptr_t*>(monsterSpawn.actorTeamReference + 8);
		if (teamControlBlock)
			canonicalTeamActor = *reinterpret_cast<uintptr_t*>(teamControlBlock + 8);
		else
			canonicalTeamActor = reinterpret_cast<ResolveActorReferenceFn>(moduleBase + 0x5DC4140)(
				monsterSpawn.actorTeamReference);
		const uintptr_t actorTeam = canonicalTeamActor
			? reinterpret_cast<CastActorTeamFn>(moduleBase + 0x7582E20)(canonicalTeamActor)
			: 0;
		if (!actorTeam)
			return false;
		monsterSpawn.actorTeam = actorTeam;

		using MakeStringFn = GameString * (__fastcall*)(GameString*, const char*);
		using ConfigureActorTeamFn = void(__fastcall*)(uintptr_t, GameString*, GameString*, bool, uint32_t, uint32_t);
		GameString teamName{};
		GameString teamType{};
		reinterpret_cast<MakeStringFn>(moduleBase + 0x5BC5410)(&teamName, "NOTEAM");
		reinterpret_cast<MakeStringFn>(moduleBase + 0x5BC5410)(&teamType, "NOTYPE");
		reinterpret_cast<ConfigureActorTeamFn>(moduleBase + 0x1004D0)(
			actorTeam, &teamName, &teamType, false, 0x0101BC10, 0x0101BC11);
		DestroyGameString(teamType);
		DestroyGameString(teamName);

		const uintptr_t teamVtable = *reinterpret_cast<uintptr_t*>(actorTeam);
		if (!teamVtable)
			return false;
		using SetTeamTacticsFn = void(__fastcall*)(uintptr_t, uint32_t);
		using ActivateTeamFn = bool(__fastcall*)(uintptr_t);
		const auto setTeamTactics = reinterpret_cast<SetTeamTacticsFn>(
			*reinterpret_cast<uintptr_t*>(teamVtable + 0x1098));
		const auto activateTeam = reinterpret_cast<ActivateTeamFn>(
			*reinterpret_cast<uintptr_t*>(teamVtable + 0x10A8));
		if (!setTeamTactics || !activateTeam)
			return false;
		setTeamTactics(actorTeam, 0x0100D9E4);
		if (activateTeam(actorTeam))
			*reinterpret_cast<uint8_t*>(actorTeam + 0x1B69) = 0;
		monsterSpawn.actorTeamConfigured = true;
		TrainerLog::Write("Spawn stage: ActorTeam configured.");
		return false; // Separate ActorTeam configuration from membership setup.
	}

	// ActorTeam membership and battle membership are different native systems.
	// +A1D0290 uses this virtual helper, not +626DC90 on the ActorTeam actor.
	if (!monsterSpawn.actorTeamMemberAdded)
	{
		const uintptr_t teamVtable = *reinterpret_cast<uintptr_t*>(monsterSpawn.actorTeam);
		using AddGroupMemberFn = void(__fastcall*)(uintptr_t, uintptr_t);
		const auto addGroupMember = teamVtable
			? reinterpret_cast<AddGroupMemberFn>(*reinterpret_cast<uintptr_t*>(teamVtable + 0x1068))
			: nullptr;
		if (!addGroupMember)
		{
			monsterSpawn.error = "ActorTeam membership helper is unavailable.";
			return false;
		}
		addGroupMember(monsterSpawn.actorTeam, monsterSpawn.spawnedActor); // +100610
		using StartGroupFn = void(__fastcall*)(uintptr_t);
		reinterpret_cast<StartGroupFn>(moduleBase + 0x5E08F50)(monsterSpawn.actorTeam);
		monsterSpawn.actorTeamMemberAdded = true;
		TrainerLog::Write("Spawn stage: native group membership started.");
		return false; // Match native group setup followed by a later battle-assignment stage.
	}

	const uintptr_t actorVtable = *reinterpret_cast<uintptr_t*>(monsterSpawn.spawnedActor);
	using GetTeamComponentFn = uintptr_t(__fastcall*)(uintptr_t);
	const auto getTeamComponent = actorVtable
		? reinterpret_cast<GetTeamComponentFn>(*reinterpret_cast<uintptr_t*>(actorVtable + 0xAF0))
		: nullptr;
	const uintptr_t teamComponent = getTeamComponent ? getTeamComponent(monsterSpawn.spawnedActor) : 0;
	if (!teamComponent)
		return false;
	const uintptr_t componentVtable = *reinterpret_cast<uintptr_t*>(teamComponent);
	if (!componentVtable)
		return false;
	using SetBattleTeamFn = void(__fastcall*)(uintptr_t, uint32_t);
	using FinalizeBattleTeamFn = void(__fastcall*)(uintptr_t);
	using GetBattleTeamIdFn = uint32_t(__fastcall*)(uintptr_t);
	const auto setBattleTeam = reinterpret_cast<SetBattleTeamFn>(
		*reinterpret_cast<uintptr_t*>(componentVtable + 0x38));
	const auto finalizeBattleTeam = reinterpret_cast<FinalizeBattleTeamFn>(
		*reinterpret_cast<uintptr_t*>(componentVtable + 0x60));
	const auto getBattleTeamId = reinterpret_cast<GetBattleTeamIdFn>(
		*reinterpret_cast<uintptr_t*>(componentVtable + 0x68));
	if (!setBattleTeam || !finalizeBattleTeam || !getBattleTeamId)
		return false;
	// A fresh actor should have no battle membership. Reassignment requires
	// native removal/accounting, so do not silently leave it in two battles.
	if (getBattleTeamId(teamComponent) != 0)
	{
		monsterSpawn.error = "Created actor already belongs to a battle; reassignment was not attempted.";
		return false;
	}

	using GetManagerFn = uintptr_t(__fastcall*)();
	using ResolveBattleFn = uintptr_t(__fastcall*)(uintptr_t, uint32_t);
	const uintptr_t battleManager = reinterpret_cast<GetManagerFn>(moduleBase + 0x6084550)();
	if (!battleManager)
		return false;
	const auto resolveBattle = reinterpret_cast<ResolveBattleFn>(moduleBase + 0x6270220);
	if (!monsterSpawn.battleTeam)
	{
		// +15D2C50 uses this context, native key generator, and full wrapper.
		// The ActorTeam request ticket is never a battle lookup key.
		const uintptr_t context = reinterpret_cast<GetManagerFn>(moduleBase + 0x5F34990)();
		if (!context)
			return false;
		using NextBattleIdFn = uint32_t(__fastcall*)(uintptr_t);
		for (unsigned attempt = 0; attempt < 32 && !monsterSpawn.battleTeamId; ++attempt)
		{
			const uint32_t candidate = reinterpret_cast<NextBattleIdFn>(
				moduleBase + 0x90D7760)(context);
			if (candidate && !resolveBattle(battleManager, candidate))
				monsterSpawn.battleTeamId = candidate;
		}
		if (!monsterSpawn.battleTeamId)
		{
			monsterSpawn.error = "Could not obtain an unused native battle key.";
			return false;
		}
		alignas(16) const float battlePosition[4]{
			static_cast<float>(monsterSpawn.spawnPosition[0]),
			static_cast<float>(monsterSpawn.spawnPosition[1]),
			static_cast<float>(monsterSpawn.spawnPosition[2]), 1.0f
		};
		using CreateBattleFn = uintptr_t(__fastcall*)(uintptr_t, uint32_t, uint32_t,
			const float*, float, float);
		// Experimental encounter bounds: captured Garula regions had radii
		// 60/45 and a common 100-unit vertical extent. Native preset supplies
		// the inner-region margin; no actor aggression bits are forced here.
		monsterSpawn.battleTeam = reinterpret_cast<CreateBattleFn>(moduleBase + 0x90D7280)(
			context, monsterSpawn.battleTeamId, monsterSpawn.battleParameterId,
			battlePosition, 60.0f, 100.0f);
		if (!monsterSpawn.battleTeam)
		{
			monsterSpawn.error = "Native battle creation failed.";
			return false;
		}
		TrainerLog::Write("Spawn stage: native battle created; preset=%08X.", monsterSpawn.battleParameterId);
	}
	const uintptr_t associationTeam = resolveBattle(battleManager, monsterSpawn.battleTeamId);
	if (!associationTeam || associationTeam != monsterSpawn.battleTeam ||
		*reinterpret_cast<uint32_t*>(associationTeam + 4) != monsterSpawn.battleTeamId)
	{
		monsterSpawn.error = "Native battle lookup did not return the newly created battle.";
		return false;
	}
	// This is the battle record, never the ActorTeam actor that crashed here.
	const uintptr_t memberArray = *reinterpret_cast<uintptr_t*>(associationTeam + 0xB8);
	const uint32_t memberCount = *reinterpret_cast<uint32_t*>(associationTeam + 0xC0);
	MEMORY_BASIC_INFORMATION memoryInfo{};
	if (memberCount > 0x10000 || (memberCount && (!memberArray ||
		!VirtualQuery(reinterpret_cast<void*>(memberArray), &memoryInfo, sizeof(memoryInfo)) ||
		memoryInfo.State != MEM_COMMIT || (memoryInfo.Protect & (PAGE_NOACCESS | PAGE_GUARD)))))
	{
		monsterSpawn.error = "Native battle member array is invalid.";
		return false;
	}

	using GetParametersFn = uintptr_t(__fastcall*)(uintptr_t, uint32_t);
	const uintptr_t parameters = reinterpret_cast<GetParametersFn>(moduleBase + 0x252260)(
		battleManager, *reinterpret_cast<uint32_t*>(associationTeam + 0x458));
	if (!parameters)
	{
		monsterSpawn.error = "Native battle parameters are unavailable.";
		return false;
	}
	using GetActorRuntimeIdFn = uint32_t(__fastcall*)(uintptr_t);
	const uint32_t runtimeId = reinterpret_cast<GetActorRuntimeIdFn>(
		moduleBase + 0x5BF9AE0)(monsterSpawn.spawnedActor);
	if (!runtimeId)
	{
		monsterSpawn.error = "Created actor has no native registration ID.";
		return false;
	}

	// +15ECD10 obtains these settings from the battle preset, not actor+128
	// (which was null on the working Garula). Initialize all other fields using
	// the native constructor, preserving its -1/sentinel/default values.
	alignas(16) uint8_t teamCharacterConfig[0x78]{};
	using ConstructMemberConfigFn = void(__fastcall*)(void*);
	reinterpret_cast<ConstructMemberConfigFn>(moduleBase + 0x626D420)(teamCharacterConfig);
	memcpy(teamCharacterConfig + 0x44, reinterpret_cast<void*>(parameters + 0x10), 0x10);
	const uintptr_t parameterManager = reinterpret_cast<GetManagerFn>(moduleBase + 0x6285270)();
	using ResolveAiPathFn = uintptr_t(__fastcall*)(uintptr_t, uint32_t);
	*reinterpret_cast<uintptr_t*>(teamCharacterConfig + 0x58) =
		reinterpret_cast<ResolveAiPathFn>(moduleBase + 0x6402AF0)(
			parameterManager, *reinterpret_cast<uint32_t*>(parameters + 0x0C));

	alignas(16) uint8_t actorReference[0x10]{};
	using MakeActorReferenceFn = void(__fastcall*)(void*, uintptr_t);
	using AddActorToBattleFn = bool(__fastcall*)(uintptr_t, void*, bool, int32_t, bool);
	reinterpret_cast<MakeActorReferenceFn>(moduleBase + 0x5DC4060)(
		actorReference, monsterSpawn.spawnedActor);
	// +626DC90 consumes this temporary reference, including on failure.
	const bool added = reinterpret_cast<AddActorToBattleFn>(moduleBase + 0x626DC90)(
		associationTeam, actorReference, false, -1, false);
	if (added)
	{
		using RegisterActorWithBattleFn = void(__fastcall*)(uintptr_t, uint32_t, void*);
		reinterpret_cast<RegisterActorWithBattleFn>(moduleBase + 0x6287650)(
			associationTeam, runtimeId, teamCharacterConfig);
		setBattleTeam(teamComponent, monsterSpawn.battleTeamId);
		finalizeBattleTeam(teamComponent);
	}
	// Release the temporary configuration's embedded reference after copying.
	reinterpret_cast<MakeActorReferenceFn>(moduleBase + 0x5DC4060)(teamCharacterConfig + 0x68, 0);
	if (!added || getBattleTeamId(teamComponent) != monsterSpawn.battleTeamId)
	{
		monsterSpawn.error = "Native battle membership did not complete.";
		return false;
	}
	return true;
}

static void FinishMonsterSpawn(MonsterSpawnState state, const char* error = nullptr, bool releaseRequest = true)
{
	if (releaseRequest)
		ReleaseCompletedActorRequest();
	ReleaseCharacterResource();
	if (state == MonsterSpawnState::Failed)
	{
		ReleaseActorTeamReference();
		ReleaseSpawnedActorReference();
		monsterSpawn.spawnedActor = 0;
	}
	monsterSpawn.error = error ? error : "";
	TrainerLog::Write("Spawn finished: state=%u; battle=%u.",
		static_cast<unsigned>(state), monsterSpawn.battleTeamId != 0);
	monsterSpawn.state.store(state, std::memory_order_release);
}

static std::string MakeCharacterEntryPath(const char* monsterId)
{
	if (!monsterId)
		return {};
	std::string id(monsterId);
	if (id.find('/') != std::string::npos)
		return id;
	if (id.size() < 5)
		return {};
	return "character/" + id.substr(0, 2) + "/" + id.substr(0, 4) + "/entry/" + id + ".ebex";
}

static bool QueueMonsterSpawn(const char* monsterId, uint32_t characterEntryFixId,
	const char* displayName, uint32_t parameterOverrideId)
{
	SpawnLock lock;
	if (!lock.acquired || spawnShutdownRequested.load(std::memory_order_acquire))
		return false;
	const MonsterSpawnState state = monsterSpawn.state.load(std::memory_order_acquire);
	if (IsSpawnBusy(state))
		return false;

	monsterSpawn.spawnedActor = 0;
	monsterSpawn.actorTeam = 0;
	monsterSpawn.actorTeamConfigured = false;
	monsterSpawn.actorTeamMemberAdded = false;
	monsterSpawn.battleTeamId = 0;
	monsterSpawn.battleTeam = 0;
	monsterSpawn.ownerActor = 0;
	monsterSpawn.contextId = 0;
	monsterSpawn.actorFlags = 0;
	monsterSpawn.characterEntryFixId = characterEntryFixId;
	monsterSpawn.parameterOverrideId = parameterOverrideId;
	monsterSpawn.displayName = displayName ? displayName : "Custom entity";
	monsterSpawn.actorType = 0;
	monsterSpawn.error.clear();
	monsterSpawn.path = MakeCharacterEntryPath(monsterId);
	if (monsterSpawn.path.empty())
	{
		monsterSpawn.error = "Enter an ID such as mf00_000_goblin, or a full CharacterEntry path.";
		monsterSpawn.state.store(MonsterSpawnState::Failed, std::memory_order_release);
		return false;
	}
	monsterSpawn.state.store(MonsterSpawnState::QueuedForGameThread, std::memory_order_release);
	TrainerLog::Write("Spawn queued: entry=%08X; override=%08X.", characterEntryFixId, parameterOverrideId);
	return true;
}

static bool BeginMonsterSpawnOnGameThread()
{
	// Native releases belong on the update thread, not the ImGui/render thread.
	ReleaseActorTeamReference();
	ReleaseCompletedActorRequest();
	ReleaseSpawnedActorReference();
	const uintptr_t resourceManager = GetCharacterResourceManager();
	if (!resourceManager)
	{
		monsterSpawn.error = "Character resource manager is unavailable.";
		monsterSpawn.state.store(MonsterSpawnState::Failed, std::memory_order_release);
		return false;
	}

	using MakeStringFn = GameString * (__fastcall*)(GameString*, const char*);
	using RequestResourceFn = void* (__fastcall*)(uintptr_t, GameString*, bool, bool);
	using GameFreeFn = void(__fastcall*)(void*);
	GameString path{};
	reinterpret_cast<MakeStringFn>(moduleBase + 0x5BC5410)(&path, monsterSpawn.path.c_str());
	monsterSpawn.resourceHandle = reinterpret_cast<RequestResourceFn>(moduleBase + 0x1139C50)(resourceManager, &path, false, false);
	if (path.data && (path.flags & 0x01000000) != 0)
		reinterpret_cast<GameFreeFn>(moduleBase + 0x2DBBB50)(path.data);

	if (!monsterSpawn.resourceHandle)
	{
		monsterSpawn.error = "The CharacterEntry resource request could not be created.";
		monsterSpawn.state.store(MonsterSpawnState::Failed, std::memory_order_release);
		return false;
	}
	monsterSpawn.startedAt = GetTickCount64();
	monsterSpawn.state.store(MonsterSpawnState::LoadingResource, std::memory_order_release);
	return true;
}

static bool FindEntitySpawnGround(double* position)
{
	// SceneControl placement (+151E400) uses this complete ground-query helper.
	// It accepts double world coordinates and returns float coordinates relative
	// to the floating origin at +45DF838. The temporary GameString is consumed.
	using GroundPositionFn = bool(__fastcall*)(const double*, float*, float, float,
		float, uintptr_t, GameString*, uint32_t, const uint32_t*, bool);
	alignas(16) float hit[4]{};
	GameString surfaceFilter{};
	const uint32_t collisionMask = 0x04386208;
	const bool found = reinterpret_cast<GroundPositionFn>(moduleBase + 0x84A830)(
		position, hit, 2.0f, 12.0f, -1.0f, 0, &surfaceFilter,
		0xFFFFFFFF, &collisionMask, false);
	if (!found)
		return false;
	const auto origin = reinterpret_cast<const double*>(moduleBase + 0x45DF838);
	for (int i = 0; i < 3; ++i)
	{
		const double coordinate = origin[i] + static_cast<double>(hit[i]);
		if (!std::isfinite(coordinate))
			return false;
		position[i] = coordinate;
	}
	return true;
}

static void QueueLoadedMonster(void* characterEntry)
{
	using ActorTypeFn = uint32_t(__fastcall*)(uint32_t);
	using GetCurrentPlayerActorFn = uintptr_t(__fastcall*)(uintptr_t);
	using GetActorContextFn = uint32_t(__fastcall*)(uintptr_t);
	using GetActorPositionFn = double* (__fastcall*)(uintptr_t, double*);
	using GetActorRotationFn = float* (__fastcall*)(uintptr_t, float*);

	const uint32_t actorType = reinterpret_cast<ActorTypeFn>(moduleBase + 0x1138930)(
		*reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(characterEntry) + 0x4C));
	if (actorType == 0x19)
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed, "Unsupported CharacterEntry actor type.", false);
		return;
	}

	const uintptr_t actorManager = GetActorManager();
	if (!actorManager)
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed, "Actor manager is unavailable.", false);
		return;
	}
	const uintptr_t ownerActor = actorManager
		? reinterpret_cast<GetCurrentPlayerActorFn>(moduleBase + 0x5BAFCC0)(actorManager)
		: 0;
	if (!ownerActor)
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed, "Current player actor is unavailable.", false);
		return;
	}
	const uint32_t contextId = reinterpret_cast<GetActorContextFn>(moduleBase + 0x79E9150)(ownerActor);
	monsterSpawn.ownerActor = ownerActor;
	monsterSpawn.contextId = contextId;
	monsterSpawn.actorType = actorType;

	const uintptr_t ownerVtable = *reinterpret_cast<uintptr_t*>(ownerActor);
	const auto getOwnerPosition = ownerVtable
		? reinterpret_cast<GetActorPositionFn>(*reinterpret_cast<uintptr_t*>(ownerVtable + 0x190))
		: nullptr;
	const auto getOwnerRotation = ownerVtable
		? reinterpret_cast<GetActorRotationFn>(*reinterpret_cast<uintptr_t*>(ownerVtable + 0x1B0))
		: nullptr;
	alignas(16) double ownerPosition[4]{};
	alignas(16) float ownerRotation[4]{ 0.0f, 0.0f, 0.0f, 1.0f };
	if (!getOwnerPosition || !getOwnerPosition(ownerActor, ownerPosition))
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed, "Current player actor has no position transform.", false);
		return;
	}
	if (getOwnerRotation)
		getOwnerRotation(ownerActor, ownerRotation);
	if (!std::isfinite(ownerPosition[0]) || !std::isfinite(ownerPosition[1]) ||
		!std::isfinite(ownerPosition[2]))
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed, "Current player actor position is invalid.", false);
		return;
	}
	float yaw = viewAngles ? *reinterpret_cast<float*>(viewAngles) : 0.0f;
	if (!std::isfinite(yaw))
		yaw = 0.0f;

	alignas(16) double position[4]{
		ownerPosition[0] - std::sin(yaw) * 6.0,
		ownerPosition[1],
		ownerPosition[2] - std::cos(yaw) * 6.0,
		1.0
	};
	if (!FindEntitySpawnGround(position))
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed,
			"No ground found nearby. Move to an open area and try again.", false);
		return;
	}
	monsterSpawn.spawnPosition[0] = position[0];
	monsterSpawn.spawnPosition[1] = position[1];
	monsterSpawn.spawnPosition[2] = position[2];
	monsterSpawn.spawnYaw = yaw;
	// Match the native +5C55160 request construction without borrowing its
	// caller-owned ticket at actor+2060. The request manager performs creation,
	// resource completion and registration through its own staged lifecycle.
	const uintptr_t requestManager = GetActorRequestManager();
	if (!requestManager)
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed, "Entity creation is unavailable.", false);
		return;
	}
	using AllocateRequestFn = void* (__fastcall*)(size_t, uint32_t);
	void* storage = reinterpret_cast<AllocateRequestFn>(moduleBase + 0x890F310)(0x150, 0x78);
	if (!storage)
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed, "Could not allocate the entity request.", false);
		return;
	}
	alignas(8) uint8_t sourceReference[0x10]{};
	const float spawnScale = 1.0f;
	using ConstructCharacterRequestFn = void* (__fastcall*)(void*, void*, uint32_t,
		uint32_t, const double*, const float*, const float*, uint32_t, uint32_t, void*);
	void* request = reinterpret_cast<ConstructCharacterRequestFn>(moduleBase + 0x61B54D0)(
		storage, characterEntry, actorType, contextId, position, ownerRotation,
		&spawnScale, monsterSpawn.parameterOverrideId, 0, sourceReference);
	if (!request)
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed, "Could not construct the entity request.", false);
		return;
	}
	// Arg8 initializes request+0x60. The native ecology spawner fills this
	// same field from its character record+0x148. Use the parameter-row ID,
	// which resolves the Rogue name and stats, rather than a name-table key.
	// Native helper +5C55160 clears these two optional request flags.
	*reinterpret_cast<uint16_t*>(reinterpret_cast<uintptr_t>(request) + 0x6D) = 0;
	using SubmitActorRequestFn = uint32_t* (__fastcall*)(uintptr_t, uint32_t*, void*, uintptr_t);
	monsterSpawn.requestId = 0xFFFFFFFF;
	reinterpret_cast<SubmitActorRequestFn>(moduleBase + 0x5BA22E0)(
		requestManager, &monsterSpawn.requestId, request, 0);
	if (monsterSpawn.requestId == 0xFFFFFFFF)
	{
		FinishMonsterSpawn(MonsterSpawnState::Failed, "Could not queue the entity.", false);
		return;
	}
	monsterSpawn.startedAt = GetTickCount64();
	monsterSpawn.state.store(MonsterSpawnState::WaitingForCharacter, std::memory_order_release);
}

static void UpdateMonsterSpawnRequest()
{
	const MonsterSpawnState state = monsterSpawn.state.load(std::memory_order_acquire);
	if (state == MonsterSpawnState::WaitingForCharacter)
	{
		const uintptr_t manager = GetActorRequestManager();
		using CheckRequestFn = bool(__fastcall*)(uintptr_t, uint32_t*);
		if (!manager || !reinterpret_cast<CheckRequestFn>(moduleBase + 0x5BA2920)(
			manager, &monsterSpawn.requestId))
		{
			FinishMonsterSpawn(MonsterSpawnState::Failed, "The entity request is no longer available.");
			return;
		}
		if (!reinterpret_cast<CheckRequestFn>(moduleBase + 0x5BA30E0)(manager, &monsterSpawn.requestId))
		{
			if (GetTickCount64() - monsterSpawn.startedAt > 15000)
				// +7F290 cancels a queued/incomplete native request before release.
				FinishMonsterSpawn(MonsterSpawnState::Failed, "Timed out creating the entity.");
			return;
		}
		using GetRequestResultFn = uintptr_t(__fastcall*)(uintptr_t, uint32_t*);
		const uintptr_t result = reinterpret_cast<GetRequestResultFn>(moduleBase + 0x5BA3B20)(
			manager, &monsterSpawn.requestId);
		if (!result)
		{
			FinishMonsterSpawn(MonsterSpawnState::Failed, "The game could not create this entity.");
			return;
		}
		using MakeActorReferenceFn = void(__fastcall*)(void*, uintptr_t);
		reinterpret_cast<MakeActorReferenceFn>(moduleBase + 0x5DC4060)(
			monsterSpawn.spawnedActorReference, result);
		if (!IsActorReferenceValid(monsterSpawn.spawnedActorReference))
		{
			FinishMonsterSpawn(MonsterSpawnState::Failed, "The created entity reference is no longer valid.");
			return;
		}
		const uintptr_t control = *reinterpret_cast<uintptr_t*>(monsterSpawn.spawnedActorReference + 8);
		using ResolveActorReferenceFn = uintptr_t(__fastcall*)(void*);
		monsterSpawn.spawnedActor = control ? *reinterpret_cast<uintptr_t*>(control + 8) :
			reinterpret_cast<ResolveActorReferenceFn>(moduleBase + 0x5DC4140)(monsterSpawn.spawnedActorReference);
		ReleaseCompletedActorRequest();
		if (!monsterSpawn.spawnedActor)
		{
			FinishMonsterSpawn(MonsterSpawnState::Failed, "The created entity is unavailable.");
			return;
		}
		monsterSpawn.actorFlags = *reinterpret_cast<uint8_t*>(monsterSpawn.spawnedActor + 0x11F);
		if (monsterSpawn.actorType != 1)
		{
			FinishMonsterSpawn(MonsterSpawnState::Succeeded);
			return;
		}
		if (!BeginDefaultActorTeamRequest())
		{
			FinishMonsterSpawn(MonsterSpawnState::Failed, "Could not prepare the entity for battle.");
			return;
		}
		monsterSpawn.startedAt = GetTickCount64();
		monsterSpawn.state.store(MonsterSpawnState::WaitingForActor, std::memory_order_release);
		return;
	}
	if (state == MonsterSpawnState::LoadingResource)
	{
		void* characterEntry = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(monsterSpawn.resourceHandle) + 8);
		if (characterEntry)
		{
			QueueLoadedMonster(characterEntry);
			return;
		}
		if (GetTickCount64() - monsterSpawn.startedAt > 15000)
			FinishMonsterSpawn(MonsterSpawnState::Failed, "Timed out loading CharacterEntry.", false);
		return;
	}
	if (state == MonsterSpawnState::WaitingForActor)
	{
		if (!monsterSpawn.spawnedActor || !IsActorReferenceValid(monsterSpawn.spawnedActorReference) ||
			(monsterSpawn.actorTeamConfigured && !IsActorReferenceValid(monsterSpawn.actorTeamReference)))
		{
			FinishMonsterSpawn(MonsterSpawnState::Failed, "Created actor or team was lost before battle registration.");
			return;
		}

		const uintptr_t requestManager = GetActorRequestManager();
		using IsRequestCompleteFn = bool(__fastcall*)(uintptr_t, uint32_t*);
		if (requestManager && monsterSpawn.requestId != 0xFFFFFFFF &&
			reinterpret_cast<IsRequestCompleteFn>(moduleBase + 0x5BA2920)(requestManager, &monsterSpawn.requestId) &&
			reinterpret_cast<IsRequestCompleteFn>(moduleBase + 0x5BA30E0)(requestManager, &monsterSpawn.requestId))
		{
			if (CompleteDefaultActorTeamSetup())
			{
				monsterSpawn.actorFlags = *reinterpret_cast<uint8_t*>(monsterSpawn.spawnedActor + 0x11F);
				FinishMonsterSpawn(MonsterSpawnState::Succeeded);
				return;
			}
			if (!monsterSpawn.error.empty())
			{
				const std::string error = monsterSpawn.error;
				FinishMonsterSpawn(MonsterSpawnState::Failed, error.c_str());
				return;
			}
		}
		if (GetTickCount64() - monsterSpawn.startedAt > 15000)
		{
			FinishMonsterSpawn(MonsterSpawnState::Failed,
				monsterSpawn.actorTeamConfigured
					? "Timed out waiting for native group/battle membership."
					: "Timed out creating/configuring the monster's native ActorTeam.");
		}
		return;
	}
}

extern "C" void ProcessMonsterSpawnOnGameThread()
{
	SpawnLock lock;
	if (!lock.acquired)
		return;
	if (spawnShutdownRequested.load(std::memory_order_acquire))
	{
		if (!spawnShutdownComplete)
		{
			ReleaseCompletedActorRequest();
			ReleaseCharacterResource();
			ReleaseActorTeamReference();
			ReleaseSpawnedActorReference();
			monsterSpawn.spawnedActor = 0;
			monsterSpawn.state.store(MonsterSpawnState::Idle, std::memory_order_release);
			spawnShutdownComplete = true;
			TrainerLog::Write("Spawn shutdown: native request and references released on update callback.");
		}
		return;
	}
	const MonsterSpawnState state = monsterSpawn.state.load(std::memory_order_acquire);
	if (state == MonsterSpawnState::QueuedForGameThread)
		BeginMonsterSpawnOnGameThread();
	else if (state == MonsterSpawnState::LoadingResource || state == MonsterSpawnState::WaitingForCharacter ||
		state == MonsterSpawnState::WaitingForActor)
		UpdateMonsterSpawnRequest();
	const MonsterSpawnState next = monsterSpawn.state.load(std::memory_order_acquire);
	if (state != next)
		TrainerLog::Write("Spawn transition: %u -> %u.", static_cast<unsigned>(state), static_cast<unsigned>(next));
}

bool PrepareEntitySpawnerShutdown()
{
	spawnShutdownRequested.store(true, std::memory_order_release);
	SpawnLock lock;
	if (!lock.acquired)
		return false;
	// Nothing native to release on a trainer that never spawned anything.
	if (!IsSpawnBusy(monsterSpawn.state.load(std::memory_order_acquire)) &&
		monsterSpawn.requestId == 0xFFFFFFFF && !monsterSpawn.resourceHandle &&
		!*reinterpret_cast<uint32_t*>(monsterSpawn.spawnedActorReference) &&
		!*reinterpret_cast<uintptr_t*>(monsterSpawn.spawnedActorReference + 8) &&
		!*reinterpret_cast<uint32_t*>(monsterSpawn.actorTeamReference) &&
		!*reinterpret_cast<uintptr_t*>(monsterSpawn.actorTeamReference + 8))
		spawnShutdownComplete = true;
	return spawnShutdownComplete;
}

void RenderEntitySpawnerTab(float scale, HINSTANCE dll_handle)
{
	static int selectedEntity = [] {
		for (int i = 0; i < IM_ARRAYSIZE(kEntityCatalog); ++i)
			if (std::strcmp(kEntityCatalog[i].path,
				"character/mf/mf00/entry/mf00_000_goblin.ebex") == 0) return i;
		return 0;
	}();
	static int category = 0;
	static bool includeVariants = false;
	static ImGuiTextFilter entityFilter;
	struct Status { MonsterSpawnState state{}; std::string name, error; };
	static Status status;
	if (TryAcquireSRWLockShared(&monsterSpawnLock))
	{
		status.state = monsterSpawn.state.load(std::memory_order_acquire);
		status.name = monsterSpawn.displayName;
		status.error = monsterSpawn.error;
		ReleaseSRWLockShared(&monsterSpawnLock);
	}
	const MonsterSpawnState spawnState = status.state;
	const bool busy = IsSpawnBusy(spawnState);

	ImGui::TextUnformatted("Spawn an entity");
	ImGui::TextDisabled("Choose an entry, then spawn it near your character.");
	ImGui::TextWrapped("Warning: entity spawning has not been fully tested. Some entries may crash the game or behave unexpectedly.");
	static const char* categoryChoices[] = {
		"All entities", "Monsters", "Daemons", "Soldiers", "Bosses",
		"Other enemies", "Wildlife", "People", "Story characters",
		"Objects", "Equipment"
	};
	ImGui::SetNextItemWidth(220.0f * scale);
	TrainerLayout::RememberedCombo("Category", &category, categoryChoices, IM_ARRAYSIZE(categoryChoices));
	ImGui::SameLine();
	ImGui::Checkbox("Show story and DLC variants", &includeVariants);
	entityFilter.Draw("Search names or IDs", 340.0f * scale);
	std::vector<int> visibleEntities;
	visibleEntities.reserve(IM_ARRAYSIZE(kEntityCatalog));
	for (int i = 0; i < IM_ARRAYSIZE(kEntityCatalog); ++i)
	{
		const auto& entry = kEntityCatalog[i];
		if (category > 0 && entry.category != category - 1) continue;
		if (!includeVariants && entry.special) continue;
		if (entityFilter.IsActive())
		{
			std::string keywords = std::string(entry.name) + " " + entry.id + " " + entry.path;
			if (!entityFilter.PassFilter(keywords.c_str())) continue;
		}
		visibleEntities.push_back(i);
	}
	ImGui::TextDisabled("%d entries", static_cast<int>(visibleEntities.size()));
	if (ImGui::BeginChild("Entity list", ImVec2(0, 440.0f * scale), true))
	{
		ImGuiListClipper clipper;
		clipper.Begin(static_cast<int>(visibleEntities.size()));
		while (clipper.Step())
			for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
			{
				const int index = visibleEntities[row];
				ImGui::PushID(index);
				if (ImGui::Selectable(kEntityCatalog[index].name, selectedEntity == index))
				{
					selectedEntity = index;
				}
				ImGui::PopID();
			}
	}
	ImGui::EndChild();
	const CatalogEntity& selected = kEntityCatalog[selectedEntity];
	ImGui::Text("Selected: %s", selected.name);
	if (std::strcmp(selected.path,
		"character/bo/bo10/entry/bo10_000_garuda.ebex") == 0 ||
		std::strcmp(selected.path,
		"character/bo/bo10/entry/bo10_000ex_garuda.ebex") == 0 ||
		std::strcmp(selected.path,
		"character/sm/sm40/entry/sm40_000_newgaruda.ebex") == 0)
		ImGui::TextWrapped("Garuda uses her quest arena during some attacks and may leave this area.");
	if (std::strcmp(selected.path,
		"character/nh/nh04/entry/nh04_010_player.ebex") == 0)
		ImGui::TextWrapped("Warning: this Player entry (Luna) has been reported to crash the game when spawned.");

	if (busy)
		ImGui::BeginDisabled();
	if (ImGui::Button("Spawn selected entity"))
	{
		if (QueueMonsterSpawn(selected.path, selected.fixId, selected.name, selected.parameterOverrideId))
			PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
	}
	if (busy)
		ImGui::EndDisabled();

	switch (spawnState)
	{
	case MonsterSpawnState::Idle: ImGui::TextUnformatted("Ready."); break;
	case MonsterSpawnState::QueuedForGameThread: ImGui::TextUnformatted("Preparing spawn..."); break;
	case MonsterSpawnState::LoadingResource: ImGui::TextUnformatted("Loading entity..."); break;
	case MonsterSpawnState::WaitingForCharacter: ImGui::TextUnformatted("Creating entity..."); break;
	case MonsterSpawnState::WaitingForActor: ImGui::TextUnformatted("Finishing spawn..."); break;
	case MonsterSpawnState::Succeeded:
		ImGui::Text("Spawned %s.", status.name.c_str());
		break;
	case MonsterSpawnState::Failed: ImGui::TextWrapped("Spawn failed: %s", status.error.c_str()); break;
	}
}
