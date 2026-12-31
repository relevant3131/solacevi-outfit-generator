// The plugin in a stand-in game and menu: run.exe CASE, in a mods folder of its own (build_linux.sh makes them).
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#define I extern "C" __declspec(dllimport)
I void fakeFrame(); I void fakeInGame(int); I void fakeWorn(int, uint32_t, uint32_t); I const char* fakeSaid(); I const char* fakeLog(); I int fakeBad();
enum { PRESSED = 1, CHANGED, TYPED, PASTED, RIGHT, OPENED };  // solacevi_addon.h's
static int g_failed; static std::string g_case; static HMODULE g_menu;
constexpr DWORD NECK = 0x87C12591, STUD = 0x2B393269, SHIRT = 0xEE8FED89;  // of the game: a choker, earrings, a T-shirt
static void check(bool ok, const std::string& what) { printf("%s  %s: %s\n", ok ? "ok   " : "FAIL ", g_case.c_str(), what.c_str()); if (!ok) ++g_failed; }
static std::string file(const std::string& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
static void frames(int n = 2) { while (n--) fakeFrame(); }
template <class F> F of(const char* name) { return reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(g_menu, name))); }
static void did(const char* row, int what = PRESSED, int number = 0, const std::string& text = "", const char* page = "main") { of<void (*)(const char*, const char*, int, int, const char*)>("menuDid")(page, row, what, number, text.c_str()), frames(); }
static std::string page(const char* id = "main") { return of<const char* (*)(const char*)>("menuPage")(id); }
static std::string said() { return of<const char* (*)()>("menuSaid")(); }
static int count(int what) { return of<int (*)(int)>("menuCount")(what); }
static void up(int on) { of<void (*)(int)>("menuUp")(on), frames(3); }
static bool has(const std::string& t) { return page().find(t) != std::string::npos; }
static bool in(const std::string& s, const char* t) { return s.find(t) != std::string::npos; }
static std::vector<std::string> pieces() {  // of the fit on the page
    std::vector<std::string> v; const std::string p = "\n" + page();
    for (size_t a = 0; (a = p.find("\npiece-", a)) != std::string::npos; ++a) { const size_t b = p.find('|', a) + 1; v.push_back(p.substr(b, p.find('|', b) - b)); }
    return v;
}
static bool on(const std::string& piece) { const auto v = pieces(); return std::find(v.begin(), v.end(), piece) != v.end(); }
static int same(const std::vector<std::string>& a, const std::vector<std::string>& b) { int n = 0; for (const auto& x : a) n += std::find(b.begin(), b.end(), x) != b.end(); return n; }
static std::string g_at = "SolaceVI/library/outfits/";
static std::vector<std::string> saved() {  // the menu's outfits
    std::vector<std::string> v; WIN32_FIND_DATAA f; const HANDLE h = FindFirstFileA((g_at + "*").c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) { do if (f.cFileName[0] != '.') v.push_back(f.cFileName); while (FindNextFileA(h, &f)); FindClose(h); }
    return v;
}
static std::string clipboard() { std::string s; if (OpenClipboard(nullptr)) { if (const HANDLE h = GetClipboardData(CF_UNICODETEXT)) { const auto* w = static_cast<const wchar_t*>(GlobalLock(h)); while (*w) s += char(*w++); GlobalUnlock(h); } CloseClipboard(); } return s; }
static void wait(DWORD ms) { for (const DWORD t = GetTickCount(); GetTickCount() - t < ms;) frames(1), Sleep(5); }

int main(int, char** a) {
    g_case = a[1]; const std::string& c = g_case;
    if (c == "hold") { if (OpenClipboard(nullptr)) Sleep(300), CloseClipboard(); return 0; }
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (c == "folders") LoadLibraryA("SolaceVI.asi"), g_menu = LoadLibraryA("plugins\\SolaceVI.asi"), g_at = "plugins/" + g_at;  // two copies of the menu in the game: the second one runs
    else if (c != "nomenu") g_menu = LoadLibraryA("SolaceVI.asi");
    if (!LoadLibraryA("SolaceVI-OutfitGenerator.asi")) return printf("FAIL  %s: it didn't load (%lu)\n", c.c_str(), GetLastError()), 1;
    if (c == "nomenu" || c == "oldmenu") {
        fakeInGame(0), wait(21000), check(!*fakeSaid(), "nothing is said while the game loads");
        fakeInGame(1), wait(200), check(in(fakeSaid(), "needs SolaceVI 2.0.1 or newer"), c == "nomenu" ? "no menu: the player is told what it needs, in the game" : "a menu from before add-ons: told to update it");
        const std::string once = fakeSaid(); wait(1000), check(once == fakeSaid() && in(fakeLog(), "needs SolaceVI"), "once, and in ViceHook's log too");
    } else if (c == "page") {
        frames(5), check(!count(0) && !*fakeSaid(), "the menu isn't ready yet: it waits, and says nothing"), up(1);
        check(in(file("SolaceVI Outfit Generator/log.txt"), "in run.exe, ViceHook "), "the log names the launcher and the ViceHook"), check(count(0) == 1 && has("vibe|Type a Vibe") && has("match|Match||0") && !has("save|") && in(page("ready"), "ready-39|") && !has("who|"), "it joins and gives its pages");
        did("vibe", TYPED, 0, "beachy vibe"); const auto was = pieces();
        check(was.size() >= 3 && has("save|Save Outfit") && has("Read as a vibe: beach") && saved().empty(), "a vibe: a fit, and nothing saved");
        did("piece-0", RIGHT), check(has("|Locked|") && has("again|Redo the Rest"), "a piece locked"); int held = 0; for (int i = 0; i < 8; ++i) did("again"), held += on(was[0]); check(held == 8, "it stays eight times over");
        const auto now = pieces(); did("piece-1"), check(same(now, pieces()) == int(now.size()) - 1 && has("unswap|"), "one piece swapped"), did("unswap"), check(pieces() == now && !has("unswap|"), "and back");
        did("change", TYPED, 0, "all black"), check(has("Changed: all black") && on(was[0]), "a change in words, the locked piece stays"); const auto black = pieces(); said(), did("change", TYPED, 0, "zzzzxq blorp"), check(pieces() == black && in(said(), "I don't know"), "words it doesn't know: says so, and nothing changes");
        for (int i = 0; i < 40; ++i) did("before");
        check(pieces() == was && has("|1 of 10|"), "back to the first one");
        for (int i = 0; i < 40; ++i) did("after");
        check(pieces() == black, "and to the newest");
        said(), did("save"), check(saved().size() == 1 && has("Saved as Beachy vibe") && in(said(), "My Looks"), "saved, on a press"), did("save"), check(saved().size() == 1, "once"), did("again"), did("save"), check(saved().size() == 2 && has("Saved as Beachy vibe 2"), "another one: a file of its own");
        did("paste", PASTED, 0, file("shop.txt")), check(has("Found 6 pieces in the text") && has("Pleated Mini Skirt (Black)") && has("|grey"), "pasted clothes"), did("vibe", PASTED, 0, file("page.txt")), check(has("Found 7 pieces"), "a whole page, pasted into the text box");
        std::string much; while (much.size() < 50000) much += "Lorem ipsum dolor sit amet\n"; DWORD t = GetTickCount(); did("paste", PASTED, 0, much + file("shop.txt")); t = GetTickCount() - t; check(has("Pleated Mini Skirt (Black)"), "after 50,000 letters of something else, in " + std::to_string(t) + " ms");
        much.resize(250000, 'x'), did("paste", PASTED, 0, file("shop.txt") + much), check(has("Pleated Mini Skirt (Black)"), "250,000 letters: read as far as it goes"), t = GetTickCount(), did("paste", PASTED, 0, file("everything.txt")), check(has("in the text"), "a very long list, in " + std::to_string(GetTickCount() - t) + " ms");
        const auto fit = pieces(); did("paste", PASTED, 0, "https://example.com/fit/1"), check(pieces() == fit && in(said(), "I can't open links"), "a link: says what to do"), did("paste", PASTED), check(pieces() == fit && in(said(), "Nothing to paste"), "nothing copied");
        STARTUPINFOA si{}; si.cb = sizeof si; PROCESS_INFORMATION pi{}; char hold[] = "run.exe hold"; CreateProcessA(nullptr, hold, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi), Sleep(150);
        did("code"); std::string told; for (int i = 0; i < 59 && told.empty(); ++i) Sleep(16), frames(1), told = said(); check(in(told, "Code copied") && in(clipboard(), "OUTFIT1-"), "its code goes onto Windows' clipboard, also when another program has it open for a moment");
        did("paste", PASTED, 0, clipboard()), check(in(said(), "That's a SolaceVI code"), "a code pasted here: says where it goes");
        did("ready-5", PRESSED, 0, "", "ready"), check(has("Read as") && std::string(of<const char* (*)()>("menuOpen")()) == "main", "a ready one, and back to the first page");
        for (const char* odd : {"piece-99", "piece--1", "piece-x", "ready-99", "ready--1", "nonsense", ""}) did(odd), did(odd, RIGHT, 7, "", "ready"), did(odd, CHANGED, -3);
        did("vibe", TYPED), did("change", TYPED, 0, "  "), did("view", CHANGED, 9), did("unswap"), check(has("save|"), "rows it hasn't got: nothing happens");
        did("hair", CHANGED, 0), did("jewelry", CHANGED, 0), check(file("SolaceVI Outfit Generator/switches.ini") == "hair = 0\r\njewelry = 0\r\nmatch = 0\r\n", "the switches are kept"), did("hair", CHANGED, 1), did("jewelry", CHANGED, 1);
        did("vibe", TYPED, 0, "hip hop"); const auto hers = pieces(); did("match", CHANGED, 1), check(pieces() == hers && has("save|Save Both") && has("view|Show||0"), "Match: a second fit, and hers as it was"), did("view", CHANGED, 1), check(has("Goes with Lucia's"), "his"); const size_t had = saved().size(); did("save"), check(saved().size() == had + 2, "both saved"), did("match", CHANGED, 0), check(pieces() == hers && !has("view|"), "off: his is gone");
        of<void (*)(int)>("menuWho")(1), did("", OPENED), of<void (*)(int)>("menuWho")(0), did("", OPENED), check(has("who|Fits For||1"), "the menu no longer knows who is played: still him, and a row to say otherwise"), of<void (*)(int)>("menuWho")(2), did("", OPENED);
        const int asked = count(2); frames(50), check(count(2) - asked >= 50, "it asks every frame"), check(!count(1), "every row as the menu wants it");
        up(0), up(1), check(count(0) == 1 && pieces() == hers, "the menu went and came back: in again, with the fit still there");
        FreeLibrary(GetModuleHandleA("SolaceVI-OutfitGenerator.asi")), check(count(0) == 0, "taken out while the game runs: it says so to the menu"), check(!*fakeSaid(), "and nothing was put on the screen by itself");
    } else if (c == "folders") {
        up(1), did("vibe", TYPED, 0, "gym"), did("save"), check(saved().size() == 1, "saved beside the copy of the menu that runs"), g_at = "SolaceVI/library/outfits/", check(saved().empty(), "and not beside the other one");
    } else if (c == "twice") {  // the launcher and VISE each load a folder with it
        check(LoadLibraryA("plugins\\SolaceVI-OutfitGenerator.asi") != nullptr, "a second copy of it is loaded"), up(1), check(count(0) == 1 && has("vibe|"), "one of them is in the menu"), frames(300), check(count(0) == 1 && !*fakeSaid(), "the other one waits, and says nothing");
        FreeLibrary(GetModuleHandleA("SolaceVI-OutfitGenerator.asi")), frames(130), check(count(0) == 1, "the first one goes: the second takes its place"), did("vibe", TYPED, 0, "gym"), check(has("save|"), "and works");
    } else if (c == "jewelry" || c == "vise") {  // Jewelry off, with something on; vise: a ViceHook that can't tell
        fakeWorn(1, NECK, 0x284F1925), fakeWorn(2, STUD, 0x1B2AE76C), fakeWorn(3, SHIRT, 0xB7174333), up(1), check(has("jewelry|Jewelry||0") && has("hair|Hair||0"), "the switches are as they were left");
        did("vibe", TYPED, 0, "club vibe"), did("save"); const std::string j = file(g_at + (saved().empty() ? "" : saved()[0]));
        if (c == "vise") check(in(j, "\"outfit\"") && has("can't tell what jewelry"), "it can't tell what's worn: works, and says so");
        else check(in(j, "87C12591") && in(j, "2B393269") && !in(j, "EE8FED89"), "their own jewelry is in the outfit, and nothing else of theirs");
    } else if (c == "nobody") {
        of<void (*)(int)>("menuWho")(0), up(1), check(has("who|Fits For||0"), "nobody says who is played: a row to pick it, on Lucia"), did("who", CHANGED, 1), did("vibe", TYPED, 0, "gym"), check(has("|Gym") || has("save|"), "a fit"), did("save"), check(in(file(g_at + "generated-gym.json"), "jason"), "for Jason"), of<void (*)(int)>("menuWho")(2), did("", OPENED), check(!has("who|"), "once it's known the row goes");
    } else if (c == "nowrite") {
        up(1), did("vibe", TYPED, 0, "gym"), did("save"), check(in(said(), "Couldn't save the outfit") && !has("Saved as"), "a folder that can't be written: says so"), did("again"), check(has("save|"), "and goes on");
    }
    check(!fakeBad(), "asked the game for nothing it shouldn't");
    printf("%s\n", g_failed ? "FAILED" : "all passed");
    return g_failed != 0;
}
