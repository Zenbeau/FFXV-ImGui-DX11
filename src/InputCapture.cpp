#include "TrainerMenuInput.h"
#include "globals.h"
#include "TrainerLog.h"
#include "../ext/MinHook/MinHook.h"
#include "../ext/ImGui/imgui.h"
#include "../ext/ImGui/imgui_internal.h"
#include "../ext/ImGui/imgui_impl_win32.h"

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <Xinput.h>
#include <intrin.h>
#include <cfloat>
#include <atomic>
#include <vector>

#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

bool show = false;
static bool insertLast = false;

static std::atomic<bool> inputCaptureStopping{ false };
static SRWLOCK suspendedDevicesLock = SRWLOCK_INIT;
static std::vector<IDirectInputDevice8W*> suspendedDevices;

static bool CapturingTrainerInput()
{
    return !inputCaptureStopping.load(std::memory_order_acquire) && show;
}

static void SuspendTrainerInputDevice(IDirectInputDevice8W* device)
{
    AcquireSRWLockExclusive(&suspendedDevicesLock);
    // A close/unload can race a poll that already decided to block input.
    if (CapturingTrainerInput())
    {
        bool known = false;
        for (auto* saved : suspendedDevices) known |= saved == device;
        if (!known)
        {
            device->AddRef();
            suspendedDevices.push_back(device);
        }
        device->Unacquire();
    }
    ReleaseSRWLockExclusive(&suspendedDevicesLock);
}

static void ResumeTrainerInputDevices()
{
    AcquireSRWLockExclusive(&suspendedDevicesLock);
    for (auto* device : suspendedDevices)
    {
        device->Acquire();
        device->Release();
    }
    suspendedDevices.clear();
    ReleaseSRWLockExclusive(&suspendedDevicesLock);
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
	if (CapturingTrainerInput() && result == ERROR_SUCCESS && state && IsMainExecutableCaller(_ReturnAddress()))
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

void ReleaseTrainerXInputModule()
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
	return CapturingTrainerInput() ? TRUE : originalSetCursorPos(x, y);
}

BOOL WINAPI detourClipCursor(const RECT* clipRect)
{
	return CapturingTrainerInput() ? TRUE : originalClipCursor(clipRect);
}

// KEYBOARD INPUT CAPTURE (DirectInput): while the ImGui menu is open, stop
// the game from reacquiring the keyboard and return empty key state/data.
// ImGui still receives keyboard messages through WndProc below.
HRESULT STDMETHODCALLTYPE detourDirectInputAcquire(IDirectInputDevice8W* device)
{
	return CapturingTrainerInput() ? DI_OK : originalDirectInputAcquire(device);
}

HRESULT STDMETHODCALLTYPE detourDirectInputGetDeviceState(IDirectInputDevice8W* device, DWORD dataSize, LPVOID data)
{
	if (!CapturingTrainerInput())
		return originalDirectInputGetDeviceState(device, dataSize, data);

	SuspendTrainerInputDevice(device);
	if (data && dataSize)
		ZeroMemory(data, dataSize);
	return DI_OK;
}

HRESULT STDMETHODCALLTYPE detourDirectInputGetDeviceData(IDirectInputDevice8W* device, DWORD objectDataSize, LPDIDEVICEOBJECTDATA objectData, LPDWORD objectCount, DWORD flags)
{
	if (!CapturingTrainerInput())
		return originalDirectInputGetDeviceData(device, objectDataSize, objectData, objectCount, flags);

	SuspendTrainerInputDevice(device);
	if (objectCount)
		*objectCount = 0;
	return DI_OK;
}

// MOUSE INPUT CAPTURE (DirectInput): while the ImGui menu is open, stop the
// game from reacquiring the mouse and return empty mouse state/data.
// ImGui still receives mouse messages through WndProc below.
HRESULT STDMETHODCALLTYPE detourMouseAcquire(IDirectInputDevice8W* device)
{
	return CapturingTrainerInput() ? DI_OK : originalMouseAcquire(device);
}

HRESULT STDMETHODCALLTYPE detourMouseGetDeviceState(IDirectInputDevice8W* device, DWORD dataSize, LPVOID data)
{
	if (!CapturingTrainerInput())
		return originalMouseGetDeviceState(device, dataSize, data);

	SuspendTrainerInputDevice(device);
	if (data && dataSize)
		ZeroMemory(data, dataSize);
	return DI_OK;
}

HRESULT STDMETHODCALLTYPE detourMouseGetDeviceData(IDirectInputDevice8W* device, DWORD objectDataSize, LPDIDEVICEOBJECTDATA objectData, LPDWORD objectCount, DWORD flags)
{
	if (!CapturingTrainerInput())
		return originalMouseGetDeviceData(device, objectDataSize, objectData, objectCount, flags);

	SuspendTrainerInputDevice(device);
	if (objectCount)
		*objectCount = 0;
	return DI_OK;
}

bool CreateInputHooks(HINSTANCE instance)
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
	if (FAILED(DirectInput8Create(instance, DIRECTINPUT_VERSION, IID_IDirectInput8W, reinterpret_cast<void**>(&directInput), nullptr)))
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

static void ToggleTrainerMenu()
{
    if (inputCaptureStopping.load(std::memory_order_acquire) || !TrainerMenuInput::Ready()) return;
    show = !show;
    TrainerLog::Menu(show);
    if (!show) ResumeTrainerInputDevices();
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
}

void StopTrainerInputCapture()
{
    inputCaptureStopping.store(true, std::memory_order_release);
    show = false;
    if (previousCursorClipValid && originalClipCursor)
        originalClipCursor(&previousCursorClip);
    previousCursorClipValid = false;
    ResumeTrainerInputDevices();
}

void HandleTrainerMenuHotkey()
{
    if (TrainerMenuInput::Pressed()) ToggleTrainerMenu();
}

// ImGui event handling | message handling | allows interaction with the window's message loop
static WNDPROC oWndProc = nullptr;
LRESULT __stdcall WndProc(const HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{

	/*if (uMsg == WM_KEYDOWN)
	{
		if (wParam == VK_INSERT)
		{
			show = !show;
		}
	}*/

    if (inputCaptureStopping.load(std::memory_order_acquire) || !TrainerMenuInput::Ready())
        return oWndProc ? CallWindowProc(oWndProc, hWnd, uMsg, wParam, lParam) : DefWindowProc(hWnd, uMsg, wParam, lParam);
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


void InstallTrainerInputWndProc(HWND window)
{
    oWndProc = reinterpret_cast<WNDPROC>(GetWindowLongPtr(window, GWLP_WNDPROC));
    oWndProc = reinterpret_cast<WNDPROC>(TRAINER_LOG_WIN32("SetWindowLongPtr", SetWindowLongPtr(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProc))));
}

void RestoreTrainerInputWndProc(HWND window)
{
    TRAINER_LOG_WIN32("SetWindowLongPtr", SetWindowLongPtr(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(oWndProc)));
}

void ConfigureTrainerInputNavigation(HWND window)
{
    ImGuiIO& io = ImGui::GetIO();
    const ImGuiConfigFlags flags = ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    if (show && GetForegroundWindow() == window)
        io.ConfigFlags |= flags;
    else
        io.ConfigFlags &= ~flags;
}

static bool ShouldToggleTrainerMenu(HWND window)
{
    static bool chordLatched = false;
    const bool connected = (ImGui::GetIO().BackendFlags & ImGuiBackendFlags_HasGamepad) != 0;
#if IMGUI_VERSION_NUM >= 18700
    const bool left = connected && ImGui::IsKeyDown(ImGuiKey_GamepadL3);
    const bool right = connected && ImGui::IsKeyDown(ImGuiKey_GamepadR1);
#else
    const unsigned int buttons = ImGui_ImplWin32_GetGamepadButtons();
    const bool left = connected && (buttons & 0x0040) != 0;
    const bool right = connected && (buttons & 0x0200) != 0;
#endif
    if (!left && !right)
        chordLatched = false;
    else if (left && right && !chordLatched)
    {
        chordLatched = true;
        return GetForegroundWindow() == window;
    }
    return false;
}

// Button/key/text transitions retain ordering; pure motion and held-stick
// analog updates can be consumed together instead of delaying the cursor.
static bool NeedsOrderedInputEvents(const ImVector<ImGuiInputEvent>& events)
{
    for (const ImGuiInputEvent& event : events)
    {
        if (event.Type == ImGuiInputEventType_MousePos) continue;
        if (event.Type == ImGuiInputEventType_Key &&
            event.Key.Key >= ImGuiKey_GamepadLStickLeft &&
            event.Key.Key <= ImGuiKey_GamepadRStickDown &&
            event.Key.Down == ImGui::GetKeyData(event.Key.Key)->Down) continue;
        return true;
    }
    return false;
}

void UpdateTrainerMouseCoordinates(unsigned int width, unsigned int height)
{
    ImGuiIO& renderIO = ImGui::GetIO();
    const ImVec2 windowDisplaySize = renderIO.DisplaySize;
    static unsigned int lastScaledMouseEvent = 0;
    renderIO.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
    renderIO.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
    if (windowDisplaySize.x > 0.0f && windowDisplaySize.y > 0.0f)
    {
        const float scaleX = renderIO.DisplaySize.x / windowDisplaySize.x;
        const float scaleY = renderIO.DisplaySize.y / windowDisplaySize.y;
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
    renderIO.ConfigInputTrickleEventQueue = true;
    if (show && GetForegroundWindow() == window && !renderIO.WantSetMousePos)
    {
        POINT cursor{};
        RECT client{};
        if (GetCursorPos(&cursor) && ScreenToClient(window, &cursor) &&
            GetClientRect(window, &client) && client.right > 0 && client.bottom > 0)
        {
            // Sample physical motion every Present, even if the game's message
            // pump has not delivered the newest WM_MOUSEMOVE yet.
            ImGuiContext& context = *ImGui::GetCurrentContext();
            const unsigned int sampleEventId = context.InputEventsNextEventId;
            renderIO.AddMousePosEvent(cursor.x * (static_cast<float>(width) / client.right),
                cursor.y * (static_cast<float>(height) / client.bottom));
            if (context.InputEventsNextEventId != sampleEventId)
                lastScaledMouseEvent = sampleEventId; // Already in backbuffer coordinates.
        }
        renderIO.ConfigInputTrickleEventQueue =
            NeedsOrderedInputEvents(ImGui::GetCurrentContext()->InputEventsQueue);
    }

}

void FinishTrainerInputFrame(HWND window)
{
    if (ShouldToggleTrainerMenu(window))
        ToggleTrainerMenu();
    ImGui::GetIO().MouseDrawCursor = show;
}
