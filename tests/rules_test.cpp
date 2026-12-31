// What must hold for every fit: every word the box knows, both leads, several goes, alone and in pairs.
#include "fit.h"
using namespace fit;
int main(int, char** a) {  // rules_test PART of 4
    int fits_ = 0, bad = 0, same = 0, pairs = 0; std::set<std::string> seen;
    std::vector<std::string> t; for (const Word& w : kWords) t.push_back(w.w); for (const Noun& n : kNouns) t.push_back(n.w); for (const ColorWord& c : kColorWords) t.push_back(c.w); for (const Pair& p : kPairs) t.push_back(p.from);
    const size_t one = t.size(); Random r(5); for (int k = 0; k < 700; ++k) t.push_back(t[r.next() % one] + (k % 3 ? " " : " with ") + t[r.next() % one]);
    auto fail = [&](const std::string& x, int who, const char* why, const Fit& f) { if (seen.insert(std::string(why) + x.substr(0, 3)).second && bad < 40) { printf("%s, %s: %s:", x.c_str(), who == 2 ? "Lucia" : "Jason", why); for (auto& w : f.on) printf(" %s |", full(*w.item).c_str()); puts(""); } ++bad; };
    size_t at = 0; for (const std::string& x : t) if (at++ % 4 == size_t(atoi(a[1]))) for (int who = 1; who <= 2; ++who) {
        std::set<uint32_t> tired, before;
        for (int k = 0; k < 2; ++k) {
            const Fit f = make(x, who, 100 + k * 7, &tired); ++fits_;
            if (f.pieces) { fail(x, who, "read as pieces", f); continue; }
            const Item *hair = nullptr, *color = nullptr; bool hat = false; int jewels = 0;
            for (const Worn& w : f.on) { const Item& i = *w.item; if (i.slot == S_hair) hair = &i; if (i.slot == S_haircolor) color = &i; hat |= i.slot == S_hat || i.slot == S_helmet; jewels += isJewelry(i.slot); }
            const bool noHair = x.find("no hair") != std::string::npos;
            if (!hair && !noHair) fail(x, who, "no hair", f);
            if (hair && !color && !(hair->cut & OWN_COLOR)) fail(x, who, "hair without a color", f);
            if (hair && hat && (hair->cut & UNDER_NO_HAT)) { bool asked = false; const Wish w = understand(x); asked = !w.hair.empty(); if (!asked) fail(x, who, "hair that doesn't go under a hat", f); }
            {   // the switches: off takes just those out, and what's worn now goes in
                Keep k0; const std::string o = outfit(f), h = [&] { Keep q; q.hair = false; return outfit(f, q); }(), j = [&] { Keep q; q.jewelry = false; q.own = {{0x87C12591, 0x284F1925}}; return outfit(f, q); }();
                if (h.find("hair") != std::string::npos || o.compare(0, h.size(), h)) fail(x, who, "hair off changes more than the hair", f);
                if (j.find("=87C12591:284F1925") == std::string::npos || j.find(":7FE84E9E") != std::string::npos || j.find(":1B2AE76C") != std::string::npos || (o.find("hairset") == std::string::npos) != (j.find("hairset") == std::string::npos)) fail(x, who, "jewelry off isn't right", f);
            }
            std::set<int> p; bool dress = false, legs = false, up = false, shoes = false, under = false; std::set<uint32_t> now;
            for (const Worn& w : f.on) {
                const Slot s = w.item->slot; now.insert(w.item->id), tired.insert(w.item->id);
                if (!p.insert(place(s)).second) fail(x, who, "two pieces in one place", f);
                if (!fits(*w.item, who)) fail(x, who, "the other lead's piece", f);
                dress |= s == S_dress || s == S_coverall, legs |= place(s) == 1, under |= s == S_undies, up |= s == S_top || s == S_bra || s == S_shirt || s == S_sweat || s == S_hoodie || s == S_onepiece, shoes |= s == S_shoes;
            }
            if (dress && (legs || up)) fail(x, who, "a dress over something", f);
            if (!dress && !legs && !under && !(up && p.count(10 + S_onepiece))) fail(x, who, "no bottom", f);
            if (who == WOMEN && !dress && !up) fail(x, who, "no top", f);
            if (!shoes && x.find("barefoot") == std::string::npos && x.find("shoeless") == std::string::npos && x.find("bare") == std::string::npos) fail(x, who, "no shoes", f);
            if (k) { ++pairs; std::vector<uint32_t> i; std::set_intersection(now.begin(), now.end(), before.begin(), before.end(), std::back_inserter(i)); same += now == before; }
            before = now;
        }
    }
    printf("%d fits, %d broke a rule; asked twice: %d of %d came out the same\n", fits_, bad, same, pairs);
}
