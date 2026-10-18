#pragma once

#include <Windows.h>

// The game-thread callback is called by src/asm/timeOfDay.asm.
extern "C" void ProcessMonsterSpawnOnGameThread();
extern "C" void RenderEntitySpawnerTab(float scale, HINSTANCE dll_handle);

// Requests native cleanup on the update callback. Call again on a later frame
// until true before removing that hook; never block Present waiting for it.
bool PrepareEntitySpawnerShutdown();
