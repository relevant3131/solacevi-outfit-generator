// A stand-in SolaceVI.asi for tests/run.cpp: its add-ons side (solacevi_addon.h) keeps the pages it's given and hands out what the test says the
// player did. Built with -DOLD it is one from before there were add-ons.
#ifdef OLD
extern "C" __declspec(dllexport) int SVI_CopyRuns() { return 1; }
#else
#include "../src/solacevi_addon.h"

#include <map>
#include <set>
#define X extern "C" __declspec(dllexport)
struct Told { SolaceEvent e; std::string text; };
static std::vector<Told> g_queue; static std::string g_text, g_said, g_open; static std::map<std::string, std::string> g_pages;
static int g_joined, g_bad, g_asked; static SolaceState g_state = {sizeof(SolaceState), 1, 1, 1, 2, "en", "2.0.1"};
static int32_t __cdecl join(const SolaceAddon* a) { if (a->size != sizeof *a || std::string(a->id) != "outfit-generator") ++g_bad; return g_joined ? SOLACE_SAME_ID : (++g_joined, 7); }
static void __cdecl leave(int32_t) { --g_joined; }
static int32_t __cdecl page(int32_t me, const char* id, const char* title, const SolaceRow* r, int32_t n) {
    std::string& p = g_pages[id]; p = std::string(title) + "\n"; std::set<std::string> ids;
    for (int i = 0; i < n; ++i) {
        if (me != 7 || r[i].size != sizeof *r || !r[i].id || !*r[i].id || !r[i].label || !*r[i].label || strlen(r[i].label) > 80 || (r[i].group && strlen(r[i].group) > 40) || (r[i].help && strlen(r[i].help) > 300) || !ids.insert(r[i].id).second) ++g_bad;
        p += std::string(r[i].id) + "|" + r[i].label + "|" + (r[i].value ? r[i].value : "") + "|" + std::to_string(r[i].number) + (r[i].flags ? "|grey" : "") + "\n";
    }
    return 0;
}
static int32_t __cdecl event(int32_t, SolaceEvent* e) { ++g_asked; if (g_queue.empty()) return 0; *e = g_queue[0].e, g_text = g_queue[0].text, g_queue.erase(g_queue.begin()); return 1; }
static int32_t __cdecl text(int32_t, char* out, int32_t cap) { snprintf(out, size_t(cap), "%s", g_text.c_str()); return int32_t(g_text.size()); }
static int32_t __cdecl message(int32_t, const char* t) { return g_said += t, g_said += "\n", 0; }
static int32_t __cdecl open(int32_t, const char* p) { return g_open = p, 0; }
static int32_t __cdecl state(int32_t, SolaceState* s) { return *s = g_state, 0; }
static const SolaceApi kApi = {sizeof(SolaceApi), SOLACE_ADDON_VERSION, join, leave, page, event, text, message, open, state};
X int SVI_CopyRuns() { return 1; }
X void menuUp(int up) { solace_board()->api = up ? &kApi : nullptr; if (!up) g_joined = 0; }
X void menuWho(int who) { g_state.who = who; }
X void menuDid(const char* page_, const char* row, int what, int number, const char* t) { Told d{}; d.e.size = sizeof d.e, d.e.what = uint32_t(what), d.e.number = number, d.text = t, d.e.text_bytes = uint32_t(d.text.size()); snprintf(d.e.page, 64, "%s", page_), snprintf(d.e.row, 64, "%s", row); g_queue.push_back(d); }
X const char* menuPage(const char* id) { return g_pages[id].c_str(); }
X const char* menuSaid() { static std::string s; s.swap(g_said), g_said.clear(); return s.c_str(); }  // since the last time
X const char* menuOpen() { return g_open.c_str(); }
X int menuCount(int what) { return what == 0 ? g_joined : what == 1 ? g_bad : g_asked; }
#endif
