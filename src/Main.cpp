#define WIN32_LEAN_AND_MEAN
#include "TrainerLog.h"
#include "../ext/MinHook/MinHook.h"
#if _WIN64 
#pragma comment(lib, "../ext/MinHook/libMinHook.x64.lib")
#else
#pragma comment(lib, "../ext/MinHook/libMinHook.x86.lib")
#endif

#include "../ext/ImGui/imgui.h"
#include "../ext/ImGui/imgui_internal.h"
#include "../ext/ImGui/imgui_impl_win32.h"
#include "../ext/ImGui/imgui_impl_dx11.h"
#include <d3d11.h>
#pragma comment(lib, "d3d11.lib")

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <Xinput.h>
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

#include <Windows.h>
#include <TlHelp32.h>
#include <iostream>
#include <vector>
#include <cstdint>
#include <cmath> // For sin and cos functions
#include <mmsystem.h>  // for playing sounds
#pragma comment(lib, "Winmm.lib")  // for playing sounds

#include "globals.h"

#include <fstream>   // for std::ifstream
#include <string>    // for std::string, std::getline
#include <algorithm> // for std::clamp
#include <atomic>
#include <cstring>   // memset, memcpy
#include <intrin.h>  // _ReturnAddress for controller caller filtering
#include "../ext/assets/Font.h"
#include "appearance.h"
#include "entity_catalog.h"

// Globals
HINSTANCE dll_handle;
bool Detach_ImGui = false;

// boolean checks to avoid 0x8000 hotkeys from spamming
bool insertLast = false;
bool num0Last = false, num1Last = false, num2Last = false, num3Last = false, num4Last = false;
bool num5Last = false, num6Last = false, num7Last = false, num8Last = false, num9Last = false;
bool altNum0Last = false, altNum1Last = false, altNum2Last = false, altNum3Last = false, altNum4Last = false;
bool altNum5Last = false, altNum6Last = false, altNum7Last = false, altNum8Last = false, altNum9Last = false;
bool f2Last = false, f3Last = false;
bool show = false; // menu toggle. if true, menu is visible when injected. if false, then press hotkey to bring it up

// Gets "ffxv_s.exe" base module address
HMODULE hModule = GetModuleHandle(NULL);
uintptr_t moduleBase = reinterpret_cast<uintptr_t>(hModule);
HMODULE hModule2 = GetModuleHandle(L"physx3_x64");
uintptr_t moduleBase2 = reinterpret_cast<uintptr_t>(hModule2);
FARPROC functionAddress = GetProcAddress(hModule2, "PxAddCollectionToPhysics");

// Godmode and One Hit Kill
uintptr_t JumpBack0{};  // Initialize JumpBack0
uintptr_t JumpBackMaxHealth{};
uint32_t godmodeHealthHookHits{};
uint32_t godmodeMaxHealthHookHits{};
static float noctisHealth{};
bool godmode_Flag{ 0 };
bool ohk_Flag{ 0 };
//uintptr_t player_base{ 0 };
//uintptr_t enemy_health{ 0 };
bool damage_Flag{};
bool damage2_Flag{};

// Stats
bool stats_Strength_Flag{};
bool stats_Vitality_Flag{};
bool stats_Magic_Flag{};
bool stats_Spirit_Flag{};
int stats_Strength_Val{};
int stats_Vitality_Val{};
int stats_Magic_Val{};
int stats_Spirit_Val{};

// Freeze Stamina
bool stamina_Flag{};
static float stamina_value{};

// Noctis MP
bool MP_Flag{ false };
static float MP_value{ 511 };

// Max Tech Bar
uintptr_t JumpBack7{};
bool tech_Flag{};  // leaving {} empty is the same as declaring it as false or 0

// Infinite Armiger
uintptr_t JumpBack15{};
bool armiger_Flag{};
uintptr_t armiger_Base{};
uintptr_t conditionaljumpA{ moduleBase + 0x7348FB4 };

// Money and other stats
uintptr_t JumpBack5{};
bool money_Flag{ false };
uintptr_t money_base{};
uintptr_t moduleAddressC = moduleBase + 0x733FAD0;

// Infinite Items
bool items_Flag{ false };
uintptr_t JumpBack4{};
uintptr_t conditionaljumpF = moduleBase + 0x7B8C12;

// EXP Multiplier (-50 to 50)
uintptr_t JumpBack6{};
bool exp_Flag{ false };
int exp_multiplier{ 1 };
// Max EXP (999999)
bool MaxExp_Flag{};

// Stealth (Undetected)
uintptr_t JumpBack16{};
bool stealth_Flag{};
uintptr_t moduleAddressD = moduleBase + 0x265B40;

// Infinite Summons
uintptr_t JumpBack17_0{};
uintptr_t JumpBack17_1{};
uintptr_t JumpBack17_2{};
bool summons_Flag{};
uintptr_t conditionaljumpB{ moduleBase + 0x30FDB1 };
uintptr_t conditionaljumpC{ moduleBase + 0x30F9EC };
uintptr_t moduleAddressE{ moduleBase + 0x312360 };
uintptr_t summonID{ 2 };

// Infinite Elements
uintptr_t JumpBack8{};
bool elements_Flag{};
float element{ 999 };
// Infinite Magic Use
uintptr_t JumpBack9{};
bool magic_Flag{};
// No Magic Cooldown
uintptr_t JumpBack10{};
bool cooldown_Flag{};
float cooldown{ 30 };

// Infinite Fishing Line Durability
uintptr_t JumpBack18{};
bool fld_Flag{};
uintptr_t conditionaljumpD{ moduleBase + 0x14FBFF };

// Easy Fishing
uintptr_t JumpBack19{};
bool easyFish_Flag{};
uintptr_t conditionaljumpE{ moduleBase + 0x6D9153A };

// Time of Day
uintptr_t JumpBack21{};
bool time_Flag{};
uintptr_t conditionaljumpG{ moduleBase + 0xEE6C99F };
uintptr_t time_Base{};

// Player Physics (Movement Speed)
uintptr_t JumpBack3{};
bool movement_Flag{ false };
bool speed1_Freeze{ false };
uintptr_t physics_Base{ 0 };
float speed_Value{ 1 };

// For Speed 2
// Get View Angles
uintptr_t JumpBack12{};
uintptr_t viewAngles{};
// Get Player Coordinates
uintptr_t JumpBack13{};
uintptr_t pCoords{};
bool speed2_Flag{};
float flySpeed{ 0.4f };

// Infinite Jumps (float/fly)
uintptr_t JumpBack20{};
bool jumps_Flag{};

// Get Chocobo Base
uintptr_t JumpBack1{};
bool choc_Flag{ false };  // Get Chocobo Stats
//bool choc_stamina_flag{ false };  // Freeze Chocobo Stamina
//bool choc_trot_flag = { false };
//bool choc_sprint_flag = { false };
//bool choc_jump_flag = { false };
uintptr_t choc_Base{ 0 };
bool choc_Freeze{ false };  // flag to freeze editable chocobo stats
float val_Stamina{ 100.0f };
float val_Trot{ 9.0f };
float val_Sprint{ 12.5f };
float val_Jump{ 2.650f };

// Car Speed
uintptr_t JumpBack14{};
uintptr_t superCar{ 0 };
bool car_Flag{ false };

// Vehicle Fuel
uintptr_t JumpBack11{};
bool fuel_Flag{};
float fuel{ 100.0f };

// Anti-Debug patch to prevent crash when attaching MSVS debugger 
//uintptr_t moduleAddressA = moduleBase + 0x3B78C3;
//uintptr_t JumpBack2{};


// Function for access rights to a specific memory with specific length ... setting bytes / hook/inject
bool Far_Hook(void* hookAddress, void* functionA, size_t len)
{

	if (len < 14)
	{
		return false;
	}

	DWORD protection;
	TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(hookAddress, len, PAGE_EXECUTE_READWRITE, &protection));

	memset(hookAddress, 0x00, len);

	*(WORD*)hookAddress = 0x25FF; //Far jump
	*(uintptr_t*)((uintptr_t)hookAddress + 6) = (uintptr_t)(functionA);

	if (len > 14)
	{
		uintptr_t nop_offset = (uintptr_t)hookAddress + 14;

		memset((void*)nop_offset, 0x90, len - 14);
	}

	DWORD temp;
	TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(hookAddress, len, protection, &temp));
	FlushInstructionCache(GetCurrentProcess(), hookAddress, len);

	return true;
}

// Function for restoring bytes back 
void setmemory_back(void* AddressHere, BYTE* value, unsigned int Length)
{
	DWORD Protector;
	TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(AddressHere, Length, PAGE_EXECUTE_READWRITE, &Protector));

	memcpy(AddressHere, value, Length); // No need to cast value to BYTE*

	DWORD Temporary;
	TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(AddressHere, Length, Protector, &Temporary));
	FlushInstructionCache(GetCurrentProcess(), AddressHere, Length);
}

// Pause other game threads while multi-byte hooks are restored during unload.
static std::vector<HANDLE> SuspendOtherProcessThreads()
{
	std::vector<HANDLE> suspendedThreads;
	const DWORD processId = GetCurrentProcessId();
	const DWORD currentThreadId = GetCurrentThreadId();
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if (snapshot == INVALID_HANDLE_VALUE)
		return suspendedThreads;

	THREADENTRY32 entry{};
	entry.dwSize = sizeof(entry);
	if (Thread32First(snapshot, &entry))
	{
		do
		{
			if (entry.th32OwnerProcessID != processId || entry.th32ThreadID == currentThreadId)
				continue;

			HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME, FALSE, entry.th32ThreadID);
			if (!thread)
				continue;
			if (SuspendThread(thread) == static_cast<DWORD>(-1))
			{
				CloseHandle(thread);
				continue;
			}
			suspendedThreads.push_back(thread);
		} while (Thread32Next(snapshot, &entry));
	}

	CloseHandle(snapshot);
	return suspendedThreads;
}

// Resume and close every thread handle opened by SuspendOtherProcessThreads.
static void ResumeProcessThreads(std::vector<HANDLE>& threads)
{
	for (HANDLE thread : threads)
	{
		ResumeThread(thread);
		CloseHandle(thread);
	}
	threads.clear();
}

namespace mem
{
	uintptr_t FindAddress(uintptr_t ptr, std::vector<unsigned int> offsets)
	{
		uintptr_t address = ptr;
		for (unsigned int i = 0; i < offsets.size(); ++i)
		{
			address = *(uintptr_t*)address;

			if (address == NULL)
			{
				break;
			}

			address += offsets[i];
		}
		return address;
	}
}

void deactivate_All()
{
	godmode_Flag = false;
	ohk_Flag = false;
	damage_Flag = false;  // super damage
	damage2_Flag = false;  // ultra damage
	stats_Strength_Flag = false;
	stats_Vitality_Flag = false;
	stats_Magic_Flag = false;
	stats_Spirit_Flag = false;
	MP_Flag = false;
	stamina_Flag = false;
	tech_Flag = false;
	armiger_Flag = false;
	money_Flag = false;
	items_Flag = false;
	MaxExp_Flag = false;
	exp_Flag = false;  // EXP multiplier
	stealth_Flag = false;
	summons_Flag = false;
	elements_Flag = false;
	magic_Flag = false;
	cooldown_Flag = false;
	fld_Flag = false;  // infinite fishing line durability
	easyFish_Flag = false;  // easy fish catch
	time_Flag = false;  // time of day
	movement_Flag = false;
	speed1_Freeze = false;
	speed2_Flag = false;  // fly
	jumps_Flag = false;  // infinite jumps,float,fly
	choc_Flag = false;
	choc_Freeze = false;
	/*choc_stamina_flag = false;
	choc_trot_flag = false;
	choc_sprint_flag = false;
	choc_jump_flag = false;*/
	car_Flag = false;  // car speed
	fuel_Flag = false;
}

void PlayerSpeed_Function()
{
	float speed = flySpeed;
	
	if (GetAsyncKeyState('R') & 0x8000)  // Speed up
	{
		speed *= 2.0f;
	}
	else if (GetAsyncKeyState('Y') & 0x8000)  // Slow down
	{
		speed *= 0.5f;
	}

	if (GetAsyncKeyState(VK_CAPITAL) & 0x8000)  // Forwards
	{
		if (pCoords && viewAngles)
		{
			float yaw = *(float*)(uintptr_t)(viewAngles + 0x0);
			float vectorX = -std::sin(yaw);
			float vectorY = -std::cos(yaw);

			float posX = *(float*)(uintptr_t)(pCoords + 0x10);
			float posY = *(float*)(uintptr_t)(pCoords + 0x18);

			*(float*)((uintptr_t)pCoords + 0x10) = posX + speed * vectorX;
			*(float*)((uintptr_t)pCoords + 0x18) = posY + speed * vectorY;
		}
	}

	if (GetAsyncKeyState(VK_SPACE) & 0x8000)  // Upwards or in the direction the camera is facing (for flying)
	{
		if (pCoords && viewAngles)
		{
			float yaw = *(float*)(uintptr_t)(viewAngles + 0x0);
			float vectorX = -std::sin(yaw);
			float vectorY = -std::cos(yaw);
			float pitch = *(float*)(uintptr_t)(viewAngles + 0x4);  // pitch is already a vector i think so i don't need to do sin/cos stuff on it

			float posX = *(float*)(uintptr_t)(pCoords + 0x30);  // alt player coord X
			float posY = *(float*)(uintptr_t)(pCoords + 0x38);  // alt player coord Y
			float posZ = *(float*)(uintptr_t)(pCoords + 0x34);  // alt player coord Z

			*(float*)((uintptr_t)pCoords + 0x30) = posX + 4 * speed * vectorX;
			*(float*)((uintptr_t)pCoords + 0x38) = posY + 4 * speed * vectorY;
			*(float*)((uintptr_t)pCoords + 0x34) = posZ + 4 * speed * pitch;
		}
	}
}

void CarSpeed_Function()
{
	if (GetAsyncKeyState('R') & 0x8000)  // Speed up
	{
		float superSpeed{ 1.01f };

		if (superCar)
		{
			float carNS = *(float*)(uintptr_t)(superCar + 0x14C + 0x8);  // North, South
			float carEW = *(float*)(uintptr_t)(superCar + 0x14C);  // East, West

			*(float*)((uintptr_t)superCar + 0x14C + 0x8) = carNS * superSpeed;
			*(float*)((uintptr_t)superCar + 0x14C) = carEW * superSpeed;
		}
	}
	else if (GetAsyncKeyState('G') & 0x8000)  // Slow down
	{
		float superBrakes{ 0.1f };
		if (superCar)
		{
			float carNS = *(float*)(uintptr_t)(superCar + 0x14C + 0x8);  // North, South
			float carEW = *(float*)(uintptr_t)(superCar + 0x14C);  // East, West

			*(float*)((uintptr_t)superCar + 0x14C + 0x8) = carNS * superBrakes;
			*(float*)((uintptr_t)superCar + 0x14C) = carEW * superBrakes;
		}
	}
}

void Infinite_Summons(int summonid) 
{
	switch (summonid)
	{
	case 0:
		summonID = 2;  // Ramuh
		break;
	case 1:
		summonID = 3;  // Titan
		break;
	case 2:
		summonID = 1;  // Shiva
		break;
	case 3:
		summonID = 4;  // Leviathan
		break;
	default:
		break;
	}
}

void increase_Time_Of_Day()
{
	uint64_t timeIncrement{ 1000000000 };

	if (time_Base)
	{
		uint64_t time_Value = *(uint64_t*)(uintptr_t)(time_Base + 0x0);

		*(uint64_t*)((uintptr_t)time_Base + 0x0) = time_Value + timeIncrement;
	}
}

void decrease_Time_Of_Day()
{
	uint64_t timeIncrement{ 1000000000 };
		
	if (time_Base)
	{
		uint64_t time_Value = *(uint64_t*)(uintptr_t)(time_Base + 0x0);

		*(uint64_t*)((uintptr_t)time_Base + 0x0) = time_Value - timeIncrement;
	}
}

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

	using AllocateFn = void* (__fastcall*)(size_t);
	using ConstructDefaultTeamRequestFn = void* (__fastcall*)(void*);
	using SubmitActorRequestFn = uint32_t* (__fastcall*)(uintptr_t, uint32_t*, void*, uintptr_t);

	void* storage = reinterpret_cast<AllocateFn>(moduleBase + 0xD953B0)(0x28);
	if (!storage)
		return false;
	void* request = reinterpret_cast<ConstructDefaultTeamRequestFn>(moduleBase + 0x61BAC40)(storage);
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
			return false;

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
	monsterSpawn.error = error ? error : "";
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
	const char* displayName)
{
	const MonsterSpawnState state = monsterSpawn.state.load(std::memory_order_acquire);
	if (state == MonsterSpawnState::QueuedForGameThread || state == MonsterSpawnState::LoadingResource ||
		state == MonsterSpawnState::WaitingForCharacter ||
		state == MonsterSpawnState::WaitingForActor)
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
		&spawnScale, 0, 0, sourceReference);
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
		if (!monsterSpawn.spawnedActor)
		{
			FinishMonsterSpawn(MonsterSpawnState::Failed, "Created actor was lost before team registration.", false);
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
					: "Timed out creating/configuring the monster's native ActorTeam.", false);
		}
		return;
	}
}

extern "C" void ProcessMonsterSpawnOnGameThread()
{
	const MonsterSpawnState state = monsterSpawn.state.load(std::memory_order_acquire);
	if (state == MonsterSpawnState::QueuedForGameThread)
		BeginMonsterSpawnOnGameThread();
	else if (state == MonsterSpawnState::LoadingResource || state == MonsterSpawnState::WaitingForCharacter ||
		state == MonsterSpawnState::WaitingForActor)
		UpdateMonsterSpawnRequest();
}

static RECT previousCursorClip{};
static bool previousCursorClipValid = false;

using SetCursorPosFn = BOOL(WINAPI*)(int, int);
using ClipCursorFn = BOOL(WINAPI*)(const RECT*);
using DirectInputAcquireFn = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8W*);
using DirectInputGetDeviceStateFn = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8W*, DWORD, LPVOID);
using DirectInputGetDeviceDataFn = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8W*, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
using XInputGetStateFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);

static SetCursorPosFn originalSetCursorPos = nullptr;
static ClipCursorFn originalClipCursor = nullptr;
static DirectInputAcquireFn originalDirectInputAcquire = nullptr;
static DirectInputGetDeviceStateFn originalDirectInputGetDeviceState = nullptr;
static DirectInputGetDeviceDataFn originalDirectInputGetDeviceData = nullptr;
static DirectInputAcquireFn originalMouseAcquire = nullptr;
static DirectInputGetDeviceStateFn originalMouseGetDeviceState = nullptr;
static DirectInputGetDeviceDataFn originalMouseGetDeviceData = nullptr;
static XInputGetStateFn originalXInputGetState = nullptr;
static HMODULE xinputModule = nullptr;
static bool xinputModuleLoadedByTrainer = false;

static bool IsMainExecutableCaller(const void* returnAddress)
{
	auto* dosHeader = reinterpret_cast<const IMAGE_DOS_HEADER*>(moduleBase);
	if (!dosHeader || dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
		return false;
	const auto* ntHeaders = reinterpret_cast<const IMAGE_NT_HEADERS64*>(
		moduleBase + dosHeader->e_lfanew);
	if (ntHeaders->Signature != IMAGE_NT_SIGNATURE)
		return false;
	const uintptr_t caller = reinterpret_cast<uintptr_t>(returnAddress);
	return caller >= moduleBase &&
		caller < moduleBase + ntHeaders->OptionalHeader.SizeOfImage;
}

// CONTROLLER INPUT CAPTURE (XInput): while the ImGui menu is open, keep the
// real controller state for ImGui/trainer callers but return a neutral state
// to calls originating inside ffxv_s.exe. Closing the menu restores normal
// gameplay controller input immediately.
DWORD WINAPI detourXInputGetState(DWORD userIndex, XINPUT_STATE* state)
{
	const DWORD result = originalXInputGetState(userIndex, state);
	if (show && result == ERROR_SUCCESS && state && IsMainExecutableCaller(_ReturnAddress()))
		ZeroMemory(state, sizeof(*state));
	return result;
}

static bool CreateXInputHook()
{
	xinputModule = GetModuleHandleW(L"XINPUT9_1_0.dll");
	if (!xinputModule)
	{
		xinputModule = LoadLibraryW(L"XINPUT9_1_0.dll");
		xinputModuleLoadedByTrainer = xinputModule != nullptr;
	}
	if (!xinputModule)
		return false;
	void* target = reinterpret_cast<void*>(GetProcAddress(xinputModule, "XInputGetState"));
	return target && TRAINER_LOG_STATUS("MH_CreateHook detourXInputGetState", MH_CreateHook(target, &detourXInputGetState,
		reinterpret_cast<LPVOID*>(&originalXInputGetState))) == MH_OK;
}

static void ReleaseTrainerXInputModule()
{
	if (xinputModuleLoadedByTrainer && xinputModule)
		FreeLibrary(xinputModule);
	xinputModule = nullptr;
	xinputModuleLoadedByTrainer = false;
}

// MOUSE CURSOR CAPTURE (Win32): prevent the game from repositioning or
// re-clipping the cursor while the ImGui menu is open.
BOOL WINAPI detourSetCursorPos(int x, int y)
{
	return show ? TRUE : originalSetCursorPos(x, y);
}

BOOL WINAPI detourClipCursor(const RECT* clipRect)
{
	return show ? TRUE : originalClipCursor(clipRect);
}

// KEYBOARD INPUT CAPTURE (DirectInput): while the ImGui menu is open, stop
// the game from reacquiring the keyboard and return empty key state/data.
// ImGui still receives keyboard messages through WndProc below.
HRESULT STDMETHODCALLTYPE detourDirectInputAcquire(IDirectInputDevice8W* device)
{
	return show ? DI_OK : originalDirectInputAcquire(device);
}

HRESULT STDMETHODCALLTYPE detourDirectInputGetDeviceState(IDirectInputDevice8W* device, DWORD dataSize, LPVOID data)
{
	if (!show)
		return originalDirectInputGetDeviceState(device, dataSize, data);

	device->Unacquire();
	if (data && dataSize)
		ZeroMemory(data, dataSize);
	return DI_OK;
}

HRESULT STDMETHODCALLTYPE detourDirectInputGetDeviceData(IDirectInputDevice8W* device, DWORD objectDataSize, LPDIDEVICEOBJECTDATA objectData, LPDWORD objectCount, DWORD flags)
{
	if (!show)
		return originalDirectInputGetDeviceData(device, objectDataSize, objectData, objectCount, flags);

	device->Unacquire();
	if (objectCount)
		*objectCount = 0;
	return DI_OK;
}

// MOUSE INPUT CAPTURE (DirectInput): while the ImGui menu is open, stop the
// game from reacquiring the mouse and return empty mouse state/data.
// ImGui still receives mouse messages through WndProc below.
HRESULT STDMETHODCALLTYPE detourMouseAcquire(IDirectInputDevice8W* device)
{
	return show ? DI_OK : originalMouseAcquire(device);
}

HRESULT STDMETHODCALLTYPE detourMouseGetDeviceState(IDirectInputDevice8W* device, DWORD dataSize, LPVOID data)
{
	if (!show)
		return originalMouseGetDeviceState(device, dataSize, data);

	device->Unacquire();
	if (data && dataSize)
		ZeroMemory(data, dataSize);
	return DI_OK;
}

HRESULT STDMETHODCALLTYPE detourMouseGetDeviceData(IDirectInputDevice8W* device, DWORD objectDataSize, LPDIDEVICEOBJECTDATA objectData, LPDWORD objectCount, DWORD flags)
{
	if (!show)
		return originalMouseGetDeviceData(device, objectDataSize, objectData, objectCount, flags);

	device->Unacquire();
	if (objectCount)
		*objectCount = 0;
	return DI_OK;
}

bool CreateInputHooks()
{
	// Controller: hook XINPUT9_1_0!XInputGetState.
	if (!CreateXInputHook())
		return false;
	// Mouse: block game-driven cursor warping and clipping while the menu is open.
	if (TRAINER_LOG_STATUS("MH_CreateHook detourSetCursorPos", MH_CreateHook(reinterpret_cast<LPVOID>(&SetCursorPos), &detourSetCursorPos, reinterpret_cast<LPVOID*>(&originalSetCursorPos))) != MH_OK)
		return false;
	if (TRAINER_LOG_STATUS("MH_CreateHook detourClipCursor", MH_CreateHook(reinterpret_cast<LPVOID>(&ClipCursor), &detourClipCursor, reinterpret_cast<LPVOID*>(&originalClipCursor))) != MH_OK)
		return false;

	IDirectInput8W* directInput = nullptr;
	IDirectInputDevice8W* keyboardDevice = nullptr;
	IDirectInputDevice8W* mouseDevice = nullptr;
	if (FAILED(DirectInput8Create(dll_handle, DIRECTINPUT_VERSION, IID_IDirectInput8W, reinterpret_cast<void**>(&directInput), nullptr)))
		return false;

	const HRESULT createDeviceResult = TRAINER_LOG_STATUS("directInput->CreateDevice", directInput->CreateDevice(GUID_SysKeyboard, &keyboardDevice, nullptr));
	if (FAILED(createDeviceResult))
	{
		directInput->Release();
		return false;
	}

	const HRESULT createMouseResult = TRAINER_LOG_STATUS("directInput->CreateDevice", directInput->CreateDevice(GUID_SysMouse, &mouseDevice, nullptr));
	if (FAILED(createMouseResult))
	{
		keyboardDevice->Release();
		directInput->Release();
		return false;
	}

	void** keyboardVtable = *reinterpret_cast<void***>(keyboardDevice);
	void** mouseVtable = *reinterpret_cast<void***>(mouseDevice);
	// Keyboard: DirectInput Acquire/GetDeviceState/GetDeviceData hooks.
	bool hooksCreated =
		TRAINER_LOG_STATUS("MH_CreateHook detourDirectInputAcquire", MH_CreateHook(keyboardVtable[7], &detourDirectInputAcquire, reinterpret_cast<LPVOID*>(&originalDirectInputAcquire))) == MH_OK &&
		TRAINER_LOG_STATUS("MH_CreateHook detourDirectInputGetDeviceState", MH_CreateHook(keyboardVtable[9], &detourDirectInputGetDeviceState, reinterpret_cast<LPVOID*>(&originalDirectInputGetDeviceState))) == MH_OK &&
		TRAINER_LOG_STATUS("MH_CreateHook detourDirectInputGetDeviceData", MH_CreateHook(keyboardVtable[10], &detourDirectInputGetDeviceData, reinterpret_cast<LPVOID*>(&originalDirectInputGetDeviceData))) == MH_OK;

	// Mouse: install separate DirectInput hooks when its vtable entries are not
	// shared with the keyboard device implementation.
	if (hooksCreated && mouseVtable[7] != keyboardVtable[7])
		hooksCreated = TRAINER_LOG_STATUS("MH_CreateHook detourMouseAcquire", MH_CreateHook(mouseVtable[7], &detourMouseAcquire, reinterpret_cast<LPVOID*>(&originalMouseAcquire))) == MH_OK;
	if (hooksCreated && mouseVtable[9] != keyboardVtable[9])
		hooksCreated = TRAINER_LOG_STATUS("MH_CreateHook detourMouseGetDeviceState", MH_CreateHook(mouseVtable[9], &detourMouseGetDeviceState, reinterpret_cast<LPVOID*>(&originalMouseGetDeviceState))) == MH_OK;
	if (hooksCreated && mouseVtable[10] != keyboardVtable[10])
		hooksCreated = TRAINER_LOG_STATUS("MH_CreateHook detourMouseGetDeviceData", MH_CreateHook(mouseVtable[10], &detourMouseGetDeviceData, reinterpret_cast<LPVOID*>(&originalMouseGetDeviceData))) == MH_OK;

	mouseDevice->Release();
	keyboardDevice->Release();
	directInput->Release();
	return hooksCreated;
}

// Hook into rendering process of DirectX | Retrieve function pointer to 'present' function which is used for DirectX apps
typedef long(__stdcall* present)(IDXGISwapChain*, UINT, UINT);
present p_present;
present p_present_target;
bool get_present_pointer()
{
	// ASI loading can happen before the game has a foreground window.
	// Use an owned, hidden window only to discover the DXGI implementation.
	WNDCLASSEXW probeClass{};
	probeClass.cbSize = sizeof(probeClass);
	probeClass.lpfnWndProc = DefWindowProcW;
	probeClass.hInstance = dll_handle;
	probeClass.lpszClassName = L"ImGuiTrainer_DX11Probe";
	if (!TRAINER_LOG_WIN32("RegisterClassExW", RegisterClassExW(&probeClass)))
		return false;

	HWND probeWindow = TRAINER_LOG_WIN32("CreateWindowExW", CreateWindowExW(0, probeClass.lpszClassName, L"",
		WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, dll_handle, nullptr));
	if (!probeWindow)
	{
		UnregisterClassW(probeClass.lpszClassName, dll_handle);
		return false;
	}

	DXGI_SWAP_CHAIN_DESC sd{};
	sd.BufferCount = 2;
	sd.BufferDesc.Width = 100;
	sd.BufferDesc.Height = 100;
	sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow = probeWindow;
	sd.SampleDesc.Count = 1;
	sd.Windowed = TRUE;
	sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
	TrainerLog::Window(sd.OutputWindow, "DX11 discovery window", false);

	IDXGISwapChain* swap_chain = nullptr;
	ID3D11Device* device = nullptr;
	const D3D_FEATURE_LEVEL feature_levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
	const HRESULT result = TRAINER_LOG_STATUS("D3D11CreateDeviceAndSwapChain", D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE,
		nullptr, 0, feature_levels, 2, D3D11_SDK_VERSION, &sd, &swap_chain, &device,
		nullptr, nullptr));
	const bool ready = SUCCEEDED(result) && swap_chain && device;
	if (ready)
	{
		void** p_vtable = *reinterpret_cast<void***>(swap_chain);
		p_present_target = reinterpret_cast<present>(p_vtable[8]);
	}
	if (swap_chain) swap_chain->Release();
	if (device) device->Release();
	DestroyWindow(probeWindow);
	UnregisterClassW(probeClass.lpszClassName, dll_handle);
	return ready;
}

void SetupGameHooks()
{
    TrainerLog::Write("Installing existing game hooks.");
    TrainerLog::Flush();
	       // ============= Setup ============= //

	// Godmode & One Hit Kill cheat hook
	uintptr_t module_address0 = moduleBase + 0x1D5A27;
	JumpBack0 = module_address0 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook Godmode_OHK", Far_Hook((void*)module_address0, (void*)Godmode_OHK, 14));
	// The same native stat updater also reduces maximum HP at this separate site.
	uintptr_t module_addressMaxHealth = moduleBase + 0x1D5987;
	JumpBackMaxHealth = module_addressMaxHealth + 14;
	TRAINER_LOG_BOOL("Far_Hook Godmode_MaxHealth", Far_Hook((void*)module_addressMaxHealth, (void*)Godmode_MaxHealth, 14));

	// Max Tech Bar hook
	uintptr_t module_address7 = moduleBase + 0x7349558;
	JumpBack7 = module_address7 + 20; // Address + length
	TRAINER_LOG_BOOL("Far_Hook MaxTech", Far_Hook((void*)module_address7, (void*)MaxTech, 20));

	// Infinite Armiger hook
	uintptr_t module_address15 = moduleBase + 0x7348FA6;
	JumpBack15 = module_address15 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook InfArmiger", Far_Hook((void*)module_address15, (void*)InfArmiger, 14));

	// Money cheat hook
	uintptr_t module_address5 = moduleBase + 0x7B38E0;
	JumpBack5 = module_address5 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook Money", Far_Hook((void*)module_address5, (void*)Money, 14));

	// Infinite Items cheat hook
	uintptr_t module_address4 = moduleBase + 0x7B8BC4;
	JumpBack4 = module_address4 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook Item_Usage", Far_Hook((void*)module_address4, (void*)Item_Usage, 14));

	// EXP Multiplier and Max EXP hook
	uintptr_t module_address6 = moduleBase + 0x77E467;
	JumpBack6 = module_address6 + 19; // Address + length
	TRAINER_LOG_BOOL("Far_Hook EXP_Multi", Far_Hook((void*)module_address6, (void*)EXP_Multi, 19));

	// Stealth (Undetected) hook
	uintptr_t module_address16 = moduleBase + 0x2659DD;
	JumpBack16 = module_address16 + 16; // Address + length
	TRAINER_LOG_BOOL("Far_Hook Stealth", Far_Hook((void*)module_address16, (void*)Stealth, 16));

	// Instant Summons hook
	uintptr_t module_address17_0 = moduleBase + 0x30FD87;
	JumpBack17_0 = module_address17_0 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook Summons1", Far_Hook((void*)module_address17_0, (void*)Summons1, 14));
	// Ignore Summon Limit hook
	uintptr_t module_address17_1 = moduleBase + 0x30F9D3;
	JumpBack17_1 = module_address17_1 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook Summons2", Far_Hook((void*)module_address17_1, (void*)Summons2, 14));
	// Invoke Specific Summon hook
	uintptr_t module_address17_2 = moduleBase + 0x63D0C1A;
	JumpBack17_2 = module_address17_2 + 16; // Address + length
	TRAINER_LOG_BOOL("Far_Hook Summons3", Far_Hook((void*)module_address17_2, (void*)Summons3, 16));

	// Infinite Elements hook
	uintptr_t module_address8 = moduleBase + 0x734EF47;
	JumpBack8 = module_address8 + 20; // Address + length
	TRAINER_LOG_BOOL("Far_Hook InfElements", Far_Hook((void*)module_address8, (void*)InfElements, 20));

	// Infinite Magic Use hook
	uintptr_t module_address9 = moduleBase + 0x7BB565;
	JumpBack9 = module_address9 + 15; // Address + length
	TRAINER_LOG_BOOL("Far_Hook InfMagicUse", Far_Hook((void*)module_address9, (void*)InfMagicUse, 15));

	// No Magic Cooldown hook
	uintptr_t module_address10 = moduleBase + 0x63B4C88;
	JumpBack10 = module_address10 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook No_MagicCooldown", Far_Hook((void*)module_address10, (void*)No_MagicCooldown, 14));

	// Infinite Fishing Line Durability hook
	uintptr_t module_address18 = moduleBase + 0x14FBEE;
	JumpBack18 = module_address18 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook InfFishingLineDurability", Far_Hook((void*)module_address18, (void*)InfFishingLineDurability, 14));

	// Easy Fishing hook
	uintptr_t module_address19 = moduleBase + 0x6D9152C;
	JumpBack19 = module_address19 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook EasyFishing", Far_Hook((void*)module_address19, (void*)EasyFishing, 14));

	// Time of Day hook
	uintptr_t module_address21 = moduleBase + 0xEE6C991;
	JumpBack21 = module_address21 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook TimeOfDay", Far_Hook((void*)module_address21, (void*)TimeOfDay, 14));

	// Get Player Physics cheat hook
	uintptr_t module_address3 = moduleBase + 0x83604BD;
	JumpBack3 = module_address3 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook playerPhysics", Far_Hook((void*)module_address3, (void*)playerPhysics, 14));

	// Get View Angles hook
	uintptr_t module_address12 = moduleBase + 0x650FB4E;
	JumpBack12 = module_address12 + 17; // Address + length
	TRAINER_LOG_BOOL("Far_Hook getViewAngles", Far_Hook((void*)module_address12, (void*)getViewAngles, 17));

	// Get Player Coordinates hook
	uintptr_t module_address13 = moduleBase + 0x8360507;
	JumpBack13 = module_address13 + 16; // Address + length
	TRAINER_LOG_BOOL("Far_Hook getPlayerCoords", Far_Hook((void*)module_address13, (void*)getPlayerCoords, 16));
	
	// Infinite Jumps (float/fly) hook
	uintptr_t module_address20 = moduleBase + 0xD40E212;
	JumpBack20 = module_address20 + 17; // Address + length
	TRAINER_LOG_BOOL("Far_Hook InfiniteJumps", Far_Hook((void*)module_address20, (void*)InfiniteJumps, 17));

	// Get Chocobo Stats cheat hook
	uintptr_t module_address1 = moduleBase + 0x115F712;
	JumpBack1 = module_address1 + 16; // Address + length
	TRAINER_LOG_BOOL("Far_Hook Chocobo_Base", Far_Hook((void*)module_address1, (void*)Chocobo_Base, 16));

	// Car Speed hook
	uintptr_t functionBaseAddress = reinterpret_cast<uintptr_t>(functionAddress);
	uintptr_t module_address14 = functionBaseAddress + 0x6230;
	JumpBack14 = module_address14 + 14; // Address + length
	TRAINER_LOG_BOOL("Far_Hook CarSpeed", Far_Hook((void*)module_address14, (void*)CarSpeed, 14));

	// Infinite Fuel hook
	uintptr_t module_address11 = moduleBase + 0x724169;
	JumpBack11 = module_address11 + 16; // Address + length
	TRAINER_LOG_BOOL("Far_Hook InfFuel", Far_Hook((void*)module_address11, (void*)InfFuel, 16));
			
	// Anti-Debug patch cheat hook
	//uintptr_t module_address2 = moduleBase + 0x3B78D7;
	//JumpBack2 = module_address2 + 15; // Address + length
	//Far_Hook((void*)module_address2, (void*)AntiDebug_Patch, 15);
}

// ImGui event handling | message handling | allows interaction with the window's message loop
WNDPROC oWndProc;
extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT __stdcall WndProc(const HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) 
{
	
	/*if (uMsg == WM_KEYDOWN)
	{
		if (wParam == VK_INSERT) 
		{
			show = !show;
		}
	}*/
	
	ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam);
	
	// KEYBOARD + MOUSE MESSAGE CAPTURE (Win32): ImGui processes these messages
	// first; when the menu is open they are not forwarded to the game WndProc.
	if (show && ((uMsg >= WM_KEYFIRST && uMsg <= WM_KEYLAST)
		|| (uMsg >= WM_MOUSEFIRST && uMsg <= WM_MOUSELAST)
		|| uMsg == WM_INPUT))
	{
		return 0;
	}
	const auto result = CallWindowProc(oWndProc, hWnd, uMsg, wParam, lParam);
	return result;
}


// to align ImGui text
void align_text(const char* text, float width_avail, float padding = 0)
{
	ImVec2 size = ImGui::CalcTextSize(text);
	ImGui::SameLine(((width_avail / 1.1f) - (size.x / 1.1f)) + padding);
	ImGui::Text(text);
}

static void HelpMarker(const char* desc)
{
	ImGui::TextDisabled("(?)");
	if (ImGui::BeginItemTooltip())
	{
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
		ImGui::TextUnformatted(desc);
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}

void PlayToggleSound(bool toggle)
{
	if (toggle)
		PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
	else
		PlaySoundA(MAKEINTRESOURCEA(101), dll_handle, SND_RESOURCE | SND_ASYNC);
}

static FontManager fontManager(nameFont, nameFontSize);

// Prepares for rendering | initializes ImGui | intercept rendering calls, handle ImGui rendering
bool init = false;
HWND window = NULL;
ID3D11Device* p_device = NULL;
ID3D11DeviceContext* p_context = NULL;
ID3D11RenderTargetView* mainRenderTargetView = NULL;
static long __stdcall detour_present(IDXGISwapChain* p_swap_chain, UINT sync_interval, UINT flags) 
{
    TrainerLog::Callback();
	if (flags & DXGI_PRESENT_TEST)
		return TRAINER_LOG_STATUS("Original Present", p_present(p_swap_chain, sync_interval, flags));

	if (!init) 
	{
		if (SUCCEEDED(TRAINER_LOG_STATUS("p_swap_chain->GetDevice", p_swap_chain->GetDevice(__uuidof(ID3D11Device), (void**)&p_device))))
		{
			p_device->GetImmediateContext(&p_context);
			DXGI_SWAP_CHAIN_DESC sd{};
			DWORD windowProcess = 0;
			const HRESULT descResult = TRAINER_LOG_STATUS("p_swap_chain->GetDesc", p_swap_chain->GetDesc(&sd));
			if (SUCCEEDED(descResult)) GetWindowThreadProcessId(sd.OutputWindow, &windowProcess);
			if (FAILED(descResult) || !IsWindow(sd.OutputWindow) || windowProcess != GetCurrentProcessId())
			{
				if (p_context) { p_context->Release(); p_context = nullptr; }
				p_device->Release(); p_device = nullptr;
				return TRAINER_LOG_STATUS("Original Present", p_present(p_swap_chain, sync_interval, flags));
			}
			window = sd.OutputWindow;
			TrainerLog::Window(window);
			oWndProc = (WNDPROC)TRAINER_LOG_WIN32("SetWindowLongPtr", SetWindowLongPtr(window, GWLP_WNDPROC, (LONG_PTR)WndProc));
			ImGui::CreateContext();
			ImGuiIO& io = ImGui::GetIO();
			fontManager.LoadFont(io);
			//io.ConfigFlags = ImGuiConfigFlags_NoMouseCursorChange;
			io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
			io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
			TRAINER_LOG_BOOL("ImGui_ImplWin32_Init", ImGui_ImplWin32_Init(window));
			TRAINER_LOG_BOOL("ImGui_ImplDX11_Init", ImGui_ImplDX11_Init(p_device, p_context));
			init = true;
			TrainerLog::Write("ImGui renderer initialization completed; window valid=%s.", IsWindow(window) ? "yes" : "no");
			TrainerLog::Flush();
		}
		else
			return TRAINER_LOG_STATUS("Original Present", p_present(p_swap_chain, sync_interval, flags));
	}

	// Hotkeys //
	if (GetAsyncKeyState(VK_INSERT) & 0x8000) {
		if (!insertLast) {
			show = !show;
			TrainerLog::Menu(show);
			if (show)
			{
				previousCursorClipValid = GetClipCursor(&previousCursorClip) != FALSE;
				if (originalClipCursor)
					originalClipCursor(nullptr);
				ReleaseCapture();
			}
			else if (previousCursorClipValid && originalClipCursor)
			{
				originalClipCursor(&previousCursorClip);
				previousCursorClipValid = false;
			}
			insertLast = true;
		}
	}
	else {
		insertLast = false;
	}
		
	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD0) & 0x8000) {
			if (!num0Last) {
				godmode_Flag = !godmode_Flag;  // Godmode hotkey

				PlayToggleSound(godmode_Flag);
				num0Last = true;
			}
		}
		else {
			num0Last = false;
		}
	}
	else {
		num0Last = false;
	}

	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD1) & 0x8000) {
			if (!num1Last) {
				ohk_Flag = !ohk_Flag;  // One Hit Kill hotkey

				PlayToggleSound(ohk_Flag);
				num1Last = true;
			}
		}
		else {
			num1Last = false;
		}
	}
	else {
		num1Last = false;
	}

	uintptr_t stats_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1C4 });
	if (stats_ptr)
	{
		if (stats_Strength_Flag)
		{
			*(DWORD*)((uintptr_t)stats_ptr + 0x0) = stats_Strength_Val;
		}
		if (stats_Vitality_Flag)
		{
			*(DWORD*)((uintptr_t)stats_ptr + 0x4) = stats_Vitality_Val;
		}
		if (stats_Magic_Flag)
		{
			*(DWORD*)((uintptr_t)stats_ptr + 0x8) = stats_Magic_Val;
		}
		if (stats_Spirit_Flag)
		{
			*(DWORD*)((uintptr_t)stats_ptr + 0xC) = stats_Spirit_Val;
		}
	}

	if (MP_Flag)
	{
		uintptr_t MP_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1A0 }); // current MP
		uintptr_t maxMP_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1A4 }); // max MP
		if (MP_ptr && maxMP_ptr)  // check if null ptr
		{
			*(DWORD*)MP_ptr = *(DWORD*)maxMP_ptr;
		}
	}

	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD2) & 0x8000) {
			if (!num2Last) {
				uintptr_t MP_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1A0 }); // current MP
				if (MP_ptr)  // check if null ptr
				{
					MP_value = *(DWORD*)((uintptr_t)MP_ptr);
				}

				MP_Flag = !MP_Flag;  // Freeze MP hotkey

				PlayToggleSound(MP_Flag);
				num2Last = true;
			}
		}
		else {
			num2Last = false;
		}
	}
	else {
		num2Last = false;
	}

	if (stamina_Flag)
	{
		uintptr_t stamina_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1B0 });
		if (stamina_ptr)  // check if null ptr
		{
			*(float*)((uintptr_t)stamina_ptr) = 0;  // if stamina flag is on, then write 0.0f to value at address stamina_ptr.
		}
	}

	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD3) & 0x8000) {
			if (!num3Last) {
				uintptr_t stamina_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1B0 });
				if (stamina_ptr)  // check if null ptr
				{
					stamina_value = *(float*)((uintptr_t)stamina_ptr);
				}

				stamina_Flag = !stamina_Flag;  // Freeze Stamina hotkey

				PlayToggleSound(stamina_Flag);
				num3Last = true;
			}
		}
		else {
			num3Last = false;
		}
	}
	else {
		num3Last = false;
	}

	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD4) & 0x8000) {
			if (!num4Last) {
				tech_Flag = !tech_Flag;  // Max Tech Bar hotkey

				PlayToggleSound(tech_Flag);
				num4Last = true;
			}
		}
		else {
			num4Last = false;
		}
	}
	else {
		num4Last = false;
	}

	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD5) & 0x8000) {
			if (!num5Last) {
				armiger_Flag = !armiger_Flag;  // Infinite Armiger hotkey

				PlayToggleSound(armiger_Flag);
				num5Last = true;
			}
		}
		else {
			num5Last = false;
		}
	}
	else {
		num5Last = false;
	}

	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD6) & 0x8000) {
			if (!num6Last) {
				money_Flag = !money_Flag;  // Money and other stats hotkey

				PlayToggleSound(money_Flag);
				num6Last = true;
			}
		}
		else {
			num6Last = false;
		}
	}
	else {
		num6Last = false;
	}

	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD7) & 0x8000) {
			if (!num7Last) {
				items_Flag = !items_Flag;  // Infinite Items hotkey

				PlayToggleSound(items_Flag);
				num7Last = true;
			}
		}
		else {
			num7Last = false;
		}
	}
	else {
		num7Last = false;
	}

	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD8) & 0x8000) {
			if (!num8Last) {
				exp_Flag = !exp_Flag;  // EXP Multiplier hotkey

				PlayToggleSound(exp_Flag);
				num8Last = true;
			}
		}
		else {
			num8Last = false;
		}
	}
	else {
		num8Last = false;
	}

	if (!(GetAsyncKeyState(VK_MENU) & 0x8000))
	{
		if (GetAsyncKeyState(VK_NUMPAD9) & 0x8000) {
			if (!num9Last) {
				MaxExp_Flag = !MaxExp_Flag;  // Max EXP hotkey

				PlayToggleSound(MaxExp_Flag);
				num9Last = true;
			}
		}
		else {
			num9Last = false;
		}
	}
	else {
		num9Last = false;
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD0) & 0x8000) {
			if (!altNum0Last) {
				stealth_Flag = !stealth_Flag;  // Stealth (Undetected) hotkey

				PlayToggleSound(stealth_Flag);
				altNum0Last = true;
			}
		}
		else {
			altNum0Last = false;
		}
	}
	else {
		altNum0Last = false;
	}

	if (summons_Flag)
	{
		Infinite_Summons(summonID);
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD1) & 0x8000) {
			if (!altNum1Last) {
				summons_Flag = !summons_Flag;  // Infinite Summons hotkey

				PlayToggleSound(summons_Flag);
				altNum1Last = true;
			}
		}
		else {
			altNum1Last = false;
		}
	}
	else {
		altNum1Last = false;
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD2) & 0x8000) {
			if (!altNum2Last) {
				elements_Flag = !elements_Flag;  // Infinite Elements hotkey

				PlayToggleSound(elements_Flag);
				altNum2Last = true;
			}
		}
		else {
			altNum2Last = false;
		}
	}
	else {
		altNum2Last = false;
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD3) & 0x8000) {
			if (!altNum3Last) {
				magic_Flag= !magic_Flag;  // Infinite Magic Use hotkey

				PlayToggleSound(magic_Flag);
				altNum3Last = true;
			}
		}
		else {
			altNum3Last = false;
		}
	}
	else {
		altNum3Last = false;
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD4) & 0x8000) {
			if (!altNum4Last) {
				cooldown_Flag = !cooldown_Flag;  // No Magic Cooldown hotkey

				PlayToggleSound(cooldown_Flag);
				altNum4Last = true;
			}
		}
		else {
			altNum4Last = false;
		}
	}
	else {
		altNum4Last = false;
	}

	if (time_Flag)
	{
		if (GetAsyncKeyState(VK_F2) & 0x8000) {
			if (!f2Last) {
				increase_Time_Of_Day();  // Increase Time hotkey

				PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
				f2Last = true;
			}
		}
		else {
			f2Last = false;
		}
		if (GetAsyncKeyState(VK_F3) & 0x8000) {
			if (!f3Last) {
				decrease_Time_Of_Day();  // Decrease Time hotkey

				PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
				f3Last = true;
			}
		}
		else {
			f3Last = false;
		}
	}
	else {
		f2Last = false;
		f3Last = false;
	}

	/*if (speed1_Freeze)
	{
		if (physics_Base)
		{
			*(float*)((uintptr_t)physics_Base + 0x88) = speed_Value;
		}
	}*/

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD5) & 0x8000) {
			if (!altNum5Last) {
				movement_Flag = !movement_Flag;  // Get Player Physics hotkey

				PlayToggleSound(movement_Flag);
				altNum5Last = true;
			}
		}
		else {
			altNum5Last = false;
		}
	}
	else {
		altNum5Last = false;
	}
	
	if (speed2_Flag)
	{
		PlayerSpeed_Function();
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD6) & 0x8000) {
			if (!altNum6Last) {
				speed2_Flag= !speed2_Flag;  // Player Speed 2 Teleport hotkey

				PlayToggleSound(speed2_Flag);
				altNum6Last = true;
			}
		}
		else {
			altNum6Last = false;
		}
	}
	else {
		altNum6Last = false;
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD7) & 0x8000) {
			if (!altNum7Last) {
				choc_Flag = !choc_Flag;  // Get Chocobo Stats hotkey

				PlayToggleSound(choc_Flag);
				altNum7Last = true;
			}
		}
		else {
			altNum7Last = false;
		}
	}
	else {
		altNum7Last = false;
	}
			
	/*if (choc_Base)
	{
		if (choc_stamina_flag)
		{
			if (*(uintptr_t*)((uintptr_t)choc_Base + 0xCC) != NULL)
			*(float*)((uintptr_t)choc_Base + 0xCC) = 100;
		}
		if (choc_trot_flag)
		{
			if (*(uintptr_t*)((uintptr_t)choc_Base + 0x2C) != NULL)
			*(float*)((uintptr_t)choc_Base + 0x2C) = choc_trot_value;
		}
		if (choc_sprint_flag)
		{
			if (*(uintptr_t*)((uintptr_t)choc_Base + 0x30) != NULL)
				*(float*)((uintptr_t)choc_Base + 0x30) = choc_sprint_value;
		}
		if (choc_jump_flag)
		{
			if (*(uintptr_t*)((uintptr_t)choc_Base + 0x40) != NULL)
			*(float*)((uintptr_t)choc_Base + 0x40) = choc_jump_value;
		}
	}*/
	
	if (car_Flag)
	{
		CarSpeed_Function();
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD8) & 0x8000) {
			if (!altNum8Last) {
				car_Flag = !car_Flag;  // Car Speed checkbox hotkey

				PlayToggleSound(car_Flag);
				altNum8Last = true;
			}
		}
		else {
			altNum8Last = false;
		}
	}
	else {
		altNum8Last = false;
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000)
	{
		if (GetAsyncKeyState(VK_NUMPAD9) & 0x8000) {
			if (!altNum9Last) {
				fuel_Flag = !fuel_Flag;  // Infinite Fuel hotkey

				PlayToggleSound(fuel_Flag);
				altNum9Last = true;
			}
		}
		else {
			altNum9Last = false;
		}
	}
	else {
		altNum9Last = false;
	}

	if (GetAsyncKeyState(VK_MENU) & 0x8000 && GetAsyncKeyState(VK_HOME) & 0x8000) 
	{
		deactivate_All();  // Deactivate all cheats/checkboxes

		PlaySoundA(MAKEINTRESOURCEA(101), dll_handle, SND_RESOURCE | SND_ASYNC);
	}

	ImGuiIO& io = ImGui::GetIO();
	fontManager.UpdateFont(io);

	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();

	// Refresh the actual presented buffer, including Proton/fullscreen changes.
	ID3D11Texture2D* currentBackBuffer = nullptr;
	HRESULT renderTargetResult = TRAINER_LOG_STATUS("p_swap_chain->GetBuffer", p_swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D),
		reinterpret_cast<void**>(&currentBackBuffer)));
	if (FAILED(renderTargetResult) || !currentBackBuffer)
		return TRAINER_LOG_STATUS("Original Present", p_present(p_swap_chain, sync_interval, flags));

	D3D11_TEXTURE2D_DESC backBufferDesc{};
	currentBackBuffer->GetDesc(&backBufferDesc);
	renderTargetResult = TRAINER_LOG_STATUS("p_device->CreateRenderTargetView", p_device->CreateRenderTargetView(currentBackBuffer, nullptr, &mainRenderTargetView));
	currentBackBuffer->Release();
	if (FAILED(renderTargetResult) || !mainRenderTargetView)
		return TRAINER_LOG_STATUS("Original Present", p_present(p_swap_chain, sync_interval, flags));

	// Keep layout and mouse coordinates in the same space as this backbuffer.
	ImGuiIO& renderIO = ImGui::GetIO();
	const ImVec2 windowDisplaySize = renderIO.DisplaySize;
	renderIO.DisplaySize = ImVec2(static_cast<float>(backBufferDesc.Width), static_cast<float>(backBufferDesc.Height));
	renderIO.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
	if (windowDisplaySize.x > 0.0f && windowDisplaySize.y > 0.0f)
	{
		const float scaleX = renderIO.DisplaySize.x / windowDisplaySize.x;
		const float scaleY = renderIO.DisplaySize.y / windowDisplaySize.y;
		// Convert each raw Win32 event once, even when ImGui defers its processing.
		static unsigned int lastScaledMouseEvent = 0;
		for (ImGuiInputEvent& event : ImGui::GetCurrentContext()->InputEventsQueue)
		{
			if (event.Type == ImGuiInputEventType_MousePos && event.EventId > lastScaledMouseEvent)
			{
				if (event.MousePos.PosX > -FLT_MAX && event.MousePos.PosY > -FLT_MAX)
				{
					event.MousePos.PosX *= scaleX;
					event.MousePos.PosY *= scaleY;
				}
				lastScaledMouseEvent = event.EventId;
			}
		}
	}

	ImGui::NewFrame();

			ImGui::GetIO().MouseDrawCursor = show;
	if (show)
	{
		ImGui::SetNextWindowSize(ImVec2(1000, 1000), ImGuiCond_FirstUseEver);

		const int appearanceStyleColorCount = fontManager.PushStyleColors();
		ImGuiStyle* style = &ImGui::GetStyle();
		style->WindowTitleAlign = ImVec2(0.5, 0.5);
				
		if (ImGui::Begin("Final Fantasy XV (ImGui Trainer)", NULL, ImGuiWindowFlags_NoCollapse))
		{
			fontManager.PushContentTextColor();
			
			float defaultHeight = ImGui::GetFrameHeight();
			float scale = fontManager.GetCurrentFontSize() / 35.0f;

			if (ImGui::BeginTabBar("MyTabBar"))
			{
				if (ImGui::BeginTabItem("Main"))
				{
					if (ImGui::Checkbox("Infinite Health", &godmode_Flag))
					{
						PlayToggleSound(godmode_Flag);
					}
					align_text("Numpad 0", ImGui::GetContentRegionAvail().x);

					uintptr_t health_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x14C });
					if (health_ptr) // check if null ptr
					{
						ImGui::Indent(42.0f);
						ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)health_ptr);
						ImGui::SameLine();
						ImGui::SetNextItemWidth(150.0f * scale);
						if (ImGui::InputScalar("Noctis Health", ImGuiDataType_U32, (DWORD*)((uintptr_t)health_ptr), NULL, NULL, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
						{
							PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						}
						ImGui::Unindent(42.0f);
					}
					
					if (ImGui::Checkbox("One Hit Kill", &ohk_Flag))
					{
						PlayToggleSound(ohk_Flag);
					}
					align_text("Numpad 1", ImGui::GetContentRegionAvail().x);
										
					if (ImGui::Checkbox("Super Damage", &damage_Flag))
					{
						PlayToggleSound(damage_Flag);
					}
					ImGui::SameLine();
					HelpMarker("When you activate this and attack enemy, it won't display the corresponding damage, but it should still give super damage. Watch how fast enemy HP depletes to confirm it's working.");

					if (ImGui::Checkbox("Ultra Damage", &damage2_Flag))
					{
						PlayToggleSound(damage2_Flag);
					}
					ImGui::SameLine();
					HelpMarker("When you activate this and attack enemy, it won't display the corresponding damage, but it should still give ultra damage. Watch how fast enemy HP depletes to confirm it's working.");
										
					if (ImGui::TreeNode("Stats"))
					{
						uintptr_t stats_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1C4 });
						if (stats_ptr)
						{
							ImGui::Indent(21.0f);
							if (ImGui::Checkbox("##FreezeStrengthStat", &stats_Strength_Flag))
							{
								stats_Strength_Val = *(DWORD*)((uintptr_t)stats_ptr + 0x0);
								
								PlayToggleSound(stats_Strength_Flag);
							}
							ImGui::SameLine();
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(stats_ptr) + 0x0);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputScalar("Strength (Physical Damage)", ImGuiDataType_U32, (DWORD*)((uintptr_t)(stats_ptr)+0x0), NULL, NULL, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
							{
								stats_Strength_Val = *(DWORD*)((uintptr_t)stats_ptr + 0x0);
								
								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SameLine();
							HelpMarker("Check the box next to it to freeze value. If you don't freeze it, the values will revert back when exiting menu. The values you input will not display on the menu, but it will still work as long as you change the value and freeze it.");

							if (ImGui::Checkbox("##FreezeVitalityStat", &stats_Vitality_Flag))
							{
								stats_Vitality_Val = *(DWORD*)((uintptr_t)stats_ptr + 0x4);
								
								PlayToggleSound(stats_Vitality_Flag);
							}
							ImGui::SameLine();
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(stats_ptr) + 0x4);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputScalar("Vitality (Physical Damage Resistance)", ImGuiDataType_U32, (DWORD*)((uintptr_t)(stats_ptr)+0x4), NULL, NULL, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
							{
								stats_Vitality_Val = *(DWORD*)((uintptr_t)stats_ptr + 0x4);
								
								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SameLine();
							HelpMarker("Check the box next to it to freeze value. If you don't freeze it, the values will revert back when exiting menu. The values you input will not display on the menu, but it will still work as long as you change the value and freeze it.");

							if (ImGui::Checkbox("##FreezeMagicStat", &stats_Magic_Flag))
							{
								stats_Magic_Val = *(DWORD*)((uintptr_t)stats_ptr + 0x8);
								
								PlayToggleSound(stats_Magic_Flag);
							}
							ImGui::SameLine();
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(stats_ptr) + 0x8);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputScalar("Magic (Magic Damage)", ImGuiDataType_U32, (DWORD*)((uintptr_t)(stats_ptr)+0x8), NULL, NULL, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
							{
								stats_Magic_Val = *(DWORD*)((uintptr_t)stats_ptr + 0x8);
								
								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SameLine();
							HelpMarker("Check the box next to it to freeze value. If you don't freeze it, the values will revert back when exiting menu. The values you input will not display on the menu, but it will still work as long as you change the value and freeze it.");

							if (ImGui::Checkbox("##FreezeSpiritStat", &stats_Spirit_Flag))
							{
								stats_Spirit_Val = *(DWORD*)((uintptr_t)stats_ptr + 0xC);
								
								PlayToggleSound(stats_Spirit_Flag);
							}
							ImGui::SameLine();
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(stats_ptr) + 0xC);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputScalar("Spirit (Magic Resistance)", ImGuiDataType_U32, (DWORD*)((uintptr_t)(stats_ptr)+0xC), NULL, NULL, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
							{
								stats_Spirit_Val = *(DWORD*)((uintptr_t)stats_ptr + 0xC);
								
								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SameLine();
							HelpMarker("Check the box next to it to freeze value. If you don't freeze it, the values will revert back when exiting menu. The values you input will not display on the menu, but it will still work as long as you change the value and freeze it.");
							ImGui::Unindent(21.0f);
						}
						ImGui::TreePop();
					}

					uintptr_t MP_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1A0 });
					if (MP_ptr) // check if null ptr
					{
						if (ImGui::Checkbox("Infinite MP", &MP_Flag))
						{
							MP_value = *(DWORD*)MP_ptr;
							
							PlayToggleSound(MP_Flag);
						}
						align_text("Numpad 2", ImGui::GetContentRegionAvail().x);

						//if (ImGui::InputScalar("MP", ImGuiDataType_U32, (DWORD*)((uintptr_t)MP_ptr)))
						//{
						//	MP_value = *(DWORD*)MP_ptr;
						
						// PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						//}
					}

					uintptr_t stamina_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1B0 });
					if (stamina_ptr) // check if null ptr
					{
						if (ImGui::Checkbox("Infinite Stamina", &stamina_Flag))
						{
							stamina_value = *(float*)stamina_ptr;
							
							PlayToggleSound(stamina_Flag);
						}
						align_text("Numpad 3", ImGui::GetContentRegionAvail().x);

						//if (ImGui::InputFloat("Stamina", (float*)stamina_ptr))
						//{
						//	stamina_value = *(float*)stamina_ptr;
						
						// PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						//}
					}

					if (ImGui::Checkbox("Max Tech Bar", &tech_Flag))
					{
						PlayToggleSound(tech_Flag);
					}
					align_text("Numpad 4", ImGui::GetContentRegionAvail().x);

					if (ImGui::Checkbox("Infinite Armiger", &armiger_Flag))
					{
						PlayToggleSound(armiger_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then attack enemy for the Armiger value to update.");
					align_text("Numpad 5", ImGui::GetContentRegionAvail().x);

					if (armiger_Base) // check if null ptr
					{
						ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(armiger_Base + 0x57B4));
						ImGui::SameLine();
						ImGui::SetNextItemWidth(150.0f * scale);
						if (ImGui::InputFloat("Armiger Value", (float*)(uintptr_t)(armiger_Base + 0x57B4), 0.0f, 0.0f, "%.0f", ImGuiInputTextFlags_EnterReturnsTrue))
						{
							PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						}
						ImGui::SameLine();
						HelpMarker("Change the value to 0 to get out of Armiger mode faster instead of sitting there and waiting for it cuz it's like watching paint dry fr.");
					}

					if (ImGui::Checkbox("Money, AP, Elements", &money_Flag))
					{
						PlayToggleSound(money_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then open Menu (Press Tab) for values to show.");
					align_text("Numpad 6", ImGui::GetContentRegionAvail().x);
					if (money_Flag)
					{
						if (money_base != NULL)
						{
							ImGui::Indent(42.0f);
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(money_base + 0x5650));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(180.0f * scale);
							if (ImGui::InputScalar("gil", ImGuiDataType_U32, (DWORD*)((uintptr_t)money_base + 0x5650), NULL, NULL, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
							{
								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}

							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(money_base + 0x565C));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(180.0f * scale);
							if (ImGui::InputScalar("AP", ImGuiDataType_U32, (DWORD*)((uintptr_t)money_base + 0x565C), NULL, NULL, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
							{
								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}

							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(money_base + 0x5794));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(180.0f * scale);
							if (ImGui::InputFloat("Fire Element", (float*)((uintptr_t)money_base + 0x5794), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue))
							{
								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}

							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(money_base + 0x5798));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(180.0f * scale);
							if (ImGui::InputFloat("Ice Element", (float*)((uintptr_t)money_base + 0x5798), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue))
							{
								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}

							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(money_base + 0x579C));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(180.0f * scale);
							if (ImGui::InputFloat("Lightning Element", (float*)((uintptr_t)money_base + 0x579C), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue))
							{
								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::Unindent(42.0f);
						}
					}

					if (ImGui::Checkbox("Infinite Items", &items_Flag))
					{
						PlayToggleSound(items_Flag);
					}
					align_text("Numpad 7", ImGui::GetContentRegionAvail().x);

					if (ImGui::Checkbox("EXP Multiplier", &exp_Flag))
					{
						PlayToggleSound(exp_Flag);
					}
					if (exp_Flag)
					{
						ImGui::SameLine(0.0f, 21.0f);
						ImGui::SetNextItemWidth(400.0f * scale);
						ImGui::SliderInt("##EXPMultiplier", &exp_multiplier, -50, 50);
					}
					align_text("Numpad 8", ImGui::GetContentRegionAvail().x);
					
					if (ImGui::Checkbox("Max EXP", &MaxExp_Flag))
					{
						PlayToggleSound(MaxExp_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then defeat a foe or win a battle. You can get to Max Level (Lvl. 120) very quick with this.");
					align_text("Numpad 9", ImGui::GetContentRegionAvail().x);

					if (ImGui::Checkbox("Stealth (Undetected)", &stealth_Flag))
					{
						PlayToggleSound(stealth_Flag);
					}
					ImGui::SameLine();
					HelpMarker("You will need to deactivate this if you're fighting a quest hunt boss or similar. I found that my attacks had no effect on certain quest bosses while this cheat was activated.");
					align_text("Alt+Numpad 0", ImGui::GetContentRegionAvail().x);

					static const char* items[] = { "Ramuh", "Titan", "Shiva", "Leviathan" };
					static int curSumID_Index = 0;
					if (ImGui::Checkbox("Instant Astral Summon Chance", &summons_Flag))
					{
						PlayToggleSound(summons_Flag);
					}
					ImGui::SameLine();
					ImGui::SetNextItemWidth(270.0f * scale);
					ImGui::Combo("##SelectAnAstral", &curSumID_Index, items, IM_ARRAYSIZE(items));
					if (summons_Flag)
					{
						Infinite_Summons(curSumID_Index);
					}
					ImGui::SameLine();
					HelpMarker("If you have this activated and no summon is appearing, try a different Astral. Every Astral has its own summoning conditions. It can vary based on whether the surrounding area is large or small. For example, Leviathan shows near areas with water.");
					align_text("Alt+Numpad 1", ImGui::GetContentRegionAvail().x);

					if (ImGui::Checkbox("Infinite Elements", &elements_Flag))
					{
						PlayToggleSound(elements_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then craft or procure some magic for it to take effect.");
					align_text("Alt+Numpad 2", ImGui::GetContentRegionAvail().x);

					if (ImGui::Checkbox("Infinite Magic Use", &magic_Flag))
					{
						PlayToggleSound(magic_Flag);
					}
					align_text("Alt+Numpad 3", ImGui::GetContentRegionAvail().x);

					if (ImGui::Checkbox("No Magic Cooldown", &cooldown_Flag))
					{
						PlayToggleSound(cooldown_Flag);
					}
					align_text("Alt+Numpad 4", ImGui::GetContentRegionAvail().x);

					if (ImGui::Checkbox("Infinite Fishing Line Durability", &fld_Flag))
					{
						PlayToggleSound(fld_Flag);
					}

					if (ImGui::Checkbox("Easy Fishing", &easyFish_Flag))
					{
						PlayToggleSound(easyFish_Flag);
					}

					if (ImGui::Checkbox("Change Time of Day", &time_Flag))
					{
						PlayToggleSound(time_Flag);
					}
					ImGui::SameLine();
					HelpMarker("F2: Fast Forward\nF3: Reverse");
					if (time_Flag)
					{
						ImGui::Indent(42.0f);
						if (ImGui::Button("+", ImVec2(130 * scale, 50 * scale)))
						{
							increase_Time_Of_Day();

							PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						}
						ImGui::SameLine();
						if (ImGui::Button("-", ImVec2(130 * scale, 50 * scale)))
						{
							decrease_Time_Of_Day();

							PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						}
						ImGui::Unindent(42.0f);
					}
					
					ImGui::NewLine();
					if (ImGui::Button("Deactivate All Cheats"))
					{
						deactivate_All();  // Deactivate all cheats/checkboxes

						PlaySoundA(MAKEINTRESOURCEA(101), dll_handle, SND_RESOURCE | SND_ASYNC);
					}
					ImGui::SameLine();
					HelpMarker("If you experience crashes, I suggest to deactivate all cheats before loading a saved game.");
					align_text("Alt+Home", ImGui::GetContentRegionAvail().x);

					ImGui::NewLine();

					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Movement"))
				{
					if (ImGui::Checkbox("Player Speed 1", &movement_Flag))
					{
						PlayToggleSound(movement_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then move a little bit for Player Speed to show. Default Speed value is 1.0. If speed value is 0, you will not be able to move. This might cause you to go through walls, like after watching a cutscene. Just so you know, you can get stuck in walls :) ... lmao");
					align_text("Alt+Numpad 5", ImGui::GetContentRegionAvail().x);
					if (movement_Flag)
					{
						if (physics_Base)  // check for null ptr
						{
							/*if (ImGui::Checkbox("##Speed1", &speed1_Freeze))
							{
								if (*(uintptr_t*)((uintptr_t)physics_Base + 0x88) != NULL)
								speed_Value = *(float*)((uintptr_t)physics_Base + 0x88);

								PlayToggleSound(speed1_Freeze);
							}
							ImGui::SameLine();*/
							ImGui::Indent(42.0f);
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(physics_Base + 0x88));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Player Speed", (float*)((uintptr_t)physics_Base + 0x88), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)physics_Base + 0x88) != NULL)
								speed_Value = *(float*)((uintptr_t)physics_Base + 0x88);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							
							ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 150.0f * scale);
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Edit Player Speed", &speed_Value, 0.0f, 0.0f, "%.3f");
							ImGui::SameLine();
							HelpMarker("Default value 1. Enable 'Freeze Player Speed' checkbox below to finalize edits.");

							if (ImGui::Checkbox("Freeze Player Speed", &speed1_Freeze))
							{
								PlayToggleSound(speed1_Freeze);
							}
							ImGui::Unindent(42.0f);
						}
					}
					ImGui::NewLine();
					
					if (ImGui::Checkbox("Fly", &speed2_Flag))
					{
						PlayToggleSound(speed2_Flag);
					}
					if (speed2_Flag)
					{
						ImGui::SameLine();
						ImGui::SetNextItemWidth(220.0f * scale);
						ImGui::SliderFloat("Fly speed", &flySpeed, 0.05f, 1.4f, "%.2f");
					}
					ImGui::SameLine();
					HelpMarker("Fly controls: \nForwards - Caps Lock key\nSpace bar - Upwards or in whichever direction the camera is facing\nSpeed up - R key\nSlow down - Y key\n\nActivate this then move a little for it to fetch the addresses for coordinates. Use this in conjunction with 'Float in air' to fly. The Caps Lock hotkey works best when you are standing still meaning while not pressing the WASD keys. However, the Space bar key should work even while you're moving. The Space bar key can be used to launch yourself in the air and fly. If you find that you stopped moving or are pausing a lot even though you are pressing the hotkey to move forward, try jumping or doing a roll and then continue pressing the hotkey. If you find that this cheat has completely stopped working, you probably need to free up the game's memory or finish the quest (hunt or similar) that you're on. To free up the game's memory, you can travel to another area such as by car, let Ignis drive and fast travel to any location (initiate a loading screen by doing so). Also, lol don't press the hotkey during a cutscene. You might get stuck.");
					align_text("Alt+Numpad 6", ImGui::GetContentRegionAvail().x);

					if (ImGui::TreeNode("Player Coordinates"))
					{
						if (pCoords)
						{
							float* posx_ptr = reinterpret_cast<float*>((uintptr_t)pCoords + 0x10);
							float* posy_ptr = reinterpret_cast<float*>((uintptr_t)pCoords + 0x18);
							float* posz_ptr = reinterpret_cast<float*>((uintptr_t)pCoords + 0x14);

							ImGui::Indent(21.0f);
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)posx_ptr);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Player X", posx_ptr, 0.0f, 0.0f, "%.2f", ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_ReadOnly);

							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)posy_ptr);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Player Y", posy_ptr, 0.0f, 0.0f, "%.2f", ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_ReadOnly);

							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)posz_ptr);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Player Z", posz_ptr, 0.0f, 0.0f, "%.2f", ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_ReadOnly);
							ImGui::Unindent(21.0f);
						}
						ImGui::TreePop();
					}
					ImGui::SameLine();
					HelpMarker("Addresses and values will show after activating 'Fly' cheat and moving a little. Values are read-only.");

					ImGui::Indent(42.0f);
					if (ImGui::Checkbox("Float in air", &jumps_Flag))
					{
						PlayToggleSound(jumps_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Use this in conjunction with 'Fly' cheat to float in the air.");
					ImGui::Unindent(42.0f);
					ImGui::NewLine();
					
					if (ImGui::Checkbox("Get Chocobo Stats", &choc_Flag))
					{
						PlayToggleSound(choc_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Mount a Chocobo first, then activate this for stats to show.");
					align_text("Alt+Numpad 7", ImGui::GetContentRegionAvail().x);
					if (choc_Flag)
					{
						if (choc_Base)
						{
							/*if (ImGui::Checkbox("##InfiniteChocStamina", &choc_stamina_flag))
							{
								if (*(uintptr_t*)((uintptr_t)choc_Base + 0xCC) != NULL)
								choc_stamina_value = *(float*)((uintptr_t)choc_Base + 0xCC);
								
								PlayToggleSound(choc_stamina_flag);
							}
							ImGui::SameLine();*/
							ImGui::Indent(42.0f);
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(choc_Base + 0xCC));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Chocobo Stamina", (float*)(uintptr_t)(choc_Base + 0xCC), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)choc_Base + 0xCC) != NULL)
								choc_stamina_value = *(float*)((uintptr_t)choc_Base + 0xCC);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 150.0f * scale);
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Edit Chocobo Stamina", &val_Stamina, 0.0f, 0.0f, "%.3f");
							ImGui::SameLine();
							HelpMarker("Default Chocobo Stamina is 60 and it can go up to 100 with upgrades, i think. Enable 'Freeze Chocobo Stats' checkbox below to finalize edits.");
							ImGui::NewLine();

							/*if (ImGui::Checkbox("##FreezeChocTrot", &choc_trot_flag))
							{
								if (*(uintptr_t*)((uintptr_t)choc_Base + 0x2C) != NULL)
								choc_trot_value = *(float*)((uintptr_t)choc_Base + 0x2C);

								PlayToggleSound(choc_trot_flag);
							}
							ImGui::SameLine();*/
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(choc_Base + 0x2C));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Chocobo Trot Speed", (float*)((uintptr_t)choc_Base + 0x2C), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)choc_Base + 0x2C) != NULL)
								choc_trot_value = *(float*)((uintptr_t)choc_Base + 0x2C);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 150.0f * scale);
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Edit Chocobo Trot Speed", &val_Trot, 0.0f, 0.0f, "%.3f");
							ImGui::SameLine();
							HelpMarker("Default Trot Speed is 9.0. Enable 'Freeze Chocobo Stats' checkbox below to finalize edits.");
							ImGui::NewLine();

							/*if (ImGui::Checkbox("##FreezeChocSprint", &choc_sprint_flag))
							{
								if (*(uintptr_t*)((uintptr_t)choc_Base + 0x30) != NULL)
									choc_sprint_value = *(float*)((uintptr_t)choc_Base + 0x30);
								
								PlayToggleSound(choc_sprint_flag);
							}
							ImGui::SameLine();*/
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(choc_Base + 0x30));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Chocobo Sprint Speed", (float*)((uintptr_t)choc_Base + 0x30), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)choc_Base + 0x30) != NULL)
									choc_sprint_value = *(float*)((uintptr_t)choc_Base + 0x30);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 150.0f * scale);
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Edit Chocobo Sprint Speed", &val_Sprint, 0.0f, 0.0f, "%.3f");
							ImGui::SameLine();
							HelpMarker("Default Sprint Speed is 12.5. Enable 'Freeze Chocobo Stats' checkbox below to finalize edits.");
							ImGui::NewLine();

							/*if (ImGui::Checkbox("##FreezeChocJump", &choc_jump_flag))
							{
								if (*(uintptr_t*)((uintptr_t)choc_Base + 0x40) != NULL)
								choc_jump_value = *(float*)((uintptr_t)choc_Base + 0x40);

								PlayToggleSound(choc_jump_flag);
							}
							ImGui::SameLine();*/
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(choc_Base + 0x40));
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Chocobo Jump Height", (float*)((uintptr_t)choc_Base + 0x40), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)choc_Base + 0x40) != NULL)
								choc_jump_value = *(float*)((uintptr_t)choc_Base + 0x40);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 150.0f * scale);
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Edit Chocobo Jump Height", &val_Jump, 0.0f, 0.0f, "%.3f");
							ImGui::SameLine();
							HelpMarker("Default Jump Height is 2.650. Enable 'Freeze Chocobo Stats' checkbox below to finalize edits.");
							
							if (ImGui::Checkbox("Freeze Chocobo Stats", &choc_Freeze))
							{
								PlayToggleSound(choc_Freeze);
							}
							ImGui::Unindent(42.0f);
						}
					}
					ImGui::NewLine();

					if (ImGui::Checkbox("Car Speed", &car_Flag))
					{
						PlayToggleSound(car_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Car Speed controls:\nSuper Speed - R\nSuper Brakes - G\nYou need to pick up a bit of speed/momentum (while pressing the hotkey) for it to start working.");
					align_text("Alt+Numpad 8", ImGui::GetContentRegionAvail().x);
					
					if (ImGui::Checkbox("Infinite Gas", &fuel_Flag))
					{
						PlayToggleSound(fuel_Flag);
					}
					align_text("Alt+Numpad 9", ImGui::GetContentRegionAvail().x);

					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Actor"))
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
					const MonsterSpawnState spawnState = monsterSpawn.state.load(std::memory_order_acquire);
					const bool busy = spawnState == MonsterSpawnState::QueuedForGameThread ||
						spawnState == MonsterSpawnState::LoadingResource ||
						spawnState == MonsterSpawnState::WaitingForCharacter ||
						spawnState == MonsterSpawnState::WaitingForActor;

					ImGui::TextUnformatted("Spawn an entity");
					ImGui::TextDisabled("Choose an entry, then spawn it near your character.");
					static const char* categoryChoices[] = {
						"All entities", "Monsters", "Daemons", "Soldiers", "Bosses",
						"Other enemies", "Wildlife", "People", "Story characters",
						"Objects", "Equipment"
					};
					ImGui::SetNextItemWidth(220.0f * scale);
					ImGui::Combo("Category", &category, categoryChoices, IM_ARRAYSIZE(categoryChoices));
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
					ImGui::TextDisabled("Other entries have not been tested yet; large or scene-specific ones may fail.");
					if (std::strcmp(selected.path,
						"character/bo/bo10/entry/bo10_000_garuda.ebex") == 0)
						ImGui::TextWrapped("Garuda uses her quest arena during some attacks and may leave this area.");

					if (busy)
						ImGui::BeginDisabled();
					if (ImGui::Button("Spawn selected entity"))
					{
						if (QueueMonsterSpawn(selected.path, selected.fixId, selected.name))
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
						ImGui::Text("Spawned %s.", monsterSpawn.displayName.c_str());
						break;
					case MonsterSpawnState::Failed: ImGui::TextWrapped("Spawn failed: %s", monsterSpawn.error.c_str()); break;
					}
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Misc"))
				{
					fontManager.FontCombo(dll_handle);
					fontManager.ColorControls(dll_handle);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Notes"))
				{
					ImGui::Text("If you experience crashes, I suggest deactivating all cheats before loading a saved game.");
					ImGui::EndTabItem();
				}

				ImGui::EndTabBar();
			}
			ImGui::PopStyleColor();
			ImGui::PopStyleColor(appearanceStyleColorCount);

			ImGui::End();
		}
	}
	ImGui::EndFrame();
	ImGui::Render();

	ID3D11RenderTargetView* previousRenderTargets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
	ID3D11DepthStencilView* previousDepthStencil = nullptr;
	p_context->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,
		previousRenderTargets, &previousDepthStencil);
	p_context->OMSetRenderTargets(1, &mainRenderTargetView, nullptr);
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	TrainerLog::Submitted(show,
		static_cast<int>(ImGui::GetDrawData()->DisplaySize.x), static_cast<int>(ImGui::GetDrawData()->DisplaySize.y),
		ImGui::GetDrawData()->TotalVtxCount, ImGui::GetDrawData()->TotalIdxCount);
	p_context->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,
		previousRenderTargets, previousDepthStencil);
	for (ID3D11RenderTargetView* target : previousRenderTargets)
		if (target) target->Release();
	if (previousDepthStencil) previousDepthStencil->Release();
	// Never retain a startup buffer across Present or ResizeBuffers.
	mainRenderTargetView->Release();
	mainRenderTargetView = nullptr;

	const auto result = TRAINER_LOG_STATUS("Original Present", p_present(p_swap_chain, sync_interval, flags));
	if (Detach_ImGui)
		Shutdown();
	return result;
}

DWORD __stdcall EjectThread(LPVOID lpParameter)
{
	Sleep(750);
	TrainerLog::Close();
    FreeLibraryAndExitThread(dll_handle, 0);
	return 0;
}

void Shutdown()
{
    TrainerLog::Write("Shutdown requested; restoring trainer hooks and rendering state.");
    TrainerLog::Flush();
	fontManager.SaveConfiguration();
	// Cleanup
	if (TRAINER_LOG_STATUS("MH_DisableHook", MH_DisableHook(MH_ALL_HOOKS)) != MH_OK)
	{
		return;
	}
	if (TRAINER_LOG_STATUS("MH_Uninitialize", MH_Uninitialize()) != MH_OK)
	{
		return;
	}
	ReleaseTrainerXInputModule(); // Release XInput only if this trainer loaded it.

	// Prevent game threads from executing hooks while their bytes are restored.
	auto suspendedThreads = SuspendOtherProcessThreads();

	// ******* Restore bytes back when uninjecting cheat ******** //

	// Godmode & One Hit Kill hook
	uintptr_t module_address0 = moduleBase + 0x1D5A27;
	setmemory_back((void*)module_address0, (BYTE*)"\x8B\x83\xA0\x01\x00\x00\x2B\x02\x8B\x8B\xA4\x01\x00\x00", 14);
	uintptr_t module_addressMaxHealth = moduleBase + 0x1D5987;
	setmemory_back((void*)module_addressMaxHealth,
		(BYTE*)"\x8B\x83\xA4\x01\x00\x00\x2B\x02\x8B\x8B\xA8\x01\x00\x00", 14);

	// Max Tech Bar hook
	uintptr_t module_address7 = moduleBase + 0x7349558;
	setmemory_back((void*)module_address7, (BYTE*)"\xF3\x0F\x10\x81\xC4\x57\x00\x00\xF3\x0F\x5D\xC1\xF3\x0F\x11\x81\xC0\x57\x00\x00", 20);

	// Infinite Armiger hook
	uintptr_t module_address15 = moduleBase + 0x7348FA6;
	setmemory_back((void*)module_address15, (BYTE*)"\x72\x0C\xF3\x0F\x10\x81\xB8\x57\x00\x00\xF3\x0F\x5D\xC1", 14);

	// Money hook
	uintptr_t module_address5 = moduleBase + 0x7B38E0;
	setmemory_back((void*)module_address5, (BYTE*)"\xE9\xEB\xC1\xB8\x06\xCC\xCC\xCC\xCC\xCC\xCC\xCC\xCC\xCC", 14);
	
	// Infinite Items hook
	uintptr_t module_address4 = moduleBase + 0x7B8BC4;
	setmemory_back((void*)module_address4, (BYTE*)"\x89\x4E\x04\x8B\xD8\x85\xC0\x7E\x45\x41\xB0\x01\x8B\xD7", 14);

	// EXP Multiplier and Max EXP hook
	uintptr_t module_address6 = moduleBase + 0x77E467;
	setmemory_back((void*)module_address6, (BYTE*)"\x89\x9E\x98\x06\x00\x00\x8B\xEB\x49\x8B\x4D\x00\x2B\xAC\x24\x88\x00\x00\x00", 19);

	// Stealth (Undetected) hook
	uintptr_t module_address16 = moduleBase + 0x2659DD;
	setmemory_back((void*)module_address16, (BYTE*)"\xE8\x5E\x01\x00\x00\x45\x0F\xB6\xCC\x41\x0F\x28\xD4\x48\x8B\xD3", 16);

	// Instant Summons hook
	uintptr_t module_address17_0 = moduleBase + 0x30FD87;
	setmemory_back((void*)module_address17_0, (BYTE*)"\xF3\x0F\x5C\xC8\x0F\x2F\xCE\xF3\x0F\x11\x4B\x20\x73\x1C", 14);
	// Ignore Summon Limit hook
	uintptr_t module_address17_1 = moduleBase + 0x30F9D3;
	setmemory_back((void*)module_address17_1, (BYTE*)"\x0F\x2F\x73\x2C\x72\x13\x48\x8B\xCB\xE8\x7F\x29\x00\x00", 14);
	// Invoke Specific Summon hook
	uintptr_t module_address17_2 = moduleBase + 0x63D0C1A;
	setmemory_back((void*)module_address17_2, (BYTE*)"\x83\x79\x64\x00\x89\xD7\x48\x89\xCB\xC6\x81\xC0\x03\x00\x00\x00", 16);

	// Infinite Elements hook
	uintptr_t module_address8 = moduleBase + 0x734EF47;
	setmemory_back((void*)module_address8, (BYTE*)"\xF3\x0F\x11\xB4\xB3\x70\x57\x00\x00\xF3\x0F\x5C\xF1\x48\x8D\x8B\x78\x5E\x00\x00", 20);

	// Infinite Magic Use hook
	uintptr_t module_address9 = moduleBase + 0x7BB565;
	setmemory_back((void*)module_address9, (BYTE*)"\x89\x47\x28\x8B\x44\x24\x38\x89\x47\x2C\x89\x5F\x04\x8B\xF3", 15);

	// No Magic Cooldown hook
	uintptr_t module_address10 = moduleBase + 0x63B4C88;
	setmemory_back((void*)module_address10, (BYTE*)"\xF3\x0F\x5D\x4B\x08\x0F\x2F\x4B\x08\xF3\x0F\x11\x4B\x04", 14);

	// Infinite Fishing Line Durability hook
	uintptr_t module_address18 = moduleBase + 0x14FBEE;
	setmemory_back((void*)module_address18, (BYTE*)"\x76\x0F\xF3\x0F\x10\x83\xF0\x00\x00\x00\xF3\x0F\x5D\xC1", 14);

	// Easy Fishing hook
	uintptr_t module_address19 = moduleBase + 0x6D9152C;
	setmemory_back((void*)module_address19, (BYTE*)"\x76\x0C\xF3\x0F\x10\x80\x98\x03\x00\x00\xF3\x0F\x5D\xC1", 14);

	// Time of Day hook
	uintptr_t module_address21 = moduleBase + 0xEE6C991;
	setmemory_back((void*)module_address21, (BYTE*)"\xF3\x48\x0F\x2C\xC0\x48\x89\x43\x20\x75\x03\x48\x01\x03", 14);
	
	// Get Player Physics hook
	uintptr_t module_address3 = moduleBase + 0x83604BD;
	setmemory_back((void*)module_address3, (BYTE*)"\x0F\x28\x99\x80\x00\x00\x00\x0F\x28\xCC\x41\x0F\x59\x18", 14);
	// Restore Player Speed back //
	if (physics_Base)
	{
		*reinterpret_cast<float*>((uintptr_t)physics_Base + 0x88) = 1.0f;
	}

	// Get View Angles hook
	uintptr_t module_address12 = moduleBase + 0x650FB4E;
	setmemory_back((void*)module_address12, (BYTE*)"\xF3\x0F\x59\x05\x2A\x60\xB7\xFC\xF3\x0F\x5C\xD8\xF3\x0F\x11\x59\x04", 17);
	
	// Get Player Coordinates hook
	uintptr_t module_address13 = moduleBase + 0x8360507;
	setmemory_back((void*)module_address13, (BYTE*)"\x0F\x58\xE0\x0F\x58\x61\x30\x41\x0F\x29\x20\x66\x0F\x7F\x61\x10", 16);

	// Infinite Jumps (float/fly) hook
	uintptr_t module_address20 = moduleBase + 0xD40E212;
	setmemory_back((void*)module_address20, (BYTE*)"\x66\x89\x87\x28\x01\x00\x00\x0F\xB6\x42\x2A\x88\x87\x2A\x01\x00\x00", 17);
	
	// Get Chocobo Stats hook
	uintptr_t module_address1 = moduleBase + 0x115F712;
	setmemory_back((void*)module_address1, (BYTE*)"\xF3\x0F\x10\xBB\xCC\x00\x00\x00\xF3\x0F\x10\x8F\x48\x02\x00\x00", 16);
	// Restore chocobo stats back on uninject //
	if (choc_Base)
	{
		*(float*)((uintptr_t)choc_Base + 0x2C) = 9.0;  // default trot speed
		*(float*)((uintptr_t)choc_Base + 0x30) = 12.5;  // default trot speed
		*(float*)((uintptr_t)choc_Base + 0x40) = 2.650;  // default jump height
	}

	// Car Speed hook
	uintptr_t functionBaseAddress = reinterpret_cast<uintptr_t>(functionAddress);
	uintptr_t module_address14 = functionBaseAddress + 0x6230;
	setmemory_back((void*)module_address14, (BYTE*)"\x8B\x81\x4C\x01\x00\x00\x89\x02\x8B\x81\x50\x01\x00\x00", 14);

	// Infinite Fuel hook
	uintptr_t module_address11 = moduleBase + 0x724169;
	setmemory_back((void*)module_address11, (BYTE*)"\xF3\x0F\x5C\xCE\xF3\x0F\x5F\xC8\xF3\x0F\x11\x4B\x04\x48\x8B\xCB", 16);
	
	// Anti-Debug patch hook
	/*uintptr_t module_address2 = moduleBase + 0x3B78D7;
	setmemory_back((void*)module_address2, (BYTE*)"\x48\x8B\x0B\x48\x8B\x01\x48\x83\xC4\x20\x5B\x48\xFF\x60\x30", 15);*/

	ResumeProcessThreads(suspendedThreads);

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	if (mainRenderTargetView) { mainRenderTargetView->Release(); mainRenderTargetView = NULL; }
	if (p_context) { p_context->Release(); p_context = NULL; }
	if (p_device) { p_device->Release(); p_device = NULL; }
	TRAINER_LOG_WIN32("SetWindowLongPtr", SetWindowLongPtr(window, GWLP_WNDPROC, (LONG_PTR)(oWndProc)));

	CreateThread(0, 0, EjectThread, 0, 0, 0);
}

//"main" loop
int WINAPI main()
{
    TrainerLog::WorkerSession logSession(dll_handle, "DX11");
	Sleep(3000);

	bool presentReady = false;
	for (int attempt = 0; attempt < 5 && !presentReady; ++attempt)
	{
		presentReady = TRAINER_LOG_BOOL("get_present_pointer", get_present_pointer());
		if (!presentReady) Sleep(1000);
	}
	if (!presentReady)
		return 1;

	MH_STATUS status = TRAINER_LOG_STATUS("MH_Initialize", MH_Initialize());
	if (status != MH_OK)
	{
		return 1;
	}

	// Install the keyboard, mouse, and controller menu-capture hooks.
	if (!CreateInputHooks())
	{
		TRAINER_LOG_STATUS("MH_Uninitialize", MH_Uninitialize());
		ReleaseTrainerXInputModule(); // Undo partial input setup.
		return 1;
	}

	if (TRAINER_LOG_STATUS("MH_CreateHook detour_present", MH_CreateHook(reinterpret_cast<void**>(p_present_target), &detour_present, reinterpret_cast<void**>(&p_present))) != MH_OK) {
		TRAINER_LOG_STATUS("MH_Uninitialize", MH_Uninitialize());
		ReleaseTrainerXInputModule(); // Undo input setup on render-hook failure.
		return 1;
	}

	SetupGameHooks();
    TrainerLog::Write("Existing game hook setup completed.");
    TrainerLog::Flush();

	if (TRAINER_LOG_STATUS("MH_EnableHook", MH_EnableHook(MH_ALL_HOOKS)) != MH_OK) {
		TRAINER_LOG_STATUS("MH_Uninitialize", MH_Uninitialize());
		ReleaseTrainerXInputModule(); // Undo input setup if hooks cannot start.
		return 1;
	}
		
	TrainerLog::Ready();

    while (true)
	{
        TrainerLog::Heartbeat();
		if (GetAsyncKeyState(VK_MENU) & 0x8000 && GetAsyncKeyState(VK_END) & 0x8000)
		{
			Detach_ImGui = true;
			break;
		}
		Sleep(10);
	}
}


BOOL __stdcall DllMain(HINSTANCE hModule, DWORD dwReason, LPVOID lpReserved)
{
	if (dwReason == DLL_PROCESS_ATTACH)
	{
		dll_handle = hModule;
		CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)main, NULL, 0, NULL);
	}
	else if (dwReason == DLL_PROCESS_DETACH)
	{

	}
	return TRUE;
}
