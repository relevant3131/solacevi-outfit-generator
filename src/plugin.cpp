// SolaceVI : Outfit Generator: an add-on of the SolaceVI menu (Add-ons > Outfit Generator) that makes an outfit out of typed words ("beachy
// vibe") or pasted text (every piece of clothing named in it). It has no window, no key and no controller button of its own: the menu draws its
// page and hands over what the player does there (solacevi_addon.h). Save Outfit writes the fit as one more file of the menu's My Looks, and
// picking it there wears it as any saved outfit. Nothing is written there before that.
//
// Nothing is asked of the internet, and no file of the game is read: the clothing list is in here (items.inc), and so is what the words mean
// (vibes.inc). fit.h does the thinking, this file the page, the files and what's asked of the game.
//
//   SolaceVI Outfit Generator\switches.ini   whether fits come with hair, jewelry and a second one that matches: written by the page's switches
//   SolaceVI Outfit Generator\log.txt        written anew at every start: what a player sends when something's wrong. It has the ideas typed and the pieces
//                                            picked; of pasted text only its length.
#include "vicehook.h"

#include <ctime>
#include <deque>
#include <random>

#include "fit.h"
#include "solacevi_addon.h"
#include "version.h"

#define NAME "SolaceVI : Outfit Generator"

namespace {
const SolaceAddon kMe = {0, "outfit-generator", "Outfit Generator", MOD_VERSION, "SolaceVI", "Type a vibe or paste clothes, and get a full fit.", "dice"};
solace::Link g_link(kMe);
HMODULE g_module;
std::wstring g_menu;                // SolaceVI's folder, beside the copy of the menu that runs
int g_who = 0; bool g_asked = false;  // who is played: fit::MEN or fit::WOMEN; ...picked on the page, since the game didn't say
fit::Keep g_keep;                   // the switches
std::vector<std::pair<uint32_t, uint32_t>> g_own;  // the jewelry on whoever is played...
bool g_ownKnown = true;             // ...if this ViceHook can say
bool g_match = false;               // a fit for the other one too
struct Side {                       // one of the two, in their fit
    int who = 0; fit::Fit fit;
    std::set<uint32_t> locked;      // pieces that stay
    std::map<int, std::pair<std::vector<const fit::Item*>, size_t>> tried;  // for a place: what it had since the fit was made, and which one is on
};
struct Look { fit::Idea idea; bool pasted = false; Side side[2]; std::string saved, savedAs; bool pair() const { return side[1].who != 0; } };  // saved: its name in the menu, savedAs: how it was then
std::vector<Look> g_looks; size_t g_at = 0;  // the last fits, and the one on show
int g_view = 0;                     // which of its two
std::vector<std::pair<size_t, int>> g_swaps;  // the last swaps of single pieces in it: which piece, whose
const ULONGLONG g_clock = GetTickCount64();
std::mt19937_64 g_random{uint64_t(g_clock) * 2654435761u ^ uint64_t(time(nullptr))};

const char* const kReady[] = {"Surprise me", "Beachy vibe", "Club vibe", "Date night", "Rich and polished", "Old money", "Streetwear", "Hip hop", "Everyday", "Clean and simple", "All black", "Y2K", "90s", "80s neon",
    "Vintage", "Goth", "Punk rock", "Grunge", "Biker", "Skater", "Cowboy", "Boho", "Cute", "Gym", "Golf", "Game day", "Black tie", "Work meeting", "Tourist", "Fishing trip", "Outdoors", "Cold weather", "Cozy", "Pajamas",
    "Racing", "Military", "On the job", "Bank robbery", "Rough week", "Loud"};
constexpr size_t READY = sizeof kReady / sizeof *kReady;

// ---- Files -------------------------------------------------------------------------------------------------------------------------
std::wstring folderOf(HMODULE m) {
    wchar_t path[1024];
    const DWORD n = GetModuleFileNameW(m, path, 1024);
    const std::wstring p(path, n < 1024 ? n : 0);
    return p.substr(0, p.find_last_of(L"\\/") + 1);
}
std::wstring ours() { return folderOf(g_module) + L"SolaceVI Outfit Generator\\"; }
bool there(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
std::string load(const std::wstring& path) {
    std::string s;
    const HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return s;
    char b[4096]; DWORD got = 0;
    while (s.size() < (1 << 20) && ReadFile(h, b, sizeof b, &got, nullptr) && got) s.append(b, got);
    CloseHandle(h);
    return s;
}
// Written beside itself first and then put in its place, so the menu never reads half a file.
bool save(const std::wstring& path, const std::string& s) {
    const std::wstring part = path + L".part";
    const HANDLE h = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD put = 0;
    const bool ok = WriteFile(h, s.data(), DWORD(s.size()), &put, nullptr) && put == s.size();
    CloseHandle(h);
    if (ok && MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    const DWORD why = GetLastError();
    DeleteFileW(part.c_str());
    return SetLastError(why), false;
}
HANDLE g_log = INVALID_HANDLE_VALUE;
void say(const std::string& s) {  // to log.txt, a line at a time, so a crash keeps what was before it
    char t[32]; snprintf(t, sizeof t, "%7.1f  ", double(GetTickCount64() - g_clock) / 1000);
    const std::string l = t + s + "\r\n"; DWORD put;
    if (g_log != INVALID_HANDLE_VALUE) WriteFile(g_log, l.data(), DWORD(l.size()), &put, nullptr);
}
void tell(const std::string& s) { g_link.message(s.c_str()); }  // to the player, in the menu's look

// ---- The game ------------------------------------------------------------------------------------------------------------------------
template <class F> F hook(const char* name) { return reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), name))); }  // newer than some ViceHooks: looked up
struct Thing { uint64_t a, b; };
Thing me() { nativeInit(0x6471F11FF69D8A77); Thing t; memcpy(&t, nativeCall(), sizeof t); return t; }  // PLAYER_PED_ID
void readJewelry() {  // what's on the player now, piece and place (pedWorn: ViceHook 0.28.1 and newer)
    struct Piece { uint32_t item, place; };
    static const auto worn = hook<int (*)(Thing, Piece*, int)>("pedWorn");
    static Piece on[512];
    g_own.clear();
    const Thing who = me();
    const int n = worn && (who.a || who.b) ? worn(who, on, 512) : -1;
    g_ownKnown = n >= 0;
    for (int i = 0; i < n && i < 512; ++i) if (const fit::Item* it = fit::itemOf(on[i].item); it && fit::isJewelry(it->slot)) g_own.push_back({on[i].item, on[i].place});
}
void whoNow() {  // the menu knows who is played; when it doesn't, it's whoever it was before, or what's picked on the page
    if (const int now = g_link.state().who) g_who = now, g_asked = false; else if (g_asked = true; !g_who) g_who = fit::WOMEN;
}

// ---- Making a fit ----------------------------------------------------------------------------------------------------------------------
Look& look() { return g_looks[g_at]; }
Side& side() { return look().side[g_view]; }
std::vector<size_t> rows() { std::vector<size_t> v; for (size_t i = 0; i < side().fit.on.size(); ++i) if (fit::shown(side().fit.on[i].item->slot, g_keep)) v.push_back(i); return v; }
const char* nameOf(int who) { return who == fit::MEN ? "Jason" : "Lucia"; }
std::string shownName(const Look& l) { return fit::title(l.pasted || l.side[0].fit.pieces ? "Pasted fit" : l.idea.text); }
bool matching() { return g_looks.empty() ? g_match : look().pair(); }
fit::Keep keepFor(const Side& s) {  // the switches, with the jewelry that stays: only that of who's played can be known
    fit::Keep k = g_keep; if (!k.jewelry && s.who == g_who) k.own = g_own;
    return k;
}
std::string asIs(const Look& l) { std::string o; for (const Side& s : l.side) if (s.who) o += fit::outfit(s.fit, g_keep) + ";"; return o; }
bool isSaved(const Look& l) { return !l.saved.empty() && l.savedAs == asIs(l); }
void saveIt() {  // the fit on show, both of a matching one: from here on they're outfits of the menu's like any other
    Look& l = look();
    if (isSaved(l)) return;
    if (!g_keep.jewelry) readJewelry();
    const std::wstring at = g_menu + L"library\\outfits\\";
    if (!there(at)) CreateDirectoryW((g_menu + L"library").c_str(), nullptr), CreateDirectoryW(at.c_str(), nullptr);
    std::wstring slug; for (char c : shownName(l)) if (isalnum((unsigned char)c)) slug += wchar_t(tolower((unsigned char)c)); else if (!slug.empty() && slug.back() != L'-') slug += L'-';
    while (!slug.empty() && slug.back() == L'-') slug.pop_back();
    if (slug.empty()) slug = L"fit";
    auto path = [&](const wchar_t* whose, int n) { return at + L"generated-" + slug + whose + (n > 1 ? L"-" + std::to_wstring(n) : L"") + L".json"; };
    int n = 1; while (n < 1000 && (there(path(L"", n)) || there(path(L"-jason", n)) || there(path(L"-lucia", n)))) ++n;
    const std::string name = shownName(l) + (n > 1 ? " " + std::to_string(n) : "");
    for (const Side& s : l.side) if (s.who && !save(path(!l.pair() ? L"" : s.who == fit::MEN ? L"-jason" : L"-lucia", n), fit::json(s.fit, s.who, name, (long long)time(nullptr), keepFor(s)))) {
        say("couldn't write into the menu's outfits: Windows says " + std::to_string(GetLastError()));
        return tell("Couldn't save the outfit into SolaceVI's folder.");
    }
    l.saved = name, l.savedAs = asIs(l);
    say("saved as \"" + name + "\"" + (l.pair() ? ", for both" : "") + (g_keep.jewelry ? "" : ", jewelry off, " + (g_ownKnown ? std::to_string(g_own.size()) + " of their own kept" : std::string("theirs not readable"))));
    tell("Saved as " + name + ". Pick it in My Looks to wear it.");
}
void show(Look l, const std::string& what) {  // a new one: the last of them
    if (g_looks.size() >= 30) g_looks.erase(g_looks.begin());
    g_looks.push_back(std::move(l)), g_at = g_looks.size() - 1, g_swaps.clear();
    if (!look().pair()) g_view = 0;
    for (const Side& s : look().side) if (s.who) {
        std::string pieces; for (const fit::Worn& w : s.fit.on) pieces += (pieces.empty() ? "" : ", ") + fit::full(*w.item);
        say(std::string(nameOf(s.who)) + (g_asked ? " (the game didn't say who)" : "") + ", " + what + ": " + s.fit.about + ": " + pieces + (g_keep.hair ? "" : ", hair off") + (g_keep.jewelry ? "" : ", jewelry off"));
        for (const std::string& n : s.fit.notes) say("  " + n);
    }
}
std::set<uint32_t> tired() {  // the pieces of the last three, so the next one is another
    std::set<uint32_t> t;
    for (size_t i = g_looks.size() > 3 ? g_looks.size() - 3 : 0; i < g_looks.size(); ++i) for (const Side& s : g_looks[i].side) for (const fit::Worn& w : s.fit.on) t.insert(w.item->id);
    return t;
}
void pairUp(Look& l, const std::set<uint32_t>* t) {  // the other one's fit, to go with this one; its locked pieces stay
    Side& m = l.side[1]; const fit::Fit was = m.fit;
    m.who = 3 - l.side[0].who, m.tried.clear();
    m.fit = fit::mate(l.side[0].fit, l.idea, m.who, g_random(), m.locked, t, &was);
}
void makeFit(std::string text) {  // out of an idea, or anything that names clothes
    const size_t a = text.find_first_not_of(" \t\r\n"), e = text.find_last_not_of(" \t\r\n");
    if (a == std::string::npos) return tell("Nothing to paste. Copy some text first.");
    text = text.substr(a, std::min<size_t>(e - a + 1, 60000));  // a very long page is read as far as this, or the game would stand still for it
    if (fit::isLink(text)) return say("a link: not opened"), tell("I can't open links. On that page press Ctrl+A, then Ctrl+C, and paste it here.");
    if (text.compare(0, 6, "OUTFIT") == 0 && text.size() > 60 && text.find(' ') == std::string::npos) return tell("That's a SolaceVI code. Add it in the SolaceVI app with Add a Code.");
    const std::set<uint32_t> t = tired();
    Look l; l.idea.text = text, l.pasted = text.size() > 200 || text.find('\n') != std::string::npos, l.side[0].who = g_who;
    l.side[0].fit = fit::make(text, g_who, g_random(), &t);
    const fit::Fit& f = l.side[0].fit;
    const std::string what = l.pasted || f.pieces ? "text of " + std::to_string(text.size()) + " letters" : "\"" + fit::title(text, 80) + "\"";
    if (!f.ok()) {
        std::string why = f.about + "."; for (const std::string& n : f.notes) why += " " + n + ".";
        return say(what + ": " + why), tell(why);
    }
    if (g_match || (!f.pieces && fit::forTwo(text))) pairUp(l, &t);
    g_view = 0, show(std::move(l), what);
}
bool canAgain() { return !look().side[0].fit.pieces || !look().side[0].locked.empty() || !look().idea.changes.empty(); }  // a pasted list is what it is, until some of it is locked
void again() {  // everything that isn't locked, anew
    if (!canAgain()) return;
    Look l = look(); const std::set<uint32_t> t = tired(); Side& a = l.side[0];
    auto all = [](const Side& s) { return std::all_of(s.fit.on.begin(), s.fit.on.end(), [&](const fit::Worn& w) { return !fit::shown(w.item->slot, g_keep) || s.locked.count(w.item->id); }); };
    if (all(a) && (!l.pair() || all(l.side[1]))) return tell("Everything is locked. Unlock a piece first.");
    if (a.locked.empty() && l.idea.changes.empty()) a.fit = fit::make(l.idea.text, a.who, g_random(), &t);
    else fit::again(a.fit, l.idea, a.who, g_random(), a.locked, &t);
    a.tried.clear();
    if (l.pair()) pairUp(l, &t);
    show(std::move(l), a.locked.empty() ? "another" : "another, " + std::to_string(a.locked.size()) + " locked");
}
void changeIt(const std::string& said) {  // in words
    Look l = look(); const std::set<uint32_t> t = tired(); const fit::Idea was = l.idea;
    const bool done = fit::change(l.side[0].fit, l.idea, said, l.side[0].who, g_random(), l.side[0].locked, &t);
    bool other = false;
    if (l.pair()) {
        if (fit::general(fit::order(said).w)) pairUp(l, &t), other = true;
        else { fit::Idea i = was; const std::string about = l.side[1].fit.about; other = fit::change(l.side[1].fit, i, said, l.side[1].who, g_random(), l.side[1].locked, &t), l.side[1].fit.about = about; }
    }
    for (Side& s : l.side) { s.tried.clear(); for (auto k = s.locked.begin(); k != s.locked.end();) if (std::none_of(s.fit.on.begin(), s.fit.on.end(), [&](const fit::Worn& w) { return w.item->id == *k; })) k = s.locked.erase(k); else ++k; }
    if (done || other) return show(std::move(l), "change \"" + fit::title(said, 80) + "\"");
    look().idea = l.idea;
    const auto& n = l.side[0].fit.notes; const std::string why = n.empty() ? "Nothing changed." : n[0];
    say("change \"" + fit::title(said, 80) + "\": " + why), tell(why);
}
bool swapPiece(size_t at, int way) {  // one piece of the fit: 1 another one, -1 the one before. false: there's none
    Side& s = side(); const fit::Item* const was = s.fit.on[at].item;
    auto& t = s.tried[was->slot]; if (t.first.empty()) t.first.push_back(was), t.second = 0;
    if (way < 0 && t.second == 0) return false;
    if (way > 0 && t.second + 1 == t.first.size()) {
        std::set<uint32_t> seen; for (const fit::Item* i : t.first) seen.insert(i->id);
        const fit::Item* const n = fit::another(s.fit, at, look().idea, s.who, g_random(), seen);
        if (!n) return tell("That's all there is for this one."), false;
        t.first.push_back(n);
    }
    t.second += size_t(way);
    s.fit.on[at] = {t.first[t.second], ""};
    if (s.locked.erase(was->id)) s.locked.insert(s.fit.on[at].item->id);
    say(std::string(nameOf(s.who)) + ", one piece: " + fit::full(*was) + " > " + fit::full(*s.fit.on[at].item));
    return true;
}
void readSwitches() {
    const std::string s = load(ours() + L"switches.ini");
    auto is = [&s](const char* what) { return s.find(what) != std::string::npos; };
    g_keep.hair = !is("hair = 0"), g_keep.jewelry = !is("jewelry = 0"), g_match = is("match = 1");
}
void keepSwitches() {
    if (!save(ours() + L"switches.ini", std::string("hair = ") + (g_keep.hair ? "1" : "0") + "\r\njewelry = " + (g_keep.jewelry ? "1" : "0") + "\r\nmatch = " + (g_match ? "1" : "0") + "\r\n")) say("couldn't write switches.ini: Windows says " + std::to_string(GetLastError()));
}
// A fit's code, on its way to the clipboard: another program can have it open for a moment, so it's tried each frame, for a second.
std::string g_code; int g_tries = 0;
HWND window() {  // the game's: the biggest one of this process
    struct Best { long area = 0; HWND h = nullptr; } best;
    EnumWindows([](HWND h, LPARAM to) -> BOOL {
        DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
        RECT r{}; if (pid != GetCurrentProcessId() || !IsWindowVisible(h) || !GetClientRect(h, &r)) return TRUE;
        auto* b = reinterpret_cast<Best*>(to);
        if (r.right * r.bottom > b->area) b->area = r.right * r.bottom, b->h = h;
        return TRUE;
    }, reinterpret_cast<LPARAM>(&best));
    return best.h;
}
void putCode() {
    if (g_code.empty()) return;
    bool put = false;
    if (OpenClipboard(window())) {
        const HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (g_code.size() + 1) * 2);
        if (auto* w = h ? static_cast<wchar_t*>(GlobalLock(h)) : nullptr) {
            for (size_t i = 0; i <= g_code.size(); ++i) w[i] = wchar_t((unsigned char)g_code.c_str()[i]);  // a code is plain letters
            GlobalUnlock(h), put = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, h);
        }
        if (h && !put) GlobalFree(h);
        CloseClipboard();
    }
    if (!put && ++g_tries < 60) return;
    say(put ? "code copied" : "code not copied, Windows says " + std::to_string(GetLastError()));
    tell(put ? "Code copied. Send it to a friend: Add a Code in the SolaceVI app." : "Couldn't copy it. Try again.");
    g_code.clear(), g_tries = 0;
}

// ---- The page ------------------------------------------------------------------------------------------------------------------------
struct Kind { const char* name; const char* icon; };
Kind kindOf(fit::Slot s) {  // of piece: in the player's words, and the menu's icon for it. In fit::Slot's order
    static const Kind k[] = {{"Top", "shirt"}, {"Shirt", "shirt"}, {"Sweater", "sweat"}, {"Hoodie", "sweat"}, {"Jacket", "jacket"}, {"Vest", "armor"}, {"Top", "swim"}, {"Top", "suit"}, {"Dress", "dress"}, {"Bodysuit", "suit"},
        {"Pants", "pants"}, {"Shorts", "shorts"}, {"Skirt", "skirt"}, {"Bottoms", "swim"}, {"Leggings", "pants"}, {"Shoes", "shoe"}, {"Socks", "sock"}, {"Hat", "cap"}, {"Shades", "glasses"}, {"Necklace", "gem"}, {"Bracelet", "ring"},
        {"Wrist", "watch"}, {"Ring", "ring"}, {"Piercing", "gem"}, {"Grillz", "gem"}, {"Audio", "head"}, {"Mask", "face"}, {"Gloves", "glove"}, {"Bag", "bag"}, {"Helmet", "cap"}, {"Vest", "armor"}, {"Hair", "hair"}, {"Hair color", "makeup"}, {"Piece", "shirt"}};
    static_assert(sizeof k / sizeof *k == fit::SLOTS, "one for each");
    return k[s];
}
const char* saysOf(const fit::Worn& p) {  // at the right of a piece: what it is, or that it isn't just what was asked for
    if (p.note.empty()) return kindOf(p.item->slot).name;
    return p.note == "added" ? "added" : p.note.compare(0, 3, "you") == 0 ? "close match" : p.note.compare(0, 16, "no color written") == 0 ? "any color" : p.note.find("color") != std::string::npos ? "closest color" : "closest";
}
std::string upTo(std::string s, size_t most) {  // that many bytes of it, and no letter cut in two
    if (s.size() <= most) return s;
    for (s.resize(most - 2); !s.empty() && (uint8_t(s.back()) & 0xC0) == 0x80;) s.pop_back();
    if (!s.empty()) s.pop_back();
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s + "...";
}
void showPage() {
    using solace::Row;
    std::deque<std::string> held;  // the rows only point at their words
    auto keep = [&held](std::string s) { held.push_back(std::move(s)); return held.back().c_str(); };
    std::vector<Row> r;
    r.push_back(Row(SOLACE_TEXT, "vibe", "Type a Vibe", "Any idea: beachy vibe, goth cowboy, date night, all black.").in("Make a fit").with("key").letters(200));
    r.push_back(Row(SOLACE_PASTE, "paste", "Paste Clothes", "Open an outfit on GTAFits, press Ctrl+A and Ctrl+C, then press this. Any list of clothes works too.").with("copy"));
    r.push_back(Row(SOLACE_PAGE, "ready", "Ready Vibes", "40 to pick from. One of them surprises you.").with("star"));
    if (g_asked) r.push_back(Row(SOLACE_CHOICE, "who", "Fits For", "The game doesn't say who you're playing, so pick it here.").with("person").of("Lucia\nJason").at(g_who == fit::MEN));
    if (!g_looks.empty()) {
        const Look& l = look(); const Side& s = side();
        const std::vector<size_t> on = rows();
        const char* const title = keep(upTo(std::string(nameOf(s.who)) + ": " + shownName(l), 38));
        if (l.pair()) r.push_back(Row(SOLACE_CHOICE, "view", "Show", "Two fits that go together. Save Both saves the two.").in(title).with("person").of(l.side[0].who == fit::WOMEN ? "Lucia\nJason" : "Jason\nLucia").at(g_view));
        for (size_t i = 0; i < on.size(); ++i) {
            const fit::Worn& w = s.fit.on[on[i]]; const bool locked = s.locked.count(w.item->id) != 0;
            r.push_back(Row(SOLACE_BUTTON, keep("piece-" + std::to_string(i)), keep(fit::full(*w.item)), "Press it for another one. Lock it, and it stays when you redo the rest.")
                            .with(locked ? "lock" : kindOf(w.item->slot).icon).says(locked ? "Locked" : saysOf(w)).alsoRight(locked ? "Unlock" : "Lock"));
            if (!i && !l.pair()) r.back().in(title);
        }
        const bool done = isSaved(l), some = !l.side[0].locked.empty() || !l.side[1].locked.empty();
        r.push_back(Row(SOLACE_BUTTON, "save", l.pair() ? "Save Both" : "Save Outfit", done ? keep("It's in My Looks, under " + std::string(l.pair() ? "Lucia and Jason" : nameOf(s.who)) + ". Pick it there to wear it.") : "Puts it in My Looks, where you can wear it. Nothing is saved until you press this.")
                        .in("Happy with it?").with(done ? "check" : "save").says(done ? keep("Saved as " + l.saved) : ""));
        r.push_back(Row(SOLACE_BUTTON, "again", some ? "Redo the Rest" : "Another One", canAgain() ? "The same idea again. Locked pieces stay." : "A pasted list stays as it is. Lock a piece, and the rest can be made anew.").with("dice").grey(!canAgain()));
        r.push_back(Row(SOLACE_TEXT, "change", "Change It in Words", "Like no hat, red shoes, more gold or all black.").with("key").letters(90));
        if (!g_swaps.empty()) r.push_back(Row(SOLACE_BUTTON, "unswap", "Undo the Swap", "Puts the piece you swapped back.").with("undo"));
        if (g_looks.size() > 1) {
            r.push_back(Row(SOLACE_BUTTON, "before", "The Fit Before", "Your last 30 are kept until you close the game.").with("undo").says(keep(std::to_string(g_at + 1) + " of " + std::to_string(g_looks.size()))).grey(g_at == 0));
            r.push_back(Row(SOLACE_BUTTON, "after", "The Next Fit", "Back towards the newest one.").with("play").grey(g_at + 1 >= g_looks.size()));
        }
        r.push_back(Row(SOLACE_BUTTON, "code", "Copy Its Code", "Send it to a friend. They add it in the SolaceVI app with Add a Code.").with("copy"));
    }
    r.push_back(Row(SOLACE_SWITCH, "hair", "Hair", "Off: fits leave your hair as it is.").in("What comes with it").with("hair").at(g_keep.hair));
    r.push_back(Row(SOLACE_SWITCH, "jewelry", "Jewelry", "Off: fits leave your own jewelry on.").with("gem").at(g_keep.jewelry));
    r.push_back(Row(SOLACE_SWITCH, "match", "Match", "On: Jason and Lucia each get a fit, and the two go together.").with("group").at(matching()));
    if (!g_looks.empty()) {
        std::vector<std::string> notes = side().fit.notes; notes.insert(notes.begin(), side().fit.about);
        if (!g_keep.jewelry && !g_ownKnown) notes.push_back("This ViceHook can't tell what jewelry you have on, so it comes off with the old clothes.");
        else if (!g_keep.jewelry && side().who != g_who) notes.push_back(std::string("You're not playing ") + nameOf(side().who) + ", so jewelry " + nameOf(side().who) + " has on now comes off with this fit.");
        for (size_t i = 0; i < notes.size() && i < 8; ++i) { r.push_back(Row(SOLACE_INFO, keep("note-" + std::to_string(i)), keep(upTo(notes[i], 76)), keep(notes[i])).with("info")); if (!i) r.back().in("Good to know"); }
    }
    if (const int e = g_link.page("main", "Outfit Generator", r)) say("the menu didn't take the page: " + std::to_string(e));
}
void showReady() {
    std::vector<std::string> ids; std::vector<solace::Row> r;
    for (size_t i = 0; i < READY; ++i) ids.push_back("ready-" + std::to_string(i));
    for (size_t i = 0; i < READY; ++i) r.push_back(solace::Row(SOLACE_BUTTON, ids[i].c_str(), kReady[i], i ? "Makes a fit out of it." : "Picks one of these for you.").with(i ? "star" : "dice"));
    g_link.page("ready", "Ready Vibes", r);
}
void use(const SolaceEvent& e, const std::string& text) {  // what the player did
    const std::string row = e.row; const bool on = e.number != 0;
    whoNow();
    if (e.what == SOLACE_OPENED) return readJewelry();
    if (row == "vibe" || row == "paste") return makeFit(text);
    if (row.compare(0, 6, "ready-") == 0) {
        const size_t i = size_t(atoi(row.c_str() + 6));
        if (i < READY) makeFit(kReady[i ? i : 1 + g_random() % (READY - 1)]), g_link.open("main");
        return;
    }
    if (row == "who") { g_who = on ? fit::MEN : fit::WOMEN, g_asked = true; return; }
    if (row == "hair") { g_keep.hair = on; return keepSwitches(); }
    if (row == "jewelry") { g_keep.jewelry = on; return keepSwitches(); }
    if (row == "match") {
        g_match = on, keepSwitches();
        if (!g_looks.empty() && on != look().pair()) { if (on) pairUp(look(), nullptr); else look().side[1] = Side(), g_view = 0, g_swaps.clear(); }
        return;
    }
    if (g_looks.empty()) return;
    if (row == "change") { if (e.what == SOLACE_PASTED) makeFit(text); else if (text.find_first_not_of(' ') != std::string::npos) changeIt(text); }  // a whole page can be pasted here too
    else if (row == "view") g_view = look().pair() && on ? 1 : 0;
    else if (row.compare(0, 6, "piece-") == 0) {
        const std::vector<size_t> v = rows(); const size_t i = size_t(atoi(row.c_str() + 6));
        if (i >= v.size()) return;
        const uint32_t id = side().fit.on[v[i]].item->id;
        if (e.what == SOLACE_RIGHT) { if (!side().locked.erase(id)) side().locked.insert(id); }
        else if (swapPiece(v[i], 1)) g_swaps.push_back({v[i], g_view});
    } else if (row == "unswap" && !g_swaps.empty()) {
        g_view = g_swaps.back().second, swapPiece(g_swaps.back().first, -1), g_swaps.pop_back();
    } else if (row == "save") saveIt();
    else if (row == "again") again();
    else if (row == "code") g_code = fit::code(side().fit, side().who, shownName(look()), g_keep), g_tries = 0;
    else if (row == "before" || row == "after") {
        if (row == "before" ? g_at > 0 : g_at + 1 < g_looks.size()) row == "before" ? --g_at : ++g_at, g_swaps.clear();
        if (!look().pair()) g_view = 0;
    }
}
void joined() {
    HMODULE menu = nullptr;  // the copy that runs is the one whose add-ons these are
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(solace_board()->api), &menu);
    g_menu = folderOf(menu) + L"SolaceVI\\";
    say(std::string("in the add-ons of SolaceVI ") + g_link.state().menu_version);
    whoNow(), readJewelry(), showPage(), showReady();
}
void main_() {
    CreateDirectoryW(ours().c_str(), nullptr);
    g_log = CreateFileW((ours() + L"log.txt").c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    say(NAME " " MOD_BUILD);
    wchar_t exe[1024]; exe[GetModuleFileNameW(nullptr, exe, 1023)] = 0;  // which launcher and which ViceHook, for a report
    std::string game; for (const wchar_t* c = exe; *c; ++c) if (*c == L'\\' || *c == L'/') game.clear(); else game += *c < 0x80 ? char(*c) : '?';
    char build[128] = "older than 0.9.1"; if (const auto f = hook<int (*)(char*, int)>("getHookBuild")) f(build, sizeof build);
    say("in " + game + ", ViceHook " + build + (hook<void*>("pedWorn") ? "" : ", which can't tell what's worn"));
    readSwitches(), fit::book();
    logLine(NAME " " MOD_BUILD ": loaded, its page is in SolaceVI under Add-ons");
    bool told = false; int refused = 0;
    for (;; scriptWait(0)) {
        if (g_link.tick()) {
            if (g_link.joined()) joined();
            bool fresh = false; SolaceEvent e; std::string text;
            while (g_link.event(&e, &text)) use(e, text), fresh = true;
            if (fresh) showPage();
            putCode();
        } else if (solace_board() && solace_board()->api) {
            if (refused != g_link.refused()) refused = g_link.refused(), say("the menu turned it away: " + std::to_string(refused));
        } else if (!told && GetTickCount64() - g_clock > 20000 && (me().a || me().b)) {  // in the game, and no menu with add-ons in it
            told = true, say("no SolaceVI with add-ons is running"), logLine(NAME ": needs SolaceVI " MENU_NEEDED " or newer");
            showNotification(NAME " needs SolaceVI " MENU_NEEDED " or newer. Update the SolaceVI menu, then find this under Add-ons.");
        }
    }
}
}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID ending) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        scriptRegister(module, main_);
    } else if (reason == DLL_PROCESS_DETACH) {
        if (!ending) g_link.leave();  // at the game's end the menu may be gone already
        scriptUnregister(module);
        if (g_log != INVALID_HANDLE_VALUE) CloseHandle(g_log);
    }
    return TRUE;
}
