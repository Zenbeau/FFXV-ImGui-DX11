#pragma once

#include <Windows.h>

// The game-thread callback is called by src/asm/timeOfDay.asm.
extern "C" void ProcessMonsterSpawnOnGameThread();
extern "C" void RenderEntitySpawnerTab(float scale, HINSTANCE dll_handle);
