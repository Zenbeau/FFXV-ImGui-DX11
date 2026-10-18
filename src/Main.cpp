#include "TrainerRenderGate.h"
#define TRAINER_MENU_INPUT_IMPLEMENTATION
#include "TrainerMenuInput.h"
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

#include <Windows.h>
#include <TlHelp32.h>
#include <iostream>
#include <vector>
#include <cstdint>
#include <cmath> // For sin and cos functions
#include <mmsystem.h>  // for playing sounds
#pragma comment(lib, "Winmm.lib")  // for playing sounds

#include "globals.h"
#include "EntitySpawner.h"

#include <fstream>   // for std::ifstream
#include <string>    // for std::string, std::getline
#include <algorithm> // for std::clamp
#include <cstring>   // memset, memcpy
#include "../ext/assets/Font.h"
#include "TrainerLayout.h"
#include "appearance.h"
// Globals
HINSTANCE dll_handle;
bool Detach_ImGui = false;
bool disableAllHotkeys = false;
extern "C" {
    volatile BYTE movementInputAllowed = 0;
    uintptr_t speed1OverrideBase = 0;
    float speed1OriginalValue = 1.0f;
    float speed1AppliedValue = 1.0f;
}
static bool hotkeyBlockChordLast = false;
static bool deactivateChordLast = false;

// boolean checks to avoid 0x8000 hotkeys from spamming
bool num0Last = false, num1Last = false, num2Last = false, num3Last = false, num4Last = false;
bool num5Last = false, num6Last = false, num7Last = false, num8Last = false, num9Last = false;
bool altNum0Last = false, altNum1Last = false, altNum2Last = false, altNum3Last = false, altNum4Last = false;
bool altNum5Last = false, altNum6Last = false, altNum7Last = false, altNum8Last = false, altNum9Last = false;
bool f2Last = false, f3Last = false;

// Hotkey blocking locks activation/settings shortcuts; active cheat controls keep working.
static bool CheatKeyDown(int key) {
    return !disableAllHotkeys && GetForegroundWindow() == window &&
        (GetAsyncKeyState(key) & 0x8000) != 0;
}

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


struct SavedTrainerPatch { void* address; std::vector<BYTE> bytes; };
static std::vector<SavedTrainerPatch> savedTrainerPatches;

// Function for access rights to a specific memory with specific length ... setting bytes / hook/inject
bool Far_Hook(void* hookAddress, void* functionA, size_t len)
{

	if (len < 14)
	{
		return false;
	}

	DWORD protection;
	if (!TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(hookAddress, len, PAGE_EXECUTE_READWRITE, &protection)))
        return false;
    auto saved = std::find_if(savedTrainerPatches.begin(), savedTrainerPatches.end(),
        [hookAddress](const SavedTrainerPatch& patch) { return patch.address == hookAddress; });
    if (saved == savedTrainerPatches.end())
        savedTrainerPatches.push_back({ hookAddress, std::vector<BYTE>(static_cast<BYTE*>(hookAddress), static_cast<BYTE*>(hookAddress) + len) });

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
    const auto saved = std::find_if(savedTrainerPatches.begin(), savedTrainerPatches.end(),
        [AddressHere](const SavedTrainerPatch& patch) { return patch.address == AddressHere; });
    if (saved == savedTrainerPatches.end()) return; // This hook was never installed.
    value = const_cast<BYTE*>(saved->bytes.data());
    Length = static_cast<unsigned int>(saved->bytes.size());
    DWORD Protector;
    if (!TRAINER_LOG_WIN32("VirtualProtect", VirtualProtect(AddressHere, Length, PAGE_EXECUTE_READWRITE, &Protector)))
        return;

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

// Ghidra: ActorManager input +0x21, FieldMode pause +0x1D4/layer +0xA4,
// MenuSystem pause-reference count +0x1E4. No native functions are called here.
static bool CanUseTrainerMovement()
{
    if (!TrainerMenuInput::Ready() || show || Detach_ImGui ||
        !window || GetForegroundWindow() != window) return false;
    __try {
        const uintptr_t manager = *reinterpret_cast<uintptr_t*>(moduleBase + 0x45DAB78);
        const uintptr_t field = *reinterpret_cast<uintptr_t*>(moduleBase + 0x45DF738);
        const uintptr_t menus = *reinterpret_cast<uintptr_t*>(moduleBase + 0x45DCDE8);
        if (!manager || !field || !menus ||
            !*reinterpret_cast<BYTE*>(manager + 0x21) ||
            *reinterpret_cast<int*>(field + 0x88) != 13 ||
            *reinterpret_cast<int*>(menus + 0x1E4) != 0 ||
            *reinterpret_cast<int*>(field + 0x1D4) != 0) return false;
        const unsigned layer = *reinterpret_cast<unsigned*>(field + 0xA4);
        if ((layer - 1u < 6u || layer == 11u) &&
            (*reinterpret_cast<unsigned*>(field + 0xB0) & ~4u)) return false;
        const uintptr_t actor = *reinterpret_cast<uintptr_t*>(manager + 0x4408);
        if (!actor || !*reinterpret_cast<BYTE*>(actor + 0x1AAB)) return false;
        const uintptr_t pad = *reinterpret_cast<uintptr_t*>(actor + 0x1AC0);
        return pad && *reinterpret_cast<BYTE*>(pad + 0xEE8) &&
            *reinterpret_cast<BYTE*>(pad + 0x18);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void RestorePlayerSpeedOverride()
{
    const uintptr_t physics = speed1OverrideBase;
    if (!physics) return;
    __try {
        // Preserve a newer native value if the game has already replaced our override.
        float* value = reinterpret_cast<float*>(physics + 0x88);
        if (*value == speed1AppliedValue) *value = speed1OriginalValue;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    speed1OverrideBase = 0;
}

static void UpdateTrainerMovementGuard()
{
    movementInputAllowed = CanUseTrainerMovement() ? 1 : 0;
    if (!movementInputAllowed || !movement_Flag || !speed1_Freeze)
        RestorePlayerSpeedOverride();
}

void PlayerSpeed_Function()
{
    if (!CanUseTrainerMovement()) return;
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
    if (show || GetForegroundWindow() != window) return;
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
			InstallTrainerInputWndProc(window);
			ImGui::CreateContext();
			ImGuiIO& io = ImGui::GetIO();
			fontManager.LoadFont(io);
			//io.ConfigFlags = ImGuiConfigFlags_NoMouseCursorChange;
			io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
			io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
			const bool menuPlatformReady = TRAINER_LOG_BOOL("ImGui_ImplWin32_Init", ImGui_ImplWin32_Init(window));
			const bool menuRendererReady = TRAINER_LOG_BOOL("ImGui_ImplDX11_Init", ImGui_ImplDX11_Init(p_device, p_context));
			init = true;
            TrainerMenuInput::SetReady(menuPlatformReady && menuRendererReady);
			TrainerLog::Write("ImGui renderer initialization completed; window valid=%s.", IsWindow(window) ? "yes" : "no");
			TrainerLog::Flush();
		}
		else
			return TRAINER_LOG_STATUS("Original Present", p_present(p_swap_chain, sync_interval, flags));
	}
    if (!TrainerMenuInput::Ready()) return p_present(p_swap_chain, sync_interval, flags);

	HandleTrainerMenuHotkey();
    UpdateTrainerMovementGuard();

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD0)) {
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

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD1)) {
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

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD2)) {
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

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD3)) {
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

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD4)) {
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

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD5)) {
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

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD6)) {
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

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD7)) {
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

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD8)) {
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

	if (!(CheatKeyDown(VK_MENU)))
	{
		if (CheatKeyDown(VK_NUMPAD9)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD0)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD1)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD2)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD3)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD4)) {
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
		if (CheatKeyDown(VK_F2)) {
			if (!f2Last) {
				increase_Time_Of_Day();  // Increase Time hotkey

				PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
				f2Last = true;
			}
		}
		else {
			f2Last = false;
		}
		if (CheatKeyDown(VK_F3)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD5)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD6)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD7)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD8)) {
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

	if (CheatKeyDown(VK_MENU))
	{
		if (CheatKeyDown(VK_NUMPAD9)) {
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

    const bool blockChord = GetForegroundWindow() == window &&
        (GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
        (GetAsyncKeyState(VK_MENU) & 0x8000) && (GetAsyncKeyState(VK_HOME) & 0x8000);
    if (blockChord && !hotkeyBlockChordLast) {
        disableAllHotkeys = !disableAllHotkeys;
        PlayToggleSound(disableAllHotkeys);
    }
    hotkeyBlockChordLast = blockChord;
    const bool deactivateChord = CheatKeyDown(VK_MENU) && CheatKeyDown(VK_HOME) &&
        !(GetAsyncKeyState(VK_CONTROL) & 0x8000);
    if (deactivateChord && !deactivateChordLast) {
        deactivate_All();
        PlaySoundA(MAKEINTRESOURCEA(101), dll_handle, SND_RESOURCE | SND_ASYNC);
    }
    deactivateChordLast = deactivateChord;

	ImGuiIO& io = ImGui::GetIO();
	fontManager.UpdateFont(io);

	ImGui_ImplDX11_NewFrame();
	ConfigureTrainerInputNavigation(window);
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

	UpdateTrainerMouseCoordinates(backBufferDesc.Width, backBufferDesc.Height);

	ImGui::NewFrame();
	FinishTrainerInputFrame(window);
    UpdateTrainerMovementGuard();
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
					align_text(nullptr, TextAlignment::BeginTab);
					align_text("Numpad 0");
					if (ImGui::Checkbox("Infinite Health", &godmode_Flag))
					{
						PlayToggleSound(godmode_Flag);
					}

					uintptr_t health_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x14C });
					if (health_ptr) // check if null ptr
					{
						align_text(nullptr, TextAlignment::BeginChildren);
						ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)health_ptr);
						ImGui::SameLine();
						ImGui::SetNextItemWidth(150.0f * scale);
						if (ImGui::InputScalar("Noctis Health", ImGuiDataType_U32, (DWORD*)((uintptr_t)health_ptr), NULL, NULL, NULL, ImGuiInputTextFlags_EnterReturnsTrue))
						{
							PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						}
						align_text(nullptr, TextAlignment::EndChildren);
					}
					
					align_text("Numpad 1");
					if (ImGui::Checkbox("One Hit Kill", &ohk_Flag))
					{
						PlayToggleSound(ohk_Flag);
					}
										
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
							// Tree children use the shared 2.1-tab indentation.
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

						}
						ImGui::TreePop();
					}

					uintptr_t MP_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1A0 });
					if (MP_ptr) // check if null ptr
					{
						align_text("Numpad 2");
						if (ImGui::Checkbox("Infinite MP", &MP_Flag))
						{
							MP_value = *(DWORD*)MP_ptr;
							
							PlayToggleSound(MP_Flag);
						}

						//if (ImGui::InputScalar("MP", ImGuiDataType_U32, (DWORD*)((uintptr_t)MP_ptr)))
						//{
						//	MP_value = *(DWORD*)MP_ptr;
						
						// PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						//}
					}

					uintptr_t stamina_ptr = mem::FindAddress(moduleBase + 0x045DB128, { 0x88, 0x8, 0x2F8, 0x10, 0x130, 0x50, 0x1B0 });
					if (stamina_ptr) // check if null ptr
					{
						align_text("Numpad 3");
						if (ImGui::Checkbox("Infinite Stamina", &stamina_Flag))
						{
							stamina_value = *(float*)stamina_ptr;
							
							PlayToggleSound(stamina_Flag);
						}

						//if (ImGui::InputFloat("Stamina", (float*)stamina_ptr))
						//{
						//	stamina_value = *(float*)stamina_ptr;
						
						// PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						//}
					}

					align_text("Numpad 4");
					if (ImGui::Checkbox("Max Tech Bar", &tech_Flag))
					{
						PlayToggleSound(tech_Flag);
					}

					align_text("Numpad 5");
					if (ImGui::Checkbox("Infinite Armiger", &armiger_Flag))
					{
						PlayToggleSound(armiger_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then attack enemy for the Armiger value to update.");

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

					align_text("Numpad 6");
					if (ImGui::Checkbox("Money, AP, Elements", &money_Flag))
					{
						PlayToggleSound(money_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then open Menu (Press Tab) for values to show.");
					if (money_Flag)
					{
						if (money_base != NULL)
						{
							align_text(nullptr, TextAlignment::BeginChildren);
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
							align_text(nullptr, TextAlignment::EndChildren);
						}
					}

					align_text("Numpad 7");
					if (ImGui::Checkbox("Infinite Items", &items_Flag))
					{
						PlayToggleSound(items_Flag);
					}

					align_text("Numpad 8");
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
					
					align_text("Numpad 9");
					if (ImGui::Checkbox("Max EXP", &MaxExp_Flag))
					{
						PlayToggleSound(MaxExp_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then defeat a foe or win a battle. You can get to Max Level (Lvl. 120) very quick with this.");

					align_text("Alt+Numpad 0");
					if (ImGui::Checkbox("Stealth (Undetected)", &stealth_Flag))
					{
						PlayToggleSound(stealth_Flag);
					}
					ImGui::SameLine();
					HelpMarker("You will need to deactivate this if you're fighting a quest hunt boss or similar. I found that my attacks had no effect on certain quest bosses while this cheat was activated.");

					static const char* items[] = { "Ramuh", "Titan", "Shiva", "Leviathan" };
					static int curSumID_Index = 0;
					align_text("Alt+Numpad 1");
					if (ImGui::Checkbox("Instant Astral Summon Chance", &summons_Flag))
					{
						PlayToggleSound(summons_Flag);
					}
					ImGui::SameLine();
					ImGui::SetNextItemWidth(270.0f * scale);
					TrainerLayout::RememberedCombo("##SelectAnAstral", &curSumID_Index, items, IM_ARRAYSIZE(items));
					if (summons_Flag)
					{
						Infinite_Summons(curSumID_Index);
					}
					ImGui::SameLine();
					HelpMarker("If you have this activated and no summon is appearing, try a different Astral. Every Astral has its own summoning conditions. It can vary based on whether the surrounding area is large or small. For example, Leviathan shows near areas with water.");

					align_text("Alt+Numpad 2");
					if (ImGui::Checkbox("Infinite Elements", &elements_Flag))
					{
						PlayToggleSound(elements_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then craft or procure some magic for it to take effect.");

					align_text("Alt+Numpad 3");
					if (ImGui::Checkbox("Infinite Magic Use", &magic_Flag))
					{
						PlayToggleSound(magic_Flag);
					}

					align_text("Alt+Numpad 4");
					if (ImGui::Checkbox("No Magic Cooldown", &cooldown_Flag))
					{
						PlayToggleSound(cooldown_Flag);
					}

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
						align_text(nullptr, TextAlignment::BeginChildren);
						align_text("F2");
						if (ImGui::Button("+", ImVec2(70 * scale, 0)))
						{
							increase_Time_Of_Day();

							PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						}
						ImGui::SameLine();
						ImGui::TextUnformatted("Fast Forward Time");
						align_text("F3");
						if (ImGui::Button("-", ImVec2(70 * scale, 0)))
						{
							decrease_Time_Of_Day();

							PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
						}
						ImGui::SameLine();
						ImGui::TextUnformatted("Reverse Time");
						align_text(nullptr, TextAlignment::EndChildren);
					}
					
					ImGui::NewLine();

					ImGui::NewLine();

					align_text(nullptr, TextAlignment::EndTab);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Movement"))
				{
					align_text(nullptr, TextAlignment::BeginTab);
					align_text("Alt+Numpad 5");
					if (ImGui::Checkbox("Player Speed 1", &movement_Flag))
					{
						PlayToggleSound(movement_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Activate then move a little bit for Player Speed to show. Default Speed value is 1.0. If speed value is 0, you will not be able to move. This might cause you to go through walls, like after watching a cutscene. Just so you know, you can get stuck in walls :) ... lmao");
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
							align_text(nullptr, TextAlignment::BeginChildren);
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(physics_Base + 0x88));
							ImGui::SameLine();
							const float playerSpeedEditX = ImGui::GetCursorPosX();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Player Speed 1 value", (float*)((uintptr_t)physics_Base + 0x88), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)physics_Base + 0x88) != NULL)
								speed_Value = *(float*)((uintptr_t)physics_Base + 0x88);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							
							ImGui::SetCursorPosX(playerSpeedEditX);
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Edit Player Speed 1 value", &speed_Value, 0.0f, 0.0f, "%.3f");
							ImGui::SameLine();
							HelpMarker("Default value 1. Enable 'Freeze Player Speed' checkbox below to finalize edits.");

							if (ImGui::Checkbox("Freeze Player Speed", &speed1_Freeze))
							{
								PlayToggleSound(speed1_Freeze);
							}
							align_text(nullptr, TextAlignment::EndChildren);
						}
					}
					ImGui::NewLine();
					
					align_text("Alt+Numpad 6");
					if (ImGui::Checkbox("Player Speed 2", &speed2_Flag))
					{
						PlayToggleSound(speed2_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Fly controls: \nForwards - Caps Lock key\nSpace bar - Upwards or in whichever direction the camera is facing\nSpeed up - R key\nSlow down - Y key\n\nActivate this then move a little for it to fetch the addresses for coordinates. Use this in conjunction with 'Fly' to float in the air. The Caps Lock hotkey works best when you are standing still meaning while not pressing the WASD keys. However, the Space bar key should work even while you're moving. The Space bar key can be used to launch yourself in the air and fly. If you find that you stopped moving or are pausing a lot even though you are pressing the hotkey to move forward, try jumping or doing a roll and then continue pressing the hotkey. If you find that this cheat has completely stopped working, you probably need to free up the game's memory or finish the quest (hunt or similar) that you're on. To free up the game's memory, you can travel to another area such as by car, let Ignis drive and fast travel to any location (initiate a loading screen by doing so).");
                    if (speed2_Flag) {
                        align_text(nullptr, TextAlignment::BeginChildren);
                        ImGui::TextUnformatted("Player Speed 2 Modifier");
                        ImGui::SameLine();
                        ImGui::SetNextItemWidth(220.0f * scale);
                        ImGui::SliderFloat("##PlayerSpeed2Modifier", &flySpeed, 0.05f, 1.4f, "%.2f");
                        align_text(nullptr, TextAlignment::EndChildren);
                    }

					align_text(nullptr, TextAlignment::BeginChildren);
					if (ImGui::Checkbox("Fly", &jumps_Flag))
					{
						PlayToggleSound(jumps_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Use this in conjunction with 'Player Speed' to float in the air.");
					align_text(nullptr, TextAlignment::EndChildren);

					if (ImGui::TreeNode("Player Coordinates"))
					{
						if (pCoords)
						{
							float* posx_ptr = reinterpret_cast<float*>((uintptr_t)pCoords + 0x10);
							float* posy_ptr = reinterpret_cast<float*>((uintptr_t)pCoords + 0x18);
							float* posz_ptr = reinterpret_cast<float*>((uintptr_t)pCoords + 0x14);

							// Tree children use the shared 2.1-tab indentation.
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)posx_ptr);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							TrainerLayout::CoordinateOnEnter("Player X", posx_ptr);

							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)posy_ptr);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							TrainerLayout::CoordinateOnEnter("Player Y", posy_ptr);

							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)posz_ptr);
							ImGui::SameLine();
							ImGui::SetNextItemWidth(150.0f * scale);
							TrainerLayout::CoordinateOnEnter("Player Z", posz_ptr);

						}
						ImGui::TreePop();
					}
					ImGui::SameLine();
					HelpMarker("Addresses and values will show after activating 'Player Speed' and then moving a little.");

					ImGui::NewLine();
					
					align_text("Alt+Numpad 7");
					if (ImGui::Checkbox("Get Chocobo Stats", &choc_Flag))
					{
						PlayToggleSound(choc_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Mount a Chocobo first, then activate this for stats to show.");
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
							align_text(nullptr, TextAlignment::BeginChildren);
							ImGui::Text("0x%llX", (unsigned long long)(uintptr_t)(choc_Base + 0xCC));
							ImGui::SameLine();
							const float chocoboStaminaEditX = ImGui::GetCursorPosX();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Chocobo Stamina", (float*)(uintptr_t)(choc_Base + 0xCC), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)choc_Base + 0xCC) != NULL)
								choc_stamina_value = *(float*)((uintptr_t)choc_Base + 0xCC);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SetCursorPosX(chocoboStaminaEditX);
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
							const float chocoboTrotEditX = ImGui::GetCursorPosX();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Chocobo Trot Speed", (float*)((uintptr_t)choc_Base + 0x2C), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)choc_Base + 0x2C) != NULL)
								choc_trot_value = *(float*)((uintptr_t)choc_Base + 0x2C);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SetCursorPosX(chocoboTrotEditX);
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
							const float chocoboSprintEditX = ImGui::GetCursorPosX();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Chocobo Sprint Speed", (float*)((uintptr_t)choc_Base + 0x30), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)choc_Base + 0x30) != NULL)
									choc_sprint_value = *(float*)((uintptr_t)choc_Base + 0x30);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SetCursorPosX(chocoboSprintEditX);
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
							const float chocoboJumpEditX = ImGui::GetCursorPosX();
							ImGui::SetNextItemWidth(150.0f * scale);
							if (ImGui::InputFloat("Chocobo Jump Height", (float*)((uintptr_t)choc_Base + 0x40), 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly))
							{
								/*if (*(uintptr_t*)((uintptr_t)choc_Base + 0x40) != NULL)
								choc_jump_value = *(float*)((uintptr_t)choc_Base + 0x40);*/

								PlaySoundA(MAKEINTRESOURCEA(102), dll_handle, SND_RESOURCE | SND_ASYNC);
							}
							ImGui::SetCursorPosX(chocoboJumpEditX);
							ImGui::SetNextItemWidth(150.0f * scale);
							ImGui::InputFloat("Edit Chocobo Jump Height", &val_Jump, 0.0f, 0.0f, "%.3f");
							ImGui::SameLine();
							HelpMarker("Default Jump Height is 2.650. Enable 'Freeze Chocobo Stats' checkbox below to finalize edits.");
							
							if (ImGui::Checkbox("Freeze Chocobo Stats", &choc_Freeze))
							{
								PlayToggleSound(choc_Freeze);
							}
							align_text(nullptr, TextAlignment::EndChildren);
						}
					}
					ImGui::NewLine();

					align_text("Alt+Numpad 8");
					if (ImGui::Checkbox("Car Speed", &car_Flag))
					{
						PlayToggleSound(car_Flag);
					}
					ImGui::SameLine();
					HelpMarker("Car Speed controls:\nSuper Speed - R\nSuper Brakes - G\nYou need to pick up a bit of speed/momentum (while pressing the hotkey) for it to start working.");
					
					align_text("Alt+Numpad 9");
					if (ImGui::Checkbox("Infinite Gas", &fuel_Flag))
					{
						PlayToggleSound(fuel_Flag);
					}

					align_text(nullptr, TextAlignment::EndTab);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Actor"))
				{
					align_text(nullptr, TextAlignment::BeginTabNoHotkeys);
					RenderEntitySpawnerTab(scale, dll_handle);
					align_text(nullptr, TextAlignment::EndTab);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Misc"))
				{
					align_text(nullptr, TextAlignment::BeginTab);
					align_text("Alt+Home");
					if (ImGui::Button("Deactivate All Cheats"))
					{
						deactivate_All();  // Deactivate all cheats/checkboxes

						PlaySoundA(MAKEINTRESOURCEA(101), dll_handle, SND_RESOURCE | SND_ASYNC);
					}
					ImGui::SameLine();
					HelpMarker("If you experience crashes during loading screens, try deactivating all cheats before going through one.");

                    align_text("Ctrl+Alt+Home");
                    if (ImGui::Checkbox("Disable All Hotkeys", &disableAllHotkeys))
                        PlayToggleSound(disableAllHotkeys);
                    ImGui::NewLine();
					fontManager.FontCombo(dll_handle);
					fontManager.ColorControls(dll_handle);
					align_text(nullptr, TextAlignment::EndTab);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Notes"))
				{
					align_text(nullptr, TextAlignment::BeginTabNoHotkeys);
					ImGui::TextWrapped("If you experience crashes during loading screens, try deactivating all cheats before going through one.");
					align_text(nullptr, TextAlignment::EndTab);
					ImGui::EndTabItem();
				}

				ImGui::EndTabBar();
			}
			ImGui::PopStyleColor();
		}
        ImGui::PopStyleColor(appearanceStyleColorCount);
        ImGui::End();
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
    TrainerRenderGate::WaitForCalls();
    if (MH_Uninitialize() != MH_OK) return 0;
    FreeLibraryAndExitThread(dll_handle, 0);
	return 0;
}

void Shutdown()
{
    if (!PrepareEntitySpawnerShutdown())
        return; // Keep the update hook installed until native spawn cleanup completes.
    movementInputAllowed = 0;
    RestorePlayerSpeedOverride();
    StopTrainerInputCapture(); // Restore devices/cursor before removing input hooks.
    TrainerLog::Write("Shutdown requested; restoring trainer hooks and rendering state.");
    TrainerLog::Flush();
	fontManager.SaveConfiguration();
	// Cleanup
	if (TRAINER_LOG_STATUS("MH_DisableHook", MH_DisableHook(MH_ALL_HOOKS)) != MH_OK)
	{
		return;
	}
	TrainerRenderGate::RetireAll();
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
		// RestorePlayerSpeedOverride already restored the captured native value.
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

	TrainerMenuInput::SetReady(false);
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	if (mainRenderTargetView) { mainRenderTargetView->Release(); mainRenderTargetView = NULL; }
	if (p_context) { p_context->Release(); p_context = NULL; }
	if (p_device) { p_device->Release(); p_device = NULL; }
	RestoreTrainerInputWndProc(window);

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
	if (!CreateInputHooks(dll_handle))
	{
		TRAINER_LOG_STATUS("MH_Uninitialize", MH_Uninitialize());
		ReleaseTrainerXInputModule(); // Undo partial input setup.
		return 1;
	}

	if (TRAINER_LOG_STATUS("MH_CreateHook detour_present", MH_CreateHook(reinterpret_cast<void**>(p_present_target), TrainerRenderGate::Create(reinterpret_cast<void*>(p_present_target), reinterpret_cast<void*>(&detour_present), 3), reinterpret_cast<void**>(&p_present))) != MH_OK) {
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
		UpdateTrainerMovementGuard();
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
