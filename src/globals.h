#pragma once
#include <cstdint>
#include <Windows.h>

extern "C"
{
    extern uintptr_t moduleBase;

    // Godmode & One Hit Kill
    extern uintptr_t JumpBack0;
    extern uintptr_t JumpBackMaxHealth;
    extern uint32_t godmodeHealthHookHits;
    extern uint32_t godmodeMaxHealthHookHits;
    extern bool godmode_Flag;
    extern bool ohk_Flag;
    //extern uintptr_t player_base;
    //extern uintptr_t enemy_health;
    extern bool damage_Flag;
    extern bool damage2_Flag;
        
    // Max Tech Bar
    extern uintptr_t JumpBack7;
    extern bool tech_Flag;
    
    // Infinite Armiger
    extern uintptr_t JumpBack15;
    extern bool armiger_Flag;
    extern uintptr_t armiger_Base;
    extern uintptr_t conditionaljumpA;

    // Money
    extern uintptr_t JumpBack5;
    extern uintptr_t money_base;
    extern uintptr_t moduleAddressC;

    // Infinite Items
    extern uintptr_t JumpBack4;
    extern bool items_Flag;
    extern uintptr_t conditionaljumpF;

    // EXP Multiplier
    extern uintptr_t JumpBack6;
    extern bool exp_Flag;
    extern int exp_multiplier;
    // Max EXP
    extern bool MaxExp_Flag;

    // Stealth (Undetected)
    extern uintptr_t JumpBack16;
    extern bool stealth_Flag;
    extern uintptr_t moduleAddressD;
    
    // Infinite Summons
    extern uintptr_t JumpBack17_0;
    extern uintptr_t JumpBack17_1;
    extern uintptr_t JumpBack17_2;
    extern bool summons_Flag;
    extern uintptr_t conditionaljumpB;
    extern uintptr_t conditionaljumpC;
    extern uintptr_t moduleAddressE;
    extern uintptr_t summonID;

    // Infinite Elements
    extern uintptr_t JumpBack8;
    extern bool elements_Flag;
    extern float element;
    // Infinite Magic Use
    extern uintptr_t JumpBack9;
    extern bool magic_Flag;
    // No Magic Cooldown
    extern uintptr_t JumpBack10;
    extern bool cooldown_Flag;
    extern float cooldown;

    // Infinite Fishing Line Durability
    extern uintptr_t JumpBack18;
    extern bool fld_Flag;
    extern uintptr_t conditionaljumpD;

    // Easy Fishing
    extern uintptr_t JumpBack19;
    extern bool easyFish_Flag;
    extern uintptr_t conditionaljumpE;

    // Time of Day
    extern uintptr_t JumpBack21;
    extern bool time_Flag;
    extern uintptr_t conditionaljumpG;
    extern uintptr_t time_Base;

    // Player Physics
    extern uintptr_t JumpBack3;
    extern bool movement_Flag;
    extern uintptr_t physics_Base;
    extern bool speed1_Freeze;
    extern float speed_Value;

    // Get View Angles
    extern uintptr_t JumpBack12;
    extern uintptr_t viewAngles;
    // Get Player Coordinates
    extern uintptr_t JumpBack13;
    extern uintptr_t pCoords;
    extern bool speed2_Flag;
    // Infinite Jumps(float/fly)
    extern uintptr_t JumpBack20;
    extern bool jumps_Flag;

    // Chocobo Stats
    extern uintptr_t JumpBack1;
    extern bool choc_Flag;
    extern uintptr_t choc_Base;
    extern bool choc_Freeze;
    extern float val_Stamina;
    extern float val_Trot;
    extern float val_Sprint;
    extern float val_Jump;
    
    // Car Speed
    extern uintptr_t JumpBack14;
    extern uintptr_t superCar;
    extern bool car_Flag;

    // Vehicle Fuel
    extern uintptr_t JumpBack11;
    extern bool fuel_Flag;
    extern float fuel;

    // Anti-Debug patch
    //extern uintptr_t JumpBack2;
    //extern uintptr_t moduleAddressA;

    void Shutdown(); // declare function prototype here because Shutdown function is located under Endscene one

    // Entity spawner callback called by the TimeOfDay assembly hook.
    void ProcessMonsterSpawnOnGameThread();
    // Actor tab implemented in EntitySpawner.cpp.
    void RenderEntitySpawnerTab(float scale, HINSTANCE dll_handle);

    // Declare the ASM functions
    void Godmode_OHK();
    void Godmode_MaxHealth();
    void MaxTech();
    void InfArmiger();
    void Money();
    void Item_Usage();
    void EXP_Multi();
    void Stealth();
    void Summons1();
    void Summons2();
    void Summons3();
    void InfElements();
    void InfMagicUse();
    void No_MagicCooldown();
    void InfFishingLineDurability();
    void EasyFishing();
    void TimeOfDay();
    void playerPhysics();
    void getViewAngles();
    void getPlayerCoords();
    void InfiniteJumps();
    void Chocobo_Base();
    void CarSpeed();
    void InfFuel();
    //void AntiDebug_Patch();
}

    // Dear ImGui leaves this Win32 handler declaration to the application.
extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Trainer input capture implemented in InputCapture.cpp.
extern bool show;
bool CreateInputHooks(HINSTANCE instance);
void ReleaseTrainerXInputModule();
void InstallTrainerInputWndProc(HWND window);
void RestoreTrainerInputWndProc(HWND window);
void HandleTrainerMenuHotkey();
void ConfigureTrainerInputNavigation(HWND window);
void UpdateTrainerMouseCoordinates(unsigned int width, unsigned int height);
void FinishTrainerInputFrame(HWND window);