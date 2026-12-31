// Fits that are changed: in words, one piece at a time, with pieces locked, and a second one to go with them.
#include "fit.h"
using namespace fit;
static int g_bad = 0, g_all = 0; static std::map<std::string, int> g_why;
static void check(bool ok, const char* why, const std::string& what, const Fit& f) {
    ++g_all; if (ok) return;
    ++g_bad; if (++g_why[why] <= 4) { printf("%s: %s:", why, what.c_str()); for (auto& w : f.on) printf(" %s |", full(*w.item).c_str()); puts(""); }
}
static bool sound(const Fit& f, int who, bool barefoot) {
    std::set<int> p; bool dress = false, legs = false, up = false, shoes = false, under = false, hair = false, color = false, own = false;
    for (const Worn& w : f.on) {
        const Slot s = w.item->slot;
        if (!p.insert(place(s)).second || !fits(*w.item, who)) return false;
        dress |= Maker::whole(s), legs |= place(s) == 1, under |= s == S_undies, up |= Maker::upper(s), shoes |= s == S_shoes, hair |= s == S_hair, color |= s == S_haircolor, own |= s == S_hair && w.item->cut & OWN_COLOR;
    }
    if (hair && !color && !own) return false;
    return !(dress && (legs || up)) && (dress || legs || under || (up && p.count(10 + S_onepiece))) && (who == MEN || dress || up) && (shoes || barefoot);
}
static const Item* in(const Fit& f, Slot s) { for (const Worn& w : f.on) if (w.item->slot == s) return w.item; return nullptr; }
static int left(const Fit& a, const Fit& b) { int n = 0; for (auto& x : a.on) n += std::any_of(b.on.begin(), b.on.end(), [&](const Worn& y) { return x.item == y.item; }); return n; }
int main() {
    const char* const kFirst[] = {"beachy vibe", "club vibe", "goth", "hip hop", "work meeting", "red dress", "suit", "y2k", "gym", "bikini", "cowboy", "all black", "asdf", "denim jacket and baggy jeans", "Baggy Jeans (Medium Faded Indigo)\nCanvas High Tops (Black & White)\nBandana (Red Paisley)\nSlim Fit Tank (Black)"};
    const char* const kChanges[] = {"no hat", "all black", "more gold", "swap the shoes", "make the hair pink", "red shoes", "no jewelry", "more goth", "add a jacket", "shorts", "a dress", "less black", "braids", "sexier", "white shirt", "different top", "gold chain", "no jacket", "blonde", "change the hair", "make it blue", "beanie", "add glasses", "no shoes", "boots", "silver jewelry", "swap the pants for shorts", "no hair", "hoodie"};
    Random r(99); int same = 0, turns = 0, black = 0, blacks = 0, matched = 0, mates = 0;
    for (int who = 1; who <= 2; ++who) for (const char* first : kFirst) for (int go = 0; go < 14; ++go) {
        Idea i{first, {}}; Fit f = make(first, who, r.next()); std::string said = first; bool barefoot = false; std::set<uint32_t> locked, tired;
        for (int step = 0; step < 5; ++step) {
            const std::string t = kChanges[r.next() % (sizeof kChanges / sizeof *kChanges)]; said += " > " + t;
            const Fit was = f; std::set<uint32_t> seen; for (auto& w : f.on) seen.insert(w.item->id);
            change(f, i, t, who, r.next(), locked, &seen); barefoot = barefoot || t == "no shoes"; if (t == "red shoes" || t == "swap the shoes" || t == "boots") barefoot = false;
            check(sound(f, who, barefoot), "not a whole outfit", said, f);
            for (uint32_t id : locked) if (t == "all black" || t == "more goth" || t == "sexier" || t == "more gold" || t == "less black" || t == "make it blue") check(std::any_of(f.on.begin(), f.on.end(), [&](const Worn& w) { return w.item->id == id; }), "a locked piece went", said, f);
            if (t == "no hat") check(!in(f, S_hat), "still a hat", said, f);
            if (t == "no jewelry") for (int k = S_neck; k <= S_grill; ++k) check(!in(f, Slot(k)), "still jewelry", said, f);
            if (t == "red shoes") check(in(f, S_shoes) && (in(f, S_shoes)->colors >> C_red & 1 || std::any_of(f.on.begin(), f.on.end(), [](const Worn& w) { return w.item->slot == S_shoes && !w.note.empty(); })), "the shoes are not red, and it does not say so", said, f);
            if (t == "swap the shoes" && in(was, S_shoes)) check(in(f, S_shoes) && in(f, S_shoes) != in(was, S_shoes) && left(was, f) >= int(was.on.size()) - 1, "swapping the shoes did more or less", said, f);
            if (t == "make the hair pink") check(in(f, S_haircolor) && in(f, S_haircolor)->colors >> C_pink & 1, "the hair isn't pink", said, f);
            if (t == "gold chain") check(in(f, S_neck) && in(f, S_neck)->colors >> C_gold & 1, "no gold chain", said, f);
            if (t == "hoodie") check(in(f, S_hoodie), "no hoodie", said, f);
            if (t == "a dress" && who == WOMEN) check(in(f, S_dress), "no dress", said, f);
            if (t == "all black") for (auto& w : f.on) if (w.item->slot < S_glasses && !locked.count(w.item->id)) ++blacks, black += w.item->main == C_black;
            if (step == 1 && f.on.size() > 3) { locked.clear(), locked.insert(f.on[r.next() % f.on.size()].item->id); }
            std::vector<uint32_t> keep(locked.begin(), locked.end()); locked.clear(); for (uint32_t id : keep) for (auto& w : f.on) if (w.item->id == id) locked.insert(id);
        }
        // one piece at a time
        const size_t row = r.next() % f.on.size(); std::set<uint32_t> seen{f.on[row].item->id}; const Slot slot = f.on[row].item->slot;
        for (int k = 0; k < 6; ++k) { const Item* x = another(f, row, i, who, r.next(), seen); if (!x) break; check(x->slot == slot && !seen.count(x->id) && fits(*x, who), "another piece isn't one", said, f); Fit g = f; g.on[row].item = x; check(sound(g, who, barefoot), "not whole after one piece", said, g); seen.insert(x->id); }
        // everything but two
        locked.clear(); for (int k = 0; k < 2; ++k) locked.insert(f.on[r.next() % f.on.size()].item->id);
        for (auto& w : f.on) tired.insert(w.item->id);
        Fit g = f; again(g, i, who, r.next(), locked, &tired); ++turns, same += left(f, g) > int(locked.size()) + 1;
        check(sound(g, who, barefoot), "not whole after a reroll", said, g);
        for (uint32_t id : locked) check(std::any_of(g.on.begin(), g.on.end(), [&](const Worn& w) { return w.item->id == id; }), "a reroll took a locked piece", said, g);
        // the other one's
        const Fit m = mate(f, i, 3 - who, r.next(), {}, nullptr); check(sound(m, 3 - who, barefoot), "the matching fit isn't whole", said, m); ++mates, matched += m.about.find(':') != std::string::npos;
    }
    printf("%d checks of changed fits, %d wrong; all black: %d of %d pieces; rerolls with 2 locked that kept more: %d of %d; matching fits that share a color or a look: %d of %d\n", g_all, g_bad, black, blacks, same, turns, matched, mates);
    return g_bad != 0;
}
