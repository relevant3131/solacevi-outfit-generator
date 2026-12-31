// The few functions of ViceHook (https://github.com/0x000NULL/vicehook, MIT, Copyright (c) 2026 Ethan Aldrich) this mod uses. SolaceVI, the
// menu it belongs to, uses every one of them too, so wherever that runs, these are there.
#pragma once
#include <windows.h>

#include <cstdint>

#define VH_API extern "C" __declspec(dllimport)
VH_API void scriptRegister(HMODULE module, void (*main)());
VH_API void scriptUnregister(HMODULE module);
VH_API void scriptWait(DWORD ms);
VH_API void nativeInit(uint64_t id);
VH_API uint64_t* nativeCall();
VH_API void showNotification(const char* utf8);
VH_API void logLine(const char* utf8);
