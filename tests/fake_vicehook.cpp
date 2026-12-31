// A stand-in ViceHook.dll and game for tests/run.cpp: runs the plugin's script in a fiber with a small stack and answers the few things it asks.
// Built with -DOLD it lacks what newer ViceHooks added, as some launchers' own copies do.
#include <windows.h>

#include <cstdint>
#include <cstring>
#include <string>

#define X extern "C" __declspec(dllexport)
struct Script { HMODULE of; void (*main)(); void* fiber; };
static Script g_scripts[4]; static int g_count;
static void* g_host;
static std::string g_said, g_log;
static uint64_t g_native, g_result[16];
static int g_bad, g_inGame = 1;
struct Thing { uint64_t a, b; };

X void scriptRegister(HMODULE of, void (*main)()) { g_scripts[g_count++] = {of, main, nullptr}; }
X void scriptUnregister(HMODULE of) { for (Script& s : g_scripts) if (s.of == of) s.main = nullptr; }
X void scriptWait(DWORD) { SwitchToFiber(g_host); }
X void nativeInit(uint64_t id) { g_native = id; }
X uint64_t* nativeCall() {
    memset(g_result, 0, sizeof g_result);
    if (g_native != 0x6471F11FF69D8A77) ++g_bad; else if (g_inGame) g_result[0] = 0x1234, g_result[1] = 7;
    return g_result;
}
X void showNotification(const char* s) { g_said += s, g_said += "\n"; }
X void logLine(const char* s) { g_log += s, g_log += "\n"; }
static uint32_t g_worn[16][2]; static int g_wornCount = 0;  // -1: it can't tell
#ifndef OLD
X int pedWorn(Thing ped, uint32_t (*out)[2], int cap) { if (ped.a != 0x1234 || ped.b != 7) ++g_bad; for (int i = 0; i < g_wornCount && i < cap; ++i) out[i][0] = g_worn[i][0], out[i][1] = g_worn[i][1]; return g_wornCount; }
#endif

// for the test
static void CALLBACK start(void* s) { static_cast<Script*>(s)->main(); for (;;) SwitchToFiber(g_host); }
X void fakeFrame() {  // one frame of the game
    if (!g_host) g_host = ConvertThreadToFiber(nullptr);
    for (Script& s : g_scripts) if (s.main) { if (!s.fiber) s.fiber = CreateFiber(96 * 1024, start, &s); SwitchToFiber(s.fiber); }
}
X void fakeInGame(int yes) { g_inGame = yes; }
X void fakeWorn(int n, uint32_t item, uint32_t place) { g_wornCount = n; if (n > 0) g_worn[n - 1][0] = item, g_worn[n - 1][1] = place; }  // the piece number n, the last of them
X const char* fakeSaid() { return g_said.c_str(); }
X const char* fakeLog() { return g_log.c_str(); }
X int fakeBad() { return g_bad; }
