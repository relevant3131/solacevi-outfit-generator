// Reads clothing names out of any text, and makes an outfit from a few words. Plain C++, no Windows and no game in here:
// tests/cli.cpp runs the same code. The clothing list is items.inc, what the words mean is vibes.inc.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace fit {
#include "items.inc"
#include "vibes.inc"
constexpr int kItemCount = int(sizeof kItems / sizeof *kItems), kStyleCount = int(sizeof kStyles / sizeof *kStyles);
constexpr int MEN = 1, WOMEN = 2;
using Tokens = std::vector<std::string>;

struct Worn { const Item* item; std::string note; };          // note: why this one, when it isn't exactly what was written
struct Fit {
    bool pieces = false;            // read as a list of clothes; else as a vibe
    std::vector<Worn> on;
    std::vector<std::string> notes; // what the player should know: not found, left out, guessed
    std::string name;               // "Beach vibe"
    std::string about;              // "Read as a vibe: beach + western"
    std::string key;                // the style, where nothing in the words said one: it stays when the fit is changed
    bool ok() const { return !on.empty(); }
};

inline std::string full(const Item& i) { return *i.var ? std::string(i.name) + " (" + i.var + ")" : i.name; }
inline bool has(const Item& i, int tag) { return i.tags >> tag & 1; }

// ---- Words --------------------------------------------------------------------------------------------------------------
// Lower case, accents off, "T-Shirt" one word, everything else split at what isn't a letter or a number. '\n' and list marks stay as "|".
inline void put(Tokens& out, std::string& w) { if (!w.empty()) out.push_back(w), w.clear(); }
inline Tokens split(const std::string& s, bool marks = false) {
    static const struct { const char *from, *to; } kFold[] = {{"é", "e"}, {"É", "e"}, {"è", "e"}, {"á", "a"}, {"à", "a"}, {"ã", "a"}, {"í", "i"}, {"ó", "o"}, {"ú", "u"}, {"ü", "u"}, {"ñ", "n"}, {"ç", "c"}, {"ß", "ss"}, {"Í", "i"}, {"Á", "a"}, {"Ó", "o"}, {"ö", "o"}, {"ä", "a"}, {"¡", ""}, {"’", "'"}, {"‘", "'"}};
    Tokens out; std::string w;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = (unsigned char)s[i];
        if (c >= 0x80) {
            bool hit = false;
            for (const auto& f : kFold) if (const size_t n = strlen(f.from); s.compare(i, n, f.from) == 0) { if (*f.to != '\'') w += f.to; i += n, hit = true; break; }
            if (hit) continue;
            put(out, w);
            if (marks && (s.compare(i, 3, "•") == 0 || s.compare(i, 2, "·") == 0)) out.push_back("|");
            i += c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
            continue;
        }
        ++i;
        if (isalnum(c)) w += char(tolower(c));
        else if (c == '\'' || c == '*') continue;
        else if (c == '-' && (w == "t" || w == "v" || w == "d" || w == "o") && i < s.size() && isalpha((unsigned char)s[i])) continue;  // T-Shirt, V-Rock
        else if (c == '.' && !w.empty() && i < s.size() && isalpha((unsigned char)s[i]) && w.size() == 1) continue;                       // U.S.A.M.
        else {
            put(out, w);
            if (marks && strchr("\n,;|\t", c) && (out.empty() || out.back() != "|")) out.push_back("|");
        }
    }
    put(out, w);
    for (std::string& t : out) if (t == "tee" || t == "tshirts" || t == "tees") t = "tshirt"; else if (t == "grey") t = "gray"; else if (t == "sweatshirts") t = "sweatshirt";
    Tokens two;  // "t shirt"
    for (size_t i = 0; i < out.size(); ++i) if (out[i] == "t" && i + 1 < out.size() && (out[i + 1] == "shirt" || out[i + 1] == "shirts")) two.push_back("tshirt"), ++i; else two.push_back(out[i]);
    return two;
}
inline std::string join(const Tokens& t, size_t a = 0, size_t b = size_t(-1), const char* with = " ") {
    std::string s; for (size_t i = a; i < t.size() && i < b; ++i) s += (s.empty() ? "" : with) + t[i]; return s;
}
inline int distance(const std::string& a, const std::string& b, int most) {  // typing mistakes between two words; most + 1: more than that
    if (std::abs(int(a.size()) - int(b.size())) > most) return most + 1;
    std::vector<int> p(b.size() + 1), q(b.size() + 1), o;
    for (size_t j = 0; j <= b.size(); ++j) p[j] = int(j);
    for (size_t i = 1; i <= a.size(); ++i) {
        q[0] = int(i); int low = q[0];
        for (size_t j = 1; j <= b.size(); ++j) {
            q[j] = std::min({p[j] + 1, q[j - 1] + 1, p[j - 1] + (a[i - 1] != b[j - 1])});
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) q[j] = std::min(q[j], o[j - 2] + 1);
            low = std::min(low, q[j]);
        }
        if (low > most) return most + 1;
        o = p, p = q;
    }
    return std::min(p[b.size()], most + 1);
}
inline int slips(size_t n) { return n >= 8 ? 2 : n >= 4 ? 1 : 0; }  // how many a word of this length may have

// ---- The clothing list, looked up by its words ------------------------------------------------------------------------------
struct Name { Tokens words; std::vector<const Item*> items; std::string text; };
struct Book {
    std::vector<Name> names;
    std::unordered_map<std::string, std::vector<int>> first;          // names by their first word
    std::unordered_map<std::string, int> count;                       // names that have this word
    std::unordered_map<std::string, std::vector<const Item*>> word;   // pieces with this word in name or color
    std::unordered_map<const Item*, Tokens> var;
    std::vector<std::string> flat;                                    // each piece's name and color, small letters, " a b c "
    std::vector<std::pair<int, int>> maker;                           // the first word of its name and the second, as numbers; -1: says nothing
    std::map<std::string, const Word*> vocab;
    std::map<std::string, const Noun*> nouns;
    std::map<std::string, int> colors;
    std::set<std::string> filler;
    Book() {
        std::map<std::string, int> at;
        std::map<std::string, int> number; for (const char* c : {"high", "long", "slim", "classic", "basic", "short"}) number[c] = -1;
        for (const Item& i : kItems) {
            flat.push_back(" " + join(split(full(i))) + " ");
            const Tokens n = split(i.name);
            auto num = [&](const std::string& w) { return number.emplace(w, int(number.size())).first->second; };
            maker.push_back({n.size() > 1 ? num(n[0]) : -1, n.size() > 1 ? num(n[1]) : -1});
            const auto r = at.emplace(i.name, int(names.size()));
            if (r.second) names.push_back({split(i.name), {}, i.name});
            names[size_t(r.first->second)].items.push_back(&i);
            var[&i] = split(i.var);
            if (i.slot == S_other || i.slot == S_haircolor) continue;
            std::set<std::string> seen;
            for (const std::string& w : split(full(i))) if (w.size() > 2 && seen.insert(w).second) word[w].push_back(&i);
        }
        for (size_t n = 0; n < names.size(); ++n) {
            if (names[n].words.empty()) continue;
            first[names[n].words[0]].push_back(int(n));
            for (const std::string& w : std::set<std::string>(names[n].words.begin(), names[n].words.end())) ++count[w];
        }
        for (auto& f : first) std::sort(f.second.begin(), f.second.end(), [this](int a, int b) { return names[size_t(a)].words.size() > names[size_t(b)].words.size(); });
        for (const Word& w : kWords) vocab[w.w] = &w;
        for (const Noun& n : kNouns) nouns[n.w] = &n;
        for (const ColorWord& c : kColorWords) colors[c.w] = c.c;
        for (const char* f : kFiller) filler.insert(f);
    }
};
inline const Book& book() { static const Book b; return b; }
inline bool clothing(Slot s) { return s < S_hair; }
inline bool isHair(Slot s) { return s == S_hair || s == S_haircolor; }
inline bool isJewelry(Slot s) { return s >= S_neck && s <= S_grill; }  // necklaces, bracelets, watches, rings, piercings and earrings, grillz
enum { UNDER_NO_HAT = 2, OWN_COLOR = 4 };                              // what Item::cut says of a hairstyle
inline bool fits(const Item& i, int who) { return !i.gender || i.gender == who; }

// One place on the body holds one piece. A top, a shirt and a jacket are three places, so they go over each other, as in the game's wardrobe.
inline int place(Slot s) {
    switch (s) {
    case S_pants: case S_shorts: case S_skirt: case S_leggings: return 1;
    case S_top: case S_bra: return 2;
    case S_sweat: case S_hoodie: return 3;
    case S_hat: case S_helmet: return 4;
    default: return 10 + s;
    }
}

// ---- Reading a list of clothes -----------------------------------------------------------------------------------------------
struct Hit { const Name* name; const Item* item; bool written; std::string note; size_t at; bool weak = false; };  // written: its color is in the text too; weak: in the middle of a sentence

// The color meant by the words after (or right before) a name: how many of its words are there, in order.
inline const Item* variant(const Name& n, const Tokens& t, size_t from, size_t start, int who, bool* exact, std::string* wrote) {
    const Book& b = book();
    const Item* best = nullptr; double most = -1; size_t used = 0;
    *exact = false;
    for (const Item* i : n.items) {
        if (!fits(*i, who)) continue;
        const Tokens& v = b.var.at(i);
        double score = 0; size_t k = from, got = 0, slipped = 0;
        for (const std::string& w : v) {
            for (size_t j = k; j < t.size() && j < k + 2; ++j)
                if (t[j] == w || (w.size() > 3 && distance(t[j], w, slips(w.size())) <= slips(w.size()))) { got++, slipped += t[j] != w, k = j + 1; break; }
        }
        score = v.empty() ? 0.01 : double(got) / double(v.size()) - 0.01 * double(slipped) + (got == v.size() ? 1 : 0) + 0.001 * double(got);
        if (got < v.size()) {  // "black leather ankle strap stilettos"
            size_t before = 0;
            for (const std::string& w : v) for (size_t j = start > 4 ? start - 4 : 0; j < start; ++j) if (t[j] == w) { ++before; break; }
            if (before) score = std::max(score, double(before) / double(v.size()) * 0.9 + (before == v.size() ? 0.9 : 0));
        }
        if (score > most) most = score, best = i, *exact = (got == v.size() && !slipped) || v.empty(), used = k;
    }
    if (best && most < 0.3) {  // no color of this one is written: a plain color word may still say it
        int color = -1;
        for (size_t j = from; j < t.size() && j < from + 3 && color < 0; ++j) if (t[j] == "|") break; else if (b.colors.count(t[j])) color = b.colors.at(t[j]);
        for (size_t j = start; color < 0 && j-- > (start > 3 ? start - 3 : 0);) if (t[j] == "|") break; else if (b.colors.count(t[j])) color = b.colors.at(t[j]);
        best = nullptr;
        for (const Item* i : n.items) if (fits(*i, who) && color >= 0 && color < COLORS && i->main == color) { best = i; break; }
        if (!best && color >= 0) for (const Item* i : n.items) if (fits(*i, who) && (i->colors >> color & 1)) { best = i; break; }
        if (best) used = from;
    }
    if (wrote) *wrote = join(t, from, std::max(used, from));
    return best;
}
// How sure a name alone is: "Pop Star" or "Bandana" in the middle of a sentence means nothing.
inline bool alone(const Tokens& t, size_t a, size_t b) { return (a == 0 || t[a - 1] == "|") && (b >= t.size() || t[b] == "|"); }

inline std::vector<Hit> read(const std::string& text, int who, std::vector<std::string>* others) {
    const Book& b = book();
    std::vector<Hit> hits;
    std::string marked = text;  // a color in brackets belongs to the name before it, whatever is in the brackets
    for (size_t i = 0, deep = 0; i < marked.size(); ++i) { char& c = marked[i]; if (c == '(' || c == '[') deep = 1; else if (c == ')' || c == ']') deep = 0, c = '\x01'; else if (c == '\n') deep = 0; else if (deep && strchr(",/;|+", c)) c = ' '; }
    Tokens t; std::vector<uint8_t> open;  // open: a bracket starts before this word
    {   // brackets, kept beside the words
        std::string part; bool in = false;
        auto flush = [&] { const Tokens p = split(part, true); for (size_t i = 0; i < p.size(); ++i) t.push_back(p[i]), open.push_back(in && i == 0); part.clear(); };
        for (char c : marked) {
            if (c == '(' || c == '[') flush(), in = true;
            else if (c == '\x01') flush(), in = false;
            else part += c;
        }
        flush();
    }
    const size_t N = t.size();
    for (size_t i = 0; i < N;) {
        const auto f = b.first.find(t[i]);
        bool took = false;
        if (f != b.first.end()) for (int ni : f->second) {
            const Name& n = b.names[size_t(ni)];
            const size_t e = i + n.words.size();
            if (e > N || !std::equal(n.words.begin(), n.words.end(), t.begin() + long(i))) continue;
            const Slot slot = n.items[0]->slot;
            const bool bracket = e < N && open[e], line = alone(t, i, e);
            if (!clothing(slot)) {  // hair, makeup and tattoos have names like "Everyday" and "Pink": only when a line says just that, or with its color in brackets
                const bool priced = slot == S_hair && (n.words.size() > 2 || (n.words.size() > 1 && e < N && isdigit((unsigned char)t[e][0])));  // a page run together into one line
                if (slot == S_haircolor && !hits.empty() && hits.back().item && !isHair(hits.back().item->slot) && b.var.at(hits.back().item) == n.words) continue;  // the color of the piece on the line before
                if (!line && !priced && !(bracket && *n.items[0]->var)) continue;
            } else if (n.words.size() == 1 && !line && !bracket) {  // "Ugglies Ash Gray": only with one of its colors right behind it, and nothing else on the line
                if (i && t[i - 1] != "|") continue;
                size_t z = e; while (z < N && t[z] != "|") ++z;
                const Tokens rest(t.begin() + long(e), t.begin() + long(z));
                if (std::none_of(n.items.begin(), n.items.end(), [&](const Item* it) { return b.var.at(it) == rest; })) continue;
            }
            bool any = false, exact = false;
            for (const Item* it : n.items) any = any || fits(*it, who);
            if (!any) { if (others && clothing(slot) && (line || bracket)) others->push_back(n.text); i = e, took = true; break; }
            std::string wrote;
            const Item* it = variant(n, t, e, i, who, &exact, &wrote);
            Hit h{&n, it, it && exact && *it->var, "", i};
            size_t colors = 0; for (const Item* x : n.items) colors += fits(*x, who);
            if (!it) {
                for (const Item* x : n.items) if (fits(*x, who)) { h.item = x; break; }
                if (bracket) { size_t z = e; while (z < N && z < e + 6 && t[z] != "|") ++z; h.note = "no color called \"" + join(t, e, z) + "\", so this one"; }
                else if (colors > 1) h.note = "no color written, so this one";
            } else if (!exact && colors > 1) h.note = "closest color";
            // the same name in several versions of its color (Black, Black #2): the one written wins, and #2 only when written
            h.weak = !h.written && !line && !bracket && slot != S_hair;
            hits.push_back(h);
            i = e, took = true;
            break;
        }
        if (!took) ++i;
    }
    // Lines that aren't a name but nearly: "Bagy Jeans (Medium Fadd Indigo)"
    for (size_t i = 0; i < N;) {
        size_t e = i; while (e < N && t[e] != "|") ++e;
        const size_t len = e - i;
        const bool done = std::any_of(hits.begin(), hits.end(), [&](const Hit& h) { return h.at >= i && h.at < e; });
        if (!done && len >= 2 && len <= 12) {
            const Name* best = nullptr; double cost = 9; size_t end = 0;
            for (const Name& n : b.names) {
                const size_t w = n.words.size();
                if (w < 2 || w > len || !clothing(n.items[0]->slot)) continue;
                int slip = 0, chars = 0; bool ok = true;
                for (size_t k = 0; k < w && ok; ++k) {
                    const int most = slips(n.words[k].size()), dd = distance(t[i + k], n.words[k], most);
                    ok = dd <= most, slip += dd, chars += int(n.words[k].size());
                }
                if (!ok || !slip || slip > 1 + chars / 6) continue;
                bool any = false; for (const Item* it : n.items) any = any || fits(*it, who);
                const double c = double(slip) / chars - 0.02 * double(w);
                if (any && c < cost) cost = c, best = &n, end = i + w;
            }
            if (best) {
                bool exact = false;
                const Item* it = variant(*best, t, end, i, who, &exact, nullptr);
                if (!it) for (const Item* x : best->items) if (fits(*x, who)) { it = x; break; }
                hits.push_back({best, it, exact, "you wrote \"" + join(t, i, e) + "\"", i});
            }
        }
        i = e + 1;
    }
    // Among a real list, "red plaid flannel shirt" in a comment isn't one of the pieces.
    if (std::count_if(hits.begin(), hits.end(), [](const Hit& h) { return h.written; }) >= 3) hits.erase(std::remove_if(hits.begin(), hits.end(), [](const Hit& h) { return h.weak; }), hits.end());
    std::stable_sort(hits.begin(), hits.end(), [](const Hit& x, const Hit& y) { return x.at < y.at; });
    return hits;
}

// ---- A vibe ------------------------------------------------------------------------------------------------------------------
struct Garment { const Noun* noun; std::vector<int> colors; std::vector<const Op*> ops; Tokens words; std::string wrote; bool no = false; };
struct Wish {
    float style[64] = {}, tags[TAGS] = {}, colors[COLORS + 2] = {};
    bool avoid[SLOTS] = {}, need[SLOTS] = {};
    std::map<std::string, float> words;        // pieces with this in their name
    std::vector<Garment> garments;
    Tokens unknown, known; std::vector<std::string> fixed;  // fixed: typing mistakes, as "beechy → beachy"
    std::vector<Garment> hair;                 // "pink hair", "braids"
    bool bling = false; int metal = -1;        // "with gold jewelry"
    bool tellsStyle = false;                   // a style was named, not only colors or clothes
    bool only = false;                         // "all black"
    bool any() const { for (float s : style) if (s) return true; for (float x : tags) if (x) return true; for (float x : colors) if (x) return true; return !words.empty(); }
};
struct Random {  // the same number gives the same fit
    uint64_t s; explicit Random(uint64_t x) : s(x * 0x9E3779B97F4A7C15ull + 0x1234567ull) { next(); next(); }
    uint64_t next() { s ^= s << 13, s ^= s >> 7, s ^= s << 17; return s; }
    double unit() { return double(next() >> 11) / 9007199254740992.0; }
};
inline std::string stem(std::string w) {  // beachy, beaches, raver's
    auto cut = [&w](const char* e, size_t keep) { const size_t n = strlen(e); if (w.size() >= n + keep && w.compare(w.size() - n, n, e) == 0) return w.resize(w.size() - n), true; return false; };
    for (const char* e : {"core", "ish", "wave", "like", "vibes", "vibe", "style"}) if (cut(e, 3)) return w;
    if (cut("ies", 3)) return w + "y";
    for (const char* e : {"ing", "ers", "er", "es", "s", "y"}) if (cut(e, 3)) return w;
    return w;
}
template <class M> auto lookup(const M& m, const std::string& w) -> decltype(m.find(w)) {
    auto f = m.find(w);
    if (f == m.end()) if (const std::string s = stem(w); s != w) { f = m.find(s); if (f == m.end() && s.size() > 3 && s[s.size() - 1] == s[s.size() - 2]) f = m.find(s.substr(0, s.size() - 1)); if (f == m.end()) f = m.find(s + "e"); if (f == m.end()) f = m.find(s + "y"); }
    return f;
}
template <class M> std::string nearest(const M& m, const std::string& w) {
    std::string best; int least = 9;
    const int most = w.size() >= 8 ? 2 : w.size() >= 5 ? 1 : 0;
    if (most) for (const auto& v : m) if (v.first.size() >= 4 && v.first[0] == w[0]) if (const int dd = distance(w, v.first, most); dd <= most && dd < least) least = dd, best = v.first;
    return best;
}
inline Wish understand(const std::string& text) {
    const Book& b = book();
    Wish w;
    std::string turned;  // "jeans (light blue)" is "light blue jeans"
    for (size_t a = 0; a < text.size();) {
        size_t e = text.find_first_of("\n,;", a); if (e == std::string::npos) e = text.size();
        const size_t p = text.find('(', a), q = text.find(')', a);
        turned += p < e && q < e && p < q ? text.substr(p + 1, q - p - 1) + " " + text.substr(a, p - a) + " " + text.substr(q + 1, e - q - 1) : text.substr(a, e - a);
        turned += '\n', a = e + 1;
    }
    Tokens t = split(turned, true), u;
    for (size_t i = 0; i < t.size(); ++i) {  // pairs that are one word here
        bool hit = false;
        for (size_t n = 4; n >= 2 && !hit; --n) if (i + n <= t.size()) { const std::string p = join(t, i, i + n); for (const Pair& q : kPairs) if (p == q.from) { u.push_back(q.to), i += n - 1, hit = true; break; } }
        if (!hit) u.push_back(t[i]);
    }
    bool no = false;
    std::vector<int> colors; std::vector<const Op*> ahead; Tokens nearWords;  // what stands before a garment belongs to it
    auto settle = [&](bool all) {  // ...and to the whole fit when no garment follows
        for (int c : colors) w.colors[c] += no ? -3.f : 1.f;
        if (all) for (const Op* o : ahead) {
            const float k = no ? -1.f : 1.f;
            if (o->kind == OP_STYLE) w.style[o->at] += o->much * k;
            else if (o->kind == OP_TAG) w.tags[o->at] += o->much * k;
            else if (o->kind == OP_COLOR) w.colors[o->at] += .8f * k;
            else if (o->kind == OP_WORD) w.words[o->word] += k;
            else if (o->kind == OP_NEED && !no) w.need[o->at] = true;
        }
        colors.clear(), ahead.clear(), nearWords.clear();
    };
    for (size_t i = 0; i < u.size(); ++i) {
        std::string x = u[i];
        if (x == "|" || x == "and" || x == "but" || x == "with") { settle(true); if (x != "and") no = false; continue; }
        if (x == "no" || x == "without" || x == "not" || x == "dont" || x == "never" || x == "minus") { settle(true), no = true; continue; }
        if (x == "jewelry" || x == "jewellery" || x == "jewels" || x == "accessories") {
            if (no) for (int s = S_neck; s <= S_grill; ++s) w.avoid[s] = true;
            else w.bling = true;
            for (int c : colors) if (c == C_gold || c == C_silver) w.metal = no ? -1 : c;
            colors.clear(), ahead.clear(), nearWords.clear(), w.known.push_back(x), no = false; continue;
        }
        if (x == "barefoot" || x == "shoeless") { w.avoid[S_shoes] = true, w.known.push_back(x); continue; }
        if (x == "shirtless" || x == "topless") { w.avoid[S_top] = w.avoid[S_shirt] = true, w.known.push_back(x); continue; }
        if ((x == "all" || x == "only" || x == "monochrome" || x == "head") && !no) { if (i + 1 < u.size() && b.colors.count(u[i + 1])) w.only = true; if (x != "monochrome") continue; w.only = true; continue; }
        if (b.filler.count(x)) continue;
        for (int pass = 0; pass < 2; ++pass) {
            const auto n = b.nouns.find(x), n2 = n == b.nouns.end() ? lookup(b.nouns, x) : n;
            if (n2 != b.nouns.end() && !b.vocab.count(x)) {
                Garment g{n2->second, colors, ahead, nearWords, "", no};
                const bool hair = isHair(Slot(n2->second->slots[0]));
                if (no) { for (int s : n2->second->slots) if (s >= 0) w.avoid[s] = true; }
                else if (hair) {
                    g.wrote = join(nearWords) + (nearWords.empty() ? "" : " ") + x;
                    if (!strcmp(n2->second->w, "hair") && !w.unknown.empty() && (w.unknown.back() == "long" || w.unknown.back() == "short")) if (const auto l = b.nouns.find(w.unknown.back() + "hair"); l != b.nouns.end()) g.noun = l->second, g.wrote = w.unknown.back() + " " + g.wrote, w.unknown.pop_back();  // "long pink hair"
                    if (g.noun->n || !g.colors.empty()) w.hair.push_back(g);
                } else {
                    g.wrote = join(nearWords, 0, size_t(-1)) + (nearWords.empty() ? "" : " ") + x;
                    w.garments.push_back(g);
                    for (const Op* o : ahead) if (o->kind == OP_STYLE) w.style[o->at] += o->much * .5f;
                }
                colors.clear(), ahead.clear(), nearWords.clear(), w.known.push_back(x);
                no = false;
                break;
            }
            const auto v = lookup(b.vocab, x);
            const auto c = b.colors.find(x);
            if (c != b.colors.end()) colors.push_back(c->second), nearWords.push_back(x), w.known.push_back(x);
            if (v != b.vocab.end()) { for (int k = 0; k < v->second->n; ++k) ahead.push_back(&kOps[v->second->at + k]); nearWords.push_back(x), w.known.push_back(x); break; }
            if (c != b.colors.end()) break;
            const auto f = b.word.find(x);  // not a style, but the clothes have it: "mermaid", "eris"
            if (f != b.word.end() && f->second.size() <= 220) { w.words[x] += no ? -2.f : 1.6f; nearWords.push_back(x), w.known.push_back(x); break; }
            std::string guess = pass ? "" : nearest(b.vocab, x);
            if (guess.empty() && !pass) guess = nearest(b.nouns, x);
            if (guess.empty() && !pass) guess = nearest(b.colors, x);
            if (guess.empty()) { if (x.size() > 1 && !isdigit((unsigned char)x[0])) w.unknown.push_back(x); break; }
            w.fixed.push_back("\"" + x + "\" as \"" + guess + "\"");
            x = guess;
        }
    }
    settle(true);
    return w;
}

inline std::string spoken(std::string s) {  // "denimjacket" was typed as "denim jacket"
    for (const Pair& p : kPairs) if (strchr(p.from, ' ') && strncmp(p.from, "p", 1)) if (const size_t at = s.find(p.to); at != std::string::npos && book().nouns.count(p.to) && (at == 0 || s[at - 1] == ' ') && at + strlen(p.to) == s.size()) { std::string from = p.from, flat = from; flat.erase(std::remove(flat.begin(), flat.end(), ' '), flat.end()); if (flat == p.to) return s.replace(at, strlen(p.to), from); }
    return s;
}

struct Maker {
    int who; Wish wish; Random r; const std::set<uint32_t>* tired;
    const std::set<uint32_t>* banned = nullptr;    // not these at all
    int dyed = -1;                                 // hairstyles with a color of their own: 1 only those, 0 none of them
    std::vector<std::pair<int, float>> styles;     // the strongest first
    std::vector<Worn> on;
    float tag[TAGS] = {}, color[COLORS + 2] = {};
    std::string dropped;                           // asked for, but something else is there already
    const Item* pair = nullptr;                    // the other half of a suit: same color

    Maker(int w, Wish x, uint64_t seed, const std::set<uint32_t>* t) : who(w), wish(std::move(x)), r(seed), tired(t) {}

    static bool neutral(int c) { return c == C_black || c == C_white || c == C_gray || c == C_beige || c == C_brown || c == C_navy || c < 0; }
    static bool busy(const Item& i) { return has(i, T_floral) || has(i, T_animal) || has(i, T_camo) || has(i, T_plaid) || has(i, T_loud) || (has(i, T_print) && !has(i, T_plain)) || has(i, T_stripe); }
    bool wearing(Slot s) const { for (const Worn& w : on) if (w.item->slot == s) return true; return false; }
    bool taken(Slot s) const { for (const Worn& w : on) if (place(w.item->slot) == place(s)) return true; return false; }

    static bool upper(Slot k) { return k == S_top || k == S_bra || k == S_shirt || k == S_sweat || k == S_hoodie || k == S_onepiece; }
    static bool lower(Slot k) { return place(k) == 1 || k == S_undies; }
    static bool whole(Slot k) { return k == S_dress || k == S_coverall; }
    bool clash(Slot k) const {  // a dress goes with no top, no pants and no second dress
        for (const Worn& w : on) if ((whole(k) && (whole(w.item->slot) || upper(w.item->slot) || lower(w.item->slot))) || (whole(w.item->slot) && (upper(k) || lower(k)))) return true;
        return false;
    }

    double taste(const Item& i) const {
        static const uint64_t kFoot = 1ull << T_heels | 1ull << T_boots | 1ull << T_sneakers | 1ull << T_sandals | 1ull << T_flats;
        double s = 0; int n = 0;
        for (int k = 0; k < TAGS; ++k) if (has(i, k)) { s += tag[k]; if (!(kFoot >> k & 1)) ++n; }
        s -= 0.12 * n;
        for (int c = 0; c < COLORS + 2; ++c) if (i.colors >> c & 1) s += color[c] * (c == i.main ? 1.3 : c >= COLORS ? 1 : .5);
        if (i.main < 0) s -= .3;
        return s;
    }
    double together(const Item& i) const {  // does it go with what is on already
        double s = 0; int loud = 0, accents = 0; bool shares = false;
        for (const Worn& w : on) {
            const Item& o = *w.item;
            loud += busy(o) && o.slot < S_shoes;
            if (*i.var && !strcmp(i.var, o.var) && i.slot < S_glasses) s += o.slot < S_shoes ? 1.0 : .4;
            if (!neutral(o.main)) { ++accents; if (i.main == o.main || (o.colors >> std::max(0, int(i.main)) & 1 && !neutral(i.main))) shares = true; }
            // the same maker and line: Eris Basics with Eris Basics
            const auto &a = book().maker[size_t(&i - kItems)], &b = book().maker[size_t(&o - kItems)];
            if (a.first >= 0 && a.first == b.first) s += .7 + (a.second == b.second ? .8 : 0);
        }
        const bool big = i.slot < S_glasses;
        if (shares) s += big ? 1.1 : .6;
        else if (neutral(i.main)) s += .5;
        else if (accents) s -= big ? 1.4 : .8;
        if (busy(i) && loud && i.slot < S_glasses) s -= 2.4 * loud * (tag[T_loud] > 2 ? .2 : 1);
        return s;
    }
    bool hatted() const { return wearing(S_hat) || wearing(S_helmet); }
    double shade(const Item& i) const {  // a hair color: by its style; the outfit's own colors count for little, and a loud one needs a reason
        double s = 0, c = 0;
        for (int k = 0; k < TAGS; ++k) if (has(i, k) && k != T_plain && k != T_loud) s += tag[k] * .7;
        for (int k = 0; k < COLORS + 2; ++k) if (i.colors >> k & 1) c += (wish.colors[k] > 0 ? wish.colors[k] : 0) * (k == i.main ? 1 : .4);
        return s + (has(i, T_plain) ? 1.2 : 0) + (wish.only ? std::min(1.6, c * .9) + (i.main >= 0 && wish.colors[i.main] > 0 && i.colors == 1u << i.main ? 4 : 0) : std::min(1.6, c * .9)) - (has(i, T_loud) ? std::max(.4, 2.6 - .8 * std::max(0.f, tag[T_loud])) : 0) - (who == MEN && (i.main == C_pink || i.main == C_purple) ? 1 : 0);
    }
    double words(const Item& i, const std::map<std::string, float>& m) const {
        if (m.empty()) return 0;
        double s = 0; const std::string& f = book().flat[size_t(&i - kItems)];
        for (const auto& w : m) if (f.find(" " + w.first) != std::string::npos) s += w.second;
        return s;
    }
    static bool never(const Item& i) { return i.cut & 1; }  // only when written by name
    const Item* pick(const std::vector<Slot>& slots, const Garment* g, bool must, std::string* note = nullptr) {  // must: something, however little it fits
        std::map<std::string, float> own;
        if (g) { for (int k = 0; k < g->noun->n; ++k) if (const Op& o = kOps[g->noun->at + k]; o.kind == OP_WORD) own[o.word] += 1; }
        struct C { const Item* i; double s; }; std::vector<C> all;
        for (const Item& i : kItems) {
            if (std::find(slots.begin(), slots.end(), i.slot) == slots.end() || !fits(i, who) || never(i) || (banned && banned->count(i.id))) continue;
            if (i.slot == S_hair && dyed >= 0 && dyed != int((i.cut & OWN_COLOR) != 0)) continue;
            const double liked = i.slot == S_haircolor ? shade(i) : taste(i);
            if (!must && liked < .05 && words(i, wish.words) <= 0) continue;
            double s = liked + (isHair(i.slot) ? 0 : together(i) + 7.0 * std::min(1.0, words(i, wish.words)));
            if (!isHair(i.slot) && words(i, wish.words) < 0) s -= 8;
            if (pair) s += !strcmp(pair->var, i.var) ? 7 : pair->main == i.main ? 5 : 0;
            if (g) {
                const double w = words(i, own);
                if (!own.empty() && w <= 0) s -= isHair(i.slot) ? 60 : 25;
                for (int k = 0; k < g->noun->n; ++k) { const Op& o = kOps[g->noun->at + k]; if (o.kind == OP_TAG && !has(i, o.at)) s -= 12; if (o.kind == OP_COLOR && !(i.colors >> o.at & 1)) s -= 1; }
                if (i.slot != S_hair) for (int c : g->colors) s += i.main == c ? 9 + (i.slot == S_haircolor && i.colors == 1u << c ? 4 : 0) : i.colors >> c & 1 ? 5.5 : -7;
                for (const Op* o : g->ops) {
                    if (o->kind == OP_TAG) s += has(i, o->at) ? 6 * (o->much > 0 ? 1 : -1) : 0;
                    if (o->kind == OP_STYLE) for (int k = 0; k < TAGS; ++k) if (has(i, k)) s += kStyles[o->at].tags[k] * o->much * .5;
                    if (o->kind == OP_WORD && words(i, {{o->word, 1.f}}) > 0) s += 6;
                }
                for (const std::string& w : g->words) if (words(i, {{w, 1.f}}) > 0) s += 4;
                s += (std::find(slots.begin(), slots.end(), i.slot) == slots.begin() ? .5 : 0);
            }
            if (i.slot == S_hair) s += (hatted() && (i.cut & UNDER_NO_HAT) ? -9 : 0) + (i.cut & OWN_COLOR ? -1.4 + .3 * std::max(0.f, tag[T_punk] + tag[T_loud]) - (g && !g->colors.empty() ? 9 : 0) : 0);
            if (isJewelry(i.slot) && wish.metal >= 0) s += i.colors >> wish.metal & 1 ? 6 : 0;
            if (wish.only && !isHair(i.slot)) { bool hit = false; for (int c = 0; c < COLORS; ++c) if (wish.colors[c] > 0) hit = hit || i.main == c; s += hit ? 5 : i.slot < S_glasses ? -8 : -3; }
            if (has(i, T_rude) && !(tag[T_rude] > 0) && !g) s -= 3;
            if (tired && tired->count(i.id)) s -= 4;
            all.push_back({&i, s});
        }
        if (all.empty()) return nullptr;
        // near the best, by chance: a different fit each time that's still a good one. Colors of one piece count as one.
        double top = -1e9; for (const C& c : all) top = std::max(top, c.s);
        const bool head = isHair(all[0].i->slot);  // more ways to wear hair that all suit
        const double loose = head ? ((g && !g->colors.empty()) || wish.only ? .7 : 1.5) : g ? .55 : .75, room = head ? 5 : 3.2;
        double sum = 0; std::vector<double> p;
        std::map<std::string, int> same; for (const C& c : all) if (c.s > top - room) ++same[c.i->name];
        for (const C& c : all) p.push_back(c.s > top - room ? std::exp((c.s - top) / loose) / std::sqrt(double(same[c.i->name])) : 0), sum += p.back();
        double x = r.unit() * sum;
        for (size_t k = 0; k < all.size(); ++k) if ((x -= p[k]) <= 0 && p[k] > 0) {
            if (g && note && !isHair(all[k].i->slot) && (all[k].s < -4 || (!g->colors.empty() && !(all[k].i->colors >> g->colors[0] & 1)))) *note = "closest to \"" + spoken(g->wrote) + "\"";
            return all[k].i;
        }
        return all.back().i;
    }
    static std::vector<Slot> slotsOf(const std::string& s) {
        std::vector<Slot> v; size_t a = 0;
        while (a <= s.size()) { size_t e = s.find('|', a); if (e == std::string::npos) e = s.size(); for (int k = 0; k < SLOTS; ++k) if (s.compare(a, e - a, kSlotNames[k]) == 0 && strlen(kSlotNames[k]) == e - a) v.push_back(Slot(k)); a = e + 1; }
        return v;
    }
    void add(const Item* i, std::string note = "") { if (i) on.push_back({i, std::move(note)}); }

    void weigh() {
        float most = 0, sum = 0;
        for (int k = 0; k < kStyleCount; ++k) if (wish.style[k] > 0) styles.push_back({k, wish.style[k]}), most = std::max(most, wish.style[k]);
        std::sort(styles.begin(), styles.end(), [](auto& a, auto& b) { return a.second > b.second; });
        if (styles.size() > 4) styles.resize(4);
        for (auto& s : styles) sum += s.second;
        for (auto& s : styles) {
            const float k = s.second / sum * (styles.size() > 1 ? 1.15f : 1.f);
            for (int t = 0; t < TAGS; ++t) { const float v = kStyles[s.first].tags[t]; tag[t] += v * k * (v < 0 && styles.size() > 1 ? .45f : 1.f); }  // what one of them minds may be just what the other is about
            for (int c = 0; c < COLORS + 2; ++c) color[c] += kStyles[s.first].colors[c] * k;
        }
        for (int k = 0; k < kStyleCount; ++k) if (wish.style[k] < 0) for (int t = 0; t < TAGS; ++t) tag[t] -= std::max(0.f, kStyles[k].tags[t]) * .8f;
        for (int t = 0; t < TAGS; ++t) tag[t] += wish.tags[t] * (wish.tellsStyle ? 1.4f : 3.f);
        for (int c = 0; c < COLORS + 2; ++c) color[c] += wish.colors[c] * (styles.size() > 1 || wish.tellsStyle ? 2.6f : 4.f);
    }
    // The outfit's plan: from one of its styles, by how much each weighs.
    std::string plan() {
        double x = r.unit() * .999; float sum = 0; for (auto& s : styles) sum += s.second * s.second;
        const Style* st = &kStyles[styles[0].first];
        for (auto& s : styles) { x -= s.second * s.second / sum; if (x <= 0) { st = &kStyles[s.first]; break; } }
        std::string all = who == WOMEN ? st->women : st->men;
        struct Row { double w; std::string s; }; std::vector<Row> rows; double total = 0;
        for (size_t a = 0; a < all.size();) {
            size_t e = all.find(';', a); if (e == std::string::npos) e = all.size();
            std::string l = all.substr(a, e - a); while (!l.empty() && l[0] == ' ') l.erase(0, 1);
            const size_t sp = l.find(' ');
            Row w{atof(l.c_str()), " " + l.substr(sp + 1) + " "};
            // plans that have no room for what was asked for don't count
            for (const Garment& g : wish.garments) {
                bool room = false; for (int s : g.noun->slots) if (s >= 0) room = room || w.s.find(std::string(kSlotNames[s])) != std::string::npos || s >= S_shoes || s == S_jacket || s == S_vest || s == S_shirt;
                if (!room) w.w *= .02;
            }
            for (int s = 0; s < S_shoes; ++s) if (wish.need[s] && w.s.find(kSlotNames[s]) == std::string::npos) w.w *= .02;
            for (int s = 0; s < SLOTS; ++s) if (wish.avoid[s] && w.s.find(" " + std::string(kSlotNames[s]) + " ") != std::string::npos) w.w *= s == S_shoes || s == S_hat || s == S_mask ? 1 : .05;
            total += w.w, rows.push_back(w), a = e + 1;
        }
        double y = r.unit() * total;
        for (const Row& w : rows) if ((y -= w.w) <= 0) return w.s;
        return rows.back().s;
    }
    void build() {
        weigh();
        const size_t fixed = on.size();
        // what was asked for by name first: everything else goes with it
        for (const Garment& g : wish.garments) {
            std::vector<Slot> s; for (int k : g.noun->slots) if (k >= 0) s.push_back(Slot(k));
            if (std::any_of(on.begin(), on.begin() + long(fixed), [&](const Worn& w) { return std::find(s.begin(), s.end(), w.item->slot) != s.end(); })) continue;  // that one stays as it is
            if (g.noun->both) { for (Slot k : s) if (!taken(k) && !clash(k)) { std::string n; const Item* i = pick({k}, &g, true, &n); add(i, n), pair = i; } pair = nullptr; continue; }
            std::vector<Slot> open; for (Slot k : s) if (!taken(k) && !(k == S_bra && wearing(S_top)) && !clash(k)) open.push_back(k);
            if (open.empty()) { dropped += (dropped.empty() ? "" : ", ") + spoken(g.wrote); continue; }
            std::string n; const Item* i = pick(open, &g, true, &n); add(i, n);
        }
        bool top = false, low = false;
        for (const Worn& w : on) top = top || upper(w.item->slot), low = low || lower(w.item->slot);
        const std::string p = plan();
        for (size_t a = 1; a < p.size();) {
            const size_t e = p.find(' ', a); const std::vector<Slot> s = slotsOf(p.substr(a, e - a)); a = e + 1;
            if (s.empty()) continue;
            std::vector<Slot> open;
            for (Slot k : s) {
                if (wish.avoid[k] || taken(k)) continue;
                if (clash(k)) continue;
                if (upper(k) && top && !(k == S_shirt && (wearing(S_top) || wearing(S_bra)) && !wearing(S_sweat) && !wearing(S_hoodie))) continue;
                if (k == S_undies && low) continue;
                open.push_back(k);
            }
            if (!open.empty()) add(pick(open, nullptr, true));
        }
        cover();
        std::vector<Slot> left;  // jewelry that didn't come up
        for (int k = S_shoes; k < S_hair; ++k) {  // the small things, sometimes
            float c = 0, sum = 0; for (auto& s : styles) c += kStyles[s.first].small[k] * s.second, sum += s.second;
            if (sum) c /= sum;
            if (wish.need[k]) c = 1;
            if (wish.bling && isJewelry(Slot(k)) && k != S_grill) c = c * 1.6f + .25f;
            const float roll = float(r.unit());
            if (k == S_shoes || wish.avoid[k] || taken(Slot(k))) continue;
            if (roll >= c) { if (isJewelry(Slot(k)) && c >= .3f && k != S_grill) left.push_back(Slot(k)); continue; }
            if (k == S_hat && (wearing(S_mask) || std::any_of(on.begin(), on.end(), [](const Worn& w) { return w.item->slot == S_hair && w.item->cut & UNDER_NO_HAT; }))) continue;
            if (k == S_grill && (wearing(S_mask) || wearing(S_helmet))) continue;
            add(pick({Slot(k)}, nullptr, wish.need[k]));
        }
        if (!left.empty() && std::none_of(on.begin(), on.end(), [](const Worn& w) { return isJewelry(w.item->slot); })) add(pick({left[r.next() % left.size()]}, nullptr, false));
        hairdo();
    }
    const Garment* hairAsked(Slot slot) const {  // the last one said counts
        const Garment* f = nullptr;
        for (const Garment& g : wish.hair) if (g.noun->slots[0] == slot && (slot == S_haircolor || g.noun->n)) f = &g;
        return f;
    }
    std::vector<int> hairColors() const { std::vector<int> c; for (const Garment& g : wish.hair) if (!g.colors.empty()) c = g.colors; return c; }
    const Item* hairStyle() {
        const Garment* g = hairAsked(S_hair);
        if (!hairColors().empty() || hairAsked(S_haircolor)) dyed = 0;  // it has to take the color
        return pick({S_hair}, g, true);
    }
    const Item* hairColor() {
        if (const Garment* g = hairAsked(S_haircolor)) return pick({S_haircolor}, g, true);
        const std::vector<int> c = hairColors();
        if (c.empty()) return pick({S_haircolor}, nullptr, true);
        Garment g{book().nouns.at("hair"), c, {}, {}, "", false};
        return pick({S_haircolor}, &g, true);
    }
    void hairdo() {  // last, so the clothes come out the same with it or without
        const Item *h = nullptr, *c = nullptr;
        for (const Worn& w : on) if (w.item->slot == S_hair) h = w.item; else if (w.item->slot == S_haircolor) c = w.item;
        if (!h && !wish.avoid[S_hair]) { if (c) dyed = 0; add(h = hairStyle()); }
        if (h && !c && !(h->cut & OWN_COLOR) && !wish.avoid[S_haircolor]) add(hairColor());
    }
    // Whether the game has it at all for this one: there's no dress for Jason.
    bool exists(const Garment& g) const {
        std::map<std::string, float> own; for (int k = 0; k < g.noun->n; ++k) if (const Op& o = kOps[g.noun->at + k]; o.kind == OP_WORD) own[o.word] = 1;
        for (const Item& i : kItems) {
            if (!fits(i, who) || never(i) || std::none_of(g.noun->slots, g.noun->slots + 3, [&](int s) { return s == i.slot; })) continue;
            bool ok = own.empty() || words(i, own) > 0;
            for (int k = 0; k < g.noun->n && ok; ++k) if (const Op& o = kOps[g.noun->at + k]; o.kind == OP_TAG && o.much > 0) ok = has(i, o.at);
            if (ok) return true;
        }
        return false;
    }
    // How well a finished fit came out; the best of a few goes on.
    double score() const {
        double s = 0, n = 0; bool main = false, some = false, asked = false;
        for (int c = 0; c < COLORS; ++c) asked = asked || wish.colors[c] >= 1;
        for (const Worn& w : on) {
            const Item& i = *w.item;
            if (i.slot < S_glasses) s += std::min(6.0, taste(i)), ++n;
            if (i.slot < S_shoes) for (int c = 0; c < COLORS; ++c) if (wish.colors[c] >= 1) main = main || i.main == c, some = some || i.colors >> c & 1;
            if (!w.note.empty()) s -= 3;
        }
        s = n ? s / n : -9;
        if (styles.size() > 1) for (size_t k = 0; k < 2; ++k) if (styles[k].second > styles[0].second * .45f) {  // "goth cowboy" needs a bit of both
            double most = 0; for (const Worn& w : on) { double v = 0; for (int t = 0; t < TAGS; ++t) if (has(*w.item, t)) v += kStyles[styles[k].first].tags[t]; most = std::max(most, v); }
            s += std::min(4.0, most);
        }
        if (asked) s += main ? 6 : some ? 2 : 0;
        for (int k = 0; k < TAGS; ++k) if (wish.tags[k] >= 1) for (const Worn& w : on) if (has(*w.item, k)) { s += 2; break; }
        for (const Garment& g : wish.garments) if (g.noun->both && on.size() > 1) s += !strcmp(on[0].item->var, on[1].item->var) ? 4 : on[0].item->main == on[1].item->main ? 3 : 0;
        for (const auto& k : wish.words) if (k.second > 0) for (const Worn& w : on) if (words(*w.item, {{k.first, 1.f}}) > 0) { s += 3; break; }
        return s;
    }
    // Nobody goes out half dressed because a word asked for just a hat.
    void cover() {
        const bool swim = wearing(S_undies) || (wearing(S_shorts) && std::any_of(on.begin(), on.end(), [](const Worn& w) { return has(*w.item, T_swim); }));
        bool up = false, low = false;
        for (const Worn& w : on) up = up || whole(w.item->slot) || upper(w.item->slot), low = low || whole(w.item->slot) || lower(w.item->slot);
        std::vector<Slot> legs; for (Slot k : {S_pants, S_shorts, S_skirt}) if (!wish.avoid[k] && (k != S_skirt || (who == WOMEN && wish.avoid[S_pants]))) legs.push_back(k);
        if (!low && !(wearing(S_onepiece) && tag[T_swim] > 1)) add(pick(legs.empty() ? std::vector<Slot>{S_pants, S_shorts} : legs, nullptr, true));
        if (!up && !(who == MEN && (swim || wish.avoid[S_top]))) add(pick({swim && who == WOMEN ? S_bra : S_top}, nullptr, true));
        if (!wearing(S_shoes) && !wish.avoid[S_shoes]) add(pick({S_shoes}, nullptr, true));
    }
};

inline std::string title(std::string s, size_t most = 34) {
    std::string o; bool sp = true;
    for (char c : s) { if ((unsigned char)c < 0x20 || c == '"' || c == '\\' || c == '<' || c == '>') c = ' '; if (c == ' ' && sp) continue; sp = c == ' '; o += c; }
    while (!o.empty() && o.back() == ' ') o.pop_back();
    if (o.size() > most) { o.resize(most); while (!o.empty() && ((unsigned char)o.back() & 0xC0) == 0x80) o.pop_back(); if (!o.empty() && (unsigned char)o.back() >= 0xC0) o.pop_back(); const size_t w = o.rfind(' '); if (w != std::string::npos && w > most / 2) o.resize(w); }
    if (!o.empty()) o[0] = char(toupper((unsigned char)o[0]));
    return o;
}
inline std::string counted(size_t n, const char* one, const char* more) { return std::to_string(n) + " " + (n == 1 ? one : more); }

// "&amp;" as a page's source has it, and "&amp;amp;" as it comes out of some places.
inline std::string plain(std::string s) {
    static const struct { const char* name; const char* is; } kNamed[] = {{"amp", "&"}, {"lt", "<"}, {"gt", ">"}, {"quot", "\""}, {"apos", "'"}, {"nbsp", " "}, {"rsquo", "'"}, {"lsquo", "'"}, {"eacute", "é"}, {"ndash", "-"}, {"mdash", "-"}, {"bull", "•"}, {"middot", "·"}};
    for (int pass = 0; pass < 3 && s.find('&') != std::string::npos; ++pass) {
        std::string o; bool any = false;
        for (size_t i = 0; i < s.size(); ++i) {
            const size_t e = s[i] == '&' ? s.find(';', i) : std::string::npos;
            if (e == std::string::npos || e - i > 9 || e - i < 3) { o += s[i]; continue; }
            const std::string n = s.substr(i + 1, e - i - 1); std::string is;
            if (n[0] == '#') { const long c = n[1] == 'x' || n[1] == 'X' ? strtol(n.c_str() + 2, nullptr, 16) : strtol(n.c_str() + 1, nullptr, 10); is = c >= 0x20 && c < 0x7F ? std::string(1, char(c)) : c == 0xE9 ? "é" : c > 0 ? " " : ""; }
            else for (const auto& k : kNamed) if (n == k.name) is = k.is;
            if (is.empty()) { o += s[i]; continue; }
            o += is, i = e, any = true;
        }
        s = o;
        if (!any) break;
    }
    return s;
}
// One name in a few words ("beachy with a cowboy hat") is part of a wish; written with its color, or among others, it's a list.
inline bool isList(const std::vector<Hit>& hits, size_t length) {
    size_t clothes = 0; for (const Hit& h : hits) clothes += clothing(h.item->slot);
    const bool list = clothes >= 2 || (clothes == 1 && (length > 14 || std::any_of(hits.begin(), hits.end(), [&](const Hit& h) { return clothing(h.item->slot) && h.written && length <= h.name->words.size() + book().var.at(h.item).size() + 3; })));
    if (list && clothes < 4 && length <= 14) {  // "denim jacket and baggy jeans": words that are also names, with nothing said about which
        size_t bare = 0; for (const Hit& h : hits) bare += !h.note.empty() && h.note.compare(0, 3, "you") != 0;
        if (bare == hits.size()) return false;
    }
    return list;
}
// Nothing but a web address (or a few): there's nothing in it to read, and this opens none.
inline bool isLink(const std::string& s) {
    size_t links = 0, words = 0;
    for (size_t a = 0; (a = s.find_first_not_of(" \t\r\n", a)) != std::string::npos;) {
        const size_t e = std::min(s.size(), s.find_first_of(" \t\r\n", a)); const std::string w = s.substr(a, e - a); a = e, ++words;
        links += w.find("://") != std::string::npos || w.compare(0, 4, "www.") == 0 || (w.find('/') != std::string::npos && w.find(".com/") != std::string::npos);
    }
    return links && words <= links + 2;
}

// What a wish comes to for one of the two: the style it means, what the game hasn't got for them, and how to say it.
struct Reading { Wish w; std::string guess, key, missing, hairSaid; bool named = false, said = false; };
inline Reading reading(Wish w, const std::string& text, int who, uint64_t seed, std::string key = "") {
    Reading o;
    o.named = !w.garments.empty(), o.said = w.any();
    float strongest = 0; for (float s : w.style) strongest = std::max(strongest, s);
    w.tellsStyle = strongest > 0;
    if (strongest <= 0) {  // no style in it: colors, a garment or nothing we know
        if (key.empty()) {
            const char* const kUsual[] = {"casual", "street", "minimal", "vintage", "club", "luxe", "boho", "skate"};
            Random r(seed + 77);
            uint64_t h = 1469598103934665603ull; for (char c : text) h = (h ^ (unsigned char)c) * 1099511628211ull;
            key = o.named || o.said ? (r.unit() < .6 ? "casual" : "street") : kUsual[(h + seed) % 8];
            bool dressy = w.tags[T_glam] > 0 || w.tags[T_sexy] > 0 || w.tags[T_formal] > 0 || w.tags[T_satin] > 0 || w.tags[T_lace] > 0 || w.tags[T_sparkle] > 0;
            for (const Garment& g : w.garments) for (int s : g.noun->slots) dressy = dressy || s == S_dress || !strcmp(g.noun->w, "heels") || !strcmp(g.noun->w, "heel") || !strcmp(g.noun->w, "corset") || !strcmp(g.noun->w, "blazer");
            for (const Garment& g : w.garments) if (g.noun->slots[0] == S_undies || !strcmp(g.noun->w, "bikini") || !strcmp(g.noun->w, "trunks") || !strcmp(g.noun->w, "swimsuit")) key = "pool"; else if (!strncmp(g.noun->w, "suit", 4) || !strncmp(g.noun->w, "tux", 3)) key = "formal"; else if (!strncmp(g.noun->w, "cowboy", 6)) key = "western"; else if (!strcmp(g.noun->w, "leggings") || !strcmp(g.noun->w, "tracksuit")) key = "gym";
            if (dressy && key == "casual") key = who == WOMEN ? "club" : "luxe";
            if (dressy && key == "street") key = "date";
        }
        for (int i = 0; i < kStyleCount; ++i) if (key == kStyles[i].key) w.style[i] = 1, o.guess = kStyles[i].label;
        o.key = key;
    }
    for (size_t k = 0; k < w.garments.size();) {  // its color still counts for the rest
        if (Maker(who, w, 1, nullptr).exists(w.garments[k])) { ++k; continue; }
        for (int c : w.garments[k].colors) w.colors[c] += 1;
        o.missing += (o.missing.empty() ? "" : ", ") + spoken(w.garments[k].noun->w), w.garments.erase(w.garments.begin() + long(k));
    }
    for (size_t k = 0; k < w.hair.size();) {
        if (!w.hair[k].noun->n || Maker(who, w, 1, nullptr).exists(w.hair[k])) { o.hairSaid += (o.hairSaid.empty() ? "" : ", ") + w.hair[k].wrote, ++k; continue; }
        o.missing += (o.missing.empty() ? "" : ", ") + spoken(w.hair[k].noun->w), w.hair.erase(w.hair.begin() + long(k));
    }
    o.w = std::move(w);
    return o;
}
inline void inOrder(std::vector<Worn>& on) { std::stable_sort(on.begin(), on.end(), [](const Worn& x, const Worn& y) { return x.item->slot < y.item->slot; }); }
// The best of a few goes. fixed: pieces that stay.
inline Maker best(int who, const Wish& w, uint64_t seed, const std::set<uint32_t>* tired, const std::vector<Worn>& fixed) {
    Maker m(who, w, seed, tired);
    m.on = fixed, m.build();
    for (uint64_t k = 1; k < 8; ++k) { Maker o(who, w, seed + k * 1000003, tired); o.on = fixed, o.build(); if (o.score() > m.score() + .4) m = std::move(o); }
    return m;
}
inline std::string stylesOf(const Maker& m) { std::string st; for (size_t i = 0; i < m.styles.size() && i < 3; ++i) if (i == 0 || m.styles[i].second > m.styles[0].second * .45f) st += (st.empty() ? "" : " + ") + std::string(kStyles[m.styles[i].first].label); return st; }

// The whole thing: text in, outfit out. seed: another number, another fit. tired: pieces of the last fits, to do something else.
inline Fit make(const std::string& given, int who, uint64_t seed, const std::set<uint32_t>* tired = nullptr) {
    const std::string text = plain(given);
    Fit f;
    std::vector<std::string> others;
    const std::vector<Hit> hits = read(text, who, &others);
    const size_t length = split(text).size();
    const std::string whose = who == WOMEN ? "Lucia" : "Jason", other = who == WOMEN ? "Jason" : "Lucia";
    if (isList(hits, length) || (hits.empty() && !others.empty() && (others.size() > 1 || text.find('(') != std::string::npos))) {
        f.pieces = true, f.name = "Pasted fit";
        std::set<uint32_t> seen; std::set<int> full_; size_t left = 0; std::string leftNames; std::vector<std::string> skipped;
        const Item *hair = nullptr, *hairColor = nullptr;
        for (const Hit& h : hits) {
            if (!seen.insert(h.item->id).second) continue;
            if (h.item->slot == S_hair) { if (!hair) hair = h.item, f.on.push_back({hair, h.note}); continue; }
            if (h.item->slot == S_haircolor) { hairColor = h.item; continue; }
            if (h.item->slot == S_other) { if (skipped.size() < 6) skipped.push_back(full(*h.item) + " (" + h.item->list + ")"); continue; }
            bool sameName = false; for (const Worn& w : f.on) sameName = sameName || (!strcmp(w.item->name, h.item->name) && !h.note.empty());
            if (sameName) continue;  // said again further down without its color
            // a dress and pants, two pairs of pants: the first one written goes on
            const bool whole = std::any_of(f.on.begin(), f.on.end(), [](const Worn& w) { return w.item->slot == S_dress || w.item->slot == S_coverall; });
            const int at = place(h.item->slot);
            if (full_.count(at) || (whole && (at == 1 || h.item->slot == S_undies))) { if (left++ < 3) leftNames += (leftNames.empty() ? "" : ", ") + full(*h.item); continue; }
            full_.insert(at);
            f.on.push_back({h.item, h.note});
        }
        // "Dark Brown" by itself is more likely the color of something else in there
        if (hairColor && !hair) { const Tokens t = split(text); if (std::none_of(t.begin(), t.end(), [](const std::string& w) { return w == "hair"; })) hairColor = nullptr; }
        if (hairColor) f.on.push_back({hairColor, ""});
        std::stable_sort(f.on.begin(), f.on.end(), [](const Worn& x, const Worn& y) { return isHair(x.item->slot) < isHair(y.item->slot); });
        const size_t named = f.on.size();
        f.about = named ? "Found " + counted(named, "piece", "pieces") + " in the text" : "Found nothing in the text that " + whose + " can wear";
        if (left) f.notes.push_back("Left out, since something is there already: " + leftNames + (left > 3 ? " and " + std::to_string(left - 3) + " more" : ""));
        if (!skipped.empty()) { std::string s; for (const std::string& k : skipped) s += (s.empty() ? "" : ", ") + k; f.notes.push_back("Not put on, pick it in the menu: " + s); }
        std::set<std::string> o(others.begin(), others.end()); std::string s; size_t k = 0;
        for (const std::string& x : o) if (k++ < 4) s += (s.empty() ? "" : ", ") + x;
        if (!o.empty()) f.notes.push_back("Only " + other + " can wear: " + s + (o.size() > 4 ? " and " + std::to_string(o.size() - 4) + " more" : ""));
        if (!named) return f.on.clear(), f;
        // what's missing for getting out of the door, said out loud
        Wish w; w.style[0] = 0; for (int i = 0; i < kStyleCount; ++i) if (!strcmp(kStyles[i].key, "minimal")) w.style[i] = 1;
        Maker m(who, w, seed, nullptr); m.on = f.on; m.weigh(); m.cover();
        std::string added; for (size_t i = named; i < m.on.size(); ++i) added += (added.empty() ? "" : ", ") + full(*m.on[i].item), f.on.push_back({m.on[i].item, "added"});
        if (!added.empty()) f.notes.push_back("Not in the text, added so " + whose + " is dressed: " + added);
        return f;
    }
    if (length > 60) return f.pieces = true, f.name = "Pasted fit", f.about = "No clothing names found in that text", f;
    const Reading o = reading(understand(text), text, who, seed);
    const Wish& w = o.w;
    const Maker m = best(who, w, seed, tired, {});
    f.on = m.on, f.key = o.key, inOrder(f.on);
    f.name = title(text);
    if (f.name.empty()) f.name = "Surprise fit";
    const bool blank = !o.guess.empty() && !o.named && !o.said;
    if (blank && !w.hair.empty()) f.about = "Built around: " + o.hairSaid;
    else if (blank) {
        f.about = "A guess: " + o.guess;
        if (!w.unknown.empty()) f.notes.push_back("I don't know " + ("\"" + join(w.unknown, 0, 3, "\" or \"") + "\"") + ", so this is a guess. Try words like beach, club, cowboy, rich or gym.");
        else f.notes.push_back("Nothing in there says a style, so this is a guess.");
    } else {
        f.about = "Read as a vibe: " + stylesOf(m);
        std::string g; for (const Garment& x : w.garments) g += (g.empty() ? "" : ", ") + spoken(x.wrote);
        if (!o.hairSaid.empty()) g += (g.empty() ? "" : ", ") + o.hairSaid;
        if (!g.empty()) f.about = o.guess.empty() ? f.about + ", with " + g : "Built around: " + g;
        else if (!o.guess.empty()) { std::string c; for (int i = 0; i < COLORS + 2; ++i) if (w.colors[i] > 0) c += (c.empty() ? "" : ", ") + std::string(kColorNames[i]); f.about = "Read as: " + (c.empty() ? join(w.known, 0, 4) : c) + ", " + o.guess; }
        if (!w.unknown.empty()) f.notes.push_back("Skipped a word I don't know: " + join(w.unknown, 0, 4, ", "));
    }
    if (!m.dropped.empty()) f.notes.push_back("Left out, there's no room for it with the rest: " + m.dropped);
    if (!o.missing.empty()) f.notes.push_back("The game has none of this for " + whose + ": " + o.missing);
    if (!w.fixed.empty()) { std::string s; for (size_t i = 0; i < w.fixed.size() && i < 3; ++i) s += (s.empty() ? "" : ", ") + w.fixed[i]; f.notes.push_back("Read " + s + "."); }
    if (who == WOMEN && w.avoid[S_top]) f.notes.push_back("Lucia keeps a top on.");
    return f;
}

// ---- Changing a fit that's there ----------------------------------------------------------------------------------------------
// What a change says: "no hat", "swap the shoes", "more gold", "all black", "make the hair pink", "more goth".
struct Order { Wish w; bool swap = false, verb = false, hair = false, hairColor = false; };  // hair: "change the hair"
inline Order order(const std::string& given) {
    static const struct { const char *from, *to; } kPhrases[] = {{" take off ", " no "}, {" get rid of ", " no "}, {" take away ", " no "}, {" switch out ", " swap "}, {" swap out ", " swap "}, {" something else for ", " swap "}, {" instead of ", " no "}};
    static const std::set<std::string> kNo = {"no", "without", "remove", "lose", "drop", "ditch", "delete", "less", "fewer", "not", "minus", "hide"}, kSwap = {"swap", "switch", "change", "replace", "different", "another", "other", "new", "reroll", "redo"},
                                       kMore = {"more", "add", "make", "give", "put", "turn", "keep"}, kEmpty = {"the", "a", "an", "it", "her", "his", "me", "my", "some", "for", "to", "into", "on", "please", "bit", "little", "way", "much", "of", "pair", "them", "this", "that", "too", "is", "be", "with", "instead", "one", "ones"};
    Order o; std::string t = " " + join(split(given, true)) + " ";
    for (const auto& p : kPhrases) for (size_t at; (at = t.find(p.from)) != std::string::npos;) t.replace(at, strlen(p.from), p.to), o.verb = true;
    Tokens said;
    for (std::string w : split(t, true)) {
        if (kNo.count(w)) o.verb = true, w = "no";
        else if (kSwap.count(w)) { o.verb = o.swap = true; continue; }
        else if (kMore.count(w)) { o.verb = true; continue; }
        else if (o.swap && !said.empty() && (w == "for" || w == "with" || w == "to" || w == "into")) { said.insert(said.begin(), "no"), said.push_back(","), o.swap = false; continue; }  // "swap the pants for shorts"
        else if (kEmpty.count(w)) continue;
        else if (w == "darker") o.verb = true, w = "black";
        else if (w == "lighter") o.verb = true, w = "white";
        else if (w.size() > 5 && w.compare(w.size() - 3, 3, "ier") == 0 && !book().vocab.count(w)) o.verb = true, w = w.substr(0, w.size() - 3) + "y";  // fancier
        said.push_back(w == "|" ? std::string(",") : w);
    }
    for (size_t a = 0; a < said.size();) {  // "the hair pink" is "pink hair"
        size_t e = a; while (e < said.size() && said[e] != "," && said[e] != "and") ++e;
        size_t n = a; while (n < e && (book().nouns.count(said[n]) || said[n] == "hair")) ++n;
        if (n > a && n < e && std::all_of(said.begin() + long(n), said.begin() + long(e), [](const std::string& w) { return book().colors.count(w) || w == "blonde" || w == "light" || w == "dark"; })) std::rotate(said.begin() + long(a), said.begin() + long(n), said.begin() + long(e));
        a = e + 1;
    }
    o.w = understand(join(said));
    for (const std::string& k : o.w.known) o.hair |= o.swap && k == "hair" && o.w.hair.empty(), o.hairColor |= o.swap && k == "haircolor" && o.w.hair.empty();
    return o;
}
inline bool general(const Wish& w) {  // about the whole fit, not a piece of it
    for (float x : w.style) if (x) return true;
    for (float x : w.tags) if (x) return true;
    return !w.words.empty() || w.only;
}
inline bool understood(const Wish& w) { return w.any() || w.bling || w.only || !w.garments.empty() || !w.hair.empty() || std::any_of(w.avoid, w.avoid + SLOTS, [](bool b) { return b; }); }
// The first wish and what was changed since, as one.
inline void merge(Wish& w, const Order& o) {
    const Wish& c = o.w;
    for (int k = 0; k < kStyleCount; ++k) w.style[k] += c.style[k] * 1.3f;
    for (int k = 0; k < TAGS; ++k) w.tags[k] += c.tags[k];
    if (c.only) for (int k = 0; k < COLORS + 2; ++k) w.colors[k] = std::min(0.f, w.colors[k]);
    for (int k = 0; k < COLORS + 2; ++k) w.colors[k] += c.colors[k];
    for (const auto& x : c.words) w.words[x.first] += x.second;
    w.only = c.only || (w.only && std::none_of(c.colors, c.colors + COLORS, [](float x) { return x > 0; }));
    w.bling |= c.bling; if (c.metal >= 0) w.metal = c.metal;
    for (int c1 : {C_gold, C_silver}) if (c.colors[c1] > 0) w.metal = c1;
    auto drop = [&](int slot) { w.garments.erase(std::remove_if(w.garments.begin(), w.garments.end(), [&](const Garment& g) { for (int s : g.noun->slots) if (s >= 0 && place(Slot(s)) == place(Slot(slot))) return true; return false; }), w.garments.end()); };
    for (int k = 0; k < SLOTS; ++k) if (c.avoid[k]) w.avoid[k] = true, w.need[k] = false, drop(k);
    for (const Garment& g : c.garments) {
        for (int k : g.noun->slots) if (k >= 0) w.avoid[k] = false;
        if (o.swap && g.colors.empty() && g.ops.empty() && g.words.empty() && !g.noun->n) continue;  // "swap the shoes" asks for no kind of shoe
        for (int k : g.noun->slots) if (k >= 0) drop(k);
        w.garments.push_back(g);
    }
    for (const Garment& g : c.hair) {
        const bool style = g.noun->slots[0] == S_hair && g.noun->n, color = g.noun->slots[0] == S_haircolor || !g.colors.empty();
        w.avoid[S_hair] = w.avoid[S_haircolor] = false;
        w.hair.erase(std::remove_if(w.hair.begin(), w.hair.end(), [&](Garment& x) { if (color) x.colors.clear(); return (style && x.noun->slots[0] == S_hair) || (color && x.noun->slots[0] == S_haircolor) || (!x.noun->n && x.colors.empty()); }), w.hair.end());
        w.hair.push_back(g);
    }
}
// A list of clothes has no words for its style: what its pieces are like says it.
inline Wish likeness(const Fit& f) {
    Wish w; double count[TAGS] = {}, n = 0;
    for (const Worn& p : f.on) if (p.item->slot < S_hair) { ++n; for (int t = 0; t < TAGS; ++t) count[t] += has(*p.item, t); }
    int most = 0; double top = -1e9;
    for (int k = 0; k < kStyleCount; ++k) { double v = 0, size = 0; for (int t = 0; t < TAGS; ++t) v += count[t] * kStyles[k].tags[t], size += std::max(0.f, kStyles[k].tags[t]); v /= 4 + size; if (v > top) top = v, most = k; }
    w.style[most] = 1;
    for (int t = 0; t < TAGS; ++t) if (n && count[t] / n >= .3) w.tags[t] = float(count[t] / n);
    return w;
}
struct Idea { std::string text; std::vector<std::string> changes; };  // what a fit on show was made from
inline Reading reading(const Fit& f, const Idea& i, int who, uint64_t seed) {
    Wish w = f.pieces ? likeness(f) : understand(plain(i.text));
    for (const std::string& c : i.changes) merge(w, order(c));
    return reading(std::move(w), i.text, who, seed, f.key);
}
inline std::vector<Worn> held(const Fit& f, const std::set<uint32_t>& locked) { std::vector<Worn> v; for (const Worn& w : f.on) if (locked.count(w.item->id)) v.push_back(w); return v; }
inline void dressed(Fit& f, const Maker& m) { f.on = m.on, inOrder(f.on), f.notes.clear(); if (!m.dropped.empty()) f.notes.push_back("Left out, there's no room for it with the rest: " + m.dropped); }
// Everything but the locked pieces, anew.
inline void again(Fit& f, const Idea& i, int who, uint64_t seed, const std::set<uint32_t>& locked, const std::set<uint32_t>* tired) {
    const Reading o = reading(f, i, who, seed);
    const std::string about = f.about; std::vector<std::string> notes = f.notes;
    dressed(f, best(who, o.w, seed, tired, held(f, locked)));
    f.key = o.key, f.about = about;
}
// Another piece for one row. seen: the ones it had. nullptr: there's no other.
inline const Item* another(const Fit& f, size_t row, const Idea& i, int who, uint64_t seed, const std::set<uint32_t>& seen) {
    const Reading o = reading(f, i, who, seed);
    const Item& was = *f.on[row].item;
    Maker m(who, o.w, seed, nullptr);
    for (size_t k = 0; k < f.on.size(); ++k) if (k != row) m.on.push_back(f.on[k]);
    m.weigh(), m.banned = &seen;
    if (was.slot == S_hair) return m.dyed = (was.cut & OWN_COLOR) != 0, m.pick({S_hair}, m.hairAsked(S_hair), true);
    if (was.slot == S_haircolor) return m.hairColor();
    const Garment* g = nullptr;
    for (const Garment& x : o.w.garments) for (int k : x.noun->slots) if (k == was.slot) g = &x;
    return m.pick({was.slot}, g, true);
}
// The change, done. true: something changed. It's said in about, and what it couldn't do in the notes.
inline bool change(Fit& f, Idea& i, const std::string& text, int who, uint64_t seed, const std::set<uint32_t>& locked, const std::set<uint32_t>* tired) {
    const Order o = order(text); const Wish& c = o.w;
    f.notes.clear();
    if (!understood(c) && !o.hair && !o.hairColor) { f.notes.push_back(c.unknown.empty() ? "Say what to change, like: no hat, red shoes, more gold." : "I don't know \"" + join(c.unknown, 0, 3, "\" or \"") + "\". Try things like: no hat, red shoes, more gold."); return false; }
    Idea now = i; now.changes.push_back(text);
    const Reading rd = reading(f, now, who, seed);
    const std::vector<Worn> before = f.on;
    Maker m(who, rd.w, seed, tired);
    std::set<uint32_t> old; for (const Worn& w : f.on) old.insert(w.item->id);
    if (general(c)) {
        std::vector<Worn> keep = held(f, locked);
        keep.erase(std::remove_if(keep.begin(), keep.end(), [&](const Worn& w) { return c.avoid[w.item->slot]; }), keep.end());
        m = best(who, rd.w, seed, tired, keep);
    } else {
        m.on = f.on, m.weigh(), m.banned = &old;
        auto off = [&](const auto& which) { m.on.erase(std::remove_if(m.on.begin(), m.on.end(), [&](const Worn& w) { return which(*w.item); }), m.on.end()); };
        static const Noun* const kPlain = [] { static Noun n[SLOTS]; for (int k = 0; k < SLOTS; ++k) n[k] = {"", {int8_t(k), -1, -1}, 0, 0, 0}; return n; }();
        auto recolor = [&](Slot slot, std::vector<int> want) { off([&](const Item& x) { return x.slot == slot; }); const Garment g{&kPlain[slot], std::move(want), {}, {}, "", false}; if (const Item* x = m.pick({slot}, &g, true)) m.add(x); };
        auto clear = [&](Slot k) { off([&](const Item& x) { return place(x.slot) == place(k) || (Maker::whole(k) && (Maker::whole(x.slot) || Maker::upper(x.slot) || Maker::lower(x.slot))) || (Maker::whole(x.slot) && (Maker::upper(k) || Maker::lower(k))); }); };  // room for it
        off([&](const Item& x) { return c.avoid[x.slot]; });
        for (const Garment& g : rd.w.garments) {
            if (std::none_of(c.garments.begin(), c.garments.end(), [&](const Garment& x) { return x.noun == g.noun && x.colors == g.colors; })) continue;
            std::vector<Slot> s; for (int k : g.noun->slots) if (k >= 0) s.push_back(Slot(k));
            const std::vector<Slot> all = s;
            if (!g.noun->both && s.size() > 1) for (Slot k : all) if (m.wearing(k)) { s = {k}; break; }  // "a red shirt" for the shirt that's on
            for (Slot k : s) clear(k);
            for (size_t k = 0; k < (g.noun->both ? s.size() : 1); ++k) { std::string n; if (const Item* x = m.pick(g.noun->both ? std::vector<Slot>{s[k]} : s, &g, true, &n)) m.add(x, n); }
        }
        if (o.swap) for (const Garment& g : c.garments) if (g.colors.empty() && g.ops.empty() && g.words.empty() && !g.noun->n) {
            int slot = -1; for (const Worn& w : before) for (int k : g.noun->slots) if (k == w.item->slot && slot < 0) slot = k;
            if (slot < 0) slot = g.noun->slots[0];  // none on: one comes on
            clear(Slot(slot));
            recolor(Slot(slot), {});
        }
        if (!c.hair.empty() || o.hair || o.hairColor) {
            const bool style = o.hair || std::any_of(c.hair.begin(), c.hair.end(), [](const Garment& g) { return g.noun->slots[0] == S_hair && g.noun->n; }), color = o.hair || o.hairColor || std::any_of(c.hair.begin(), c.hair.end(), [](const Garment& g) { return g.noun->slots[0] == S_haircolor || !g.colors.empty(); });
            off([&](const Item& x) { return (x.slot == S_hair && (style || (color && x.cut & OWN_COLOR))) || (x.slot == S_haircolor && color); });
        }
        for (int k = 0; k < COLORS; ++k) if (c.colors[k] > 0) {
            if (k == C_gold || k == C_silver) {
                int n = 0; for (const Worn& w : std::vector<Worn>(m.on)) if (isJewelry(w.item->slot) && !locked.count(w.item->id)) { if (!(w.item->colors >> k & 1)) recolor(w.item->slot, {k}); ++n; }
                for (Slot j : {S_neck, S_bracelet, S_ears, S_ring}) if (n < 3 && !m.wearing(j) && !rd.w.avoid[j]) recolor(j, {k}), ++n;
                continue;
            }
            std::vector<Slot> todo; for (const Worn& w : m.on) if (w.item->slot < S_glasses && w.item->slot != S_socks && !(w.item->colors >> k & 1) && !locked.count(w.item->id)) todo.push_back(w.item->slot);
            for (int n = 0; n < 2 && !todo.empty(); ++n) { const size_t at = m.r.next() % todo.size(); recolor(todo[at], {k}), todo.erase(todo.begin() + long(at)); }
        } else if (c.colors[k] < 0) {
            for (const Worn& w : std::vector<Worn>(m.on)) if (w.item->slot < S_hair && w.item->colors >> k & 1 && !locked.count(w.item->id)) recolor(w.item->slot, {});
        }
        if (c.bling) for (Slot j : {S_neck, S_ears, S_bracelet, S_ring}) if (!m.wearing(j)) { if (rd.w.metal >= 0) recolor(j, {rd.w.metal}); else if (const Item* x = m.pick({j}, nullptr, true)) m.add(x); }
        m.cover(), m.hairdo();
    }
    dressed(f, m);
    if (!rd.missing.empty()) for (const Garment& g : c.garments) if (rd.missing.find(spoken(g.noun->w)) != std::string::npos) { f.notes.push_back(std::string("The game has none of this for ") + (who == WOMEN ? "Lucia" : "Jason") + ": " + spoken(g.noun->w)); break; }
    if (!c.unknown.empty()) f.notes.push_back("Skipped a word I don't know: " + join(c.unknown, 0, 4, ", "));
    if (who == WOMEN && c.avoid[S_top]) f.notes.push_back("Lucia keeps a top on.");
    const bool other = before.size() != f.on.size() || !std::equal(before.begin(), before.end(), f.on.begin(), [](const Worn& x, const Worn& y) { return x.item == y.item; });
    if (!other) { if (f.notes.empty()) f.notes.push_back("That's how it is already."); if (!c.any() && c.garments.empty() && c.hair.empty()) i = now; return false; }  // "no hat" counts for the next ones too
    i = now, f.key = rd.key;
    f.about = "Changed: "; for (size_t k = i.changes.size() > 3 ? i.changes.size() - 3 : 0; k < i.changes.size(); ++k) f.about += (f.about.back() == ' ' ? "" : ", ") + i.changes[k];
    return true;
}

inline bool forTwo(const std::string& text) { for (const std::string& w : split(text)) for (const char* k : {"matching", "match", "couple", "couples", "duo", "both"}) if (w == k) return true; return false; }  // "matching beach fits"

// ---- A fit for the other one of the two, to go with this one -------------------------------------------------------------------
inline Fit mate(const Fit& f, const Idea& i, int who, uint64_t seed, const std::set<uint32_t>& locked, const std::set<uint32_t>* tired, const Fit* was = nullptr) {
    Reading o = reading(f, i, who, seed);
    if (f.pieces) o.w = likeness(f);
    std::map<int, double> color; double busy[TAGS] = {};
    static const int kLooks[] = {T_denim, T_leather, T_animal, T_floral, T_camo, T_plaid, T_stripe, T_sparkle, T_satin, T_linen};
    for (const Worn& w : f.on) if (w.item->slot < S_glasses && w.item->main >= 0) color[w.item->main] += Maker::neutral(w.item->main) ? .5 : 1.5;
    for (const Worn& w : f.on) if (w.item->slot < S_glasses) for (int t : kLooks) busy[t] += has(*w.item, t);
    for (const auto& c : color) if (o.w.colors[c.first] >= 0) o.w.colors[c.first] += float(std::min(1.5, c.second * .5));
    for (int t : kLooks) if (busy[t] && o.w.tags[t] >= 0) o.w.tags[t] += .5f;
    std::vector<std::pair<double, std::string>> why;
    auto match = [&](const Maker& m) {
        double s = 0; std::map<int, double> own;
        for (const Worn& w : m.on) if (w.item->slot < S_glasses) {
            if (w.item->main >= 0) own[w.item->main] += 1;
            for (const Worn& x : f.on) {
                if (*x.item->var && !strcmp(x.item->var, w.item->var)) s += 1.2;
                const auto &a = book().maker[size_t(w.item - kItems)], &b = book().maker[size_t(x.item - kItems)];
                if (a.first >= 0 && a.first == b.first) s += .5;
            }
        }
        for (const auto& c : color) if (own.count(c.first)) s += c.second * 1.6;
        for (const auto& c : own) if (!Maker::neutral(c.first) && !color.count(c.first)) s -= 1.6;
        for (int t : kLooks) if (busy[t]) for (const Worn& w : m.on) if (w.item->slot < S_glasses && has(*w.item, t)) { s += .8; break; }
        return s + m.score() * .5;
    };
    Maker top(who, o.w, seed, tired); double most = -1e9;
    for (uint64_t k = 0; k < 24; ++k) { Maker m(who, o.w, seed + k * 7919, tired); if (was) m.on = held(*was, locked); m.build(); if (const double s = match(m); s > most) most = s, top = std::move(m); }
    Fit g; g.on = top.on, g.key = o.key, g.name = f.name, g.pieces = false, inOrder(g.on);
    std::string shared; int n = 0;
    std::vector<std::pair<double, int>> c; for (const auto& x : color) c.push_back({x.second, x.first});
    std::sort(c.rbegin(), c.rend());
    for (const auto& x : c) if (n < 3 && std::any_of(g.on.begin(), g.on.end(), [&](const Worn& w) { return w.item->slot < S_glasses && w.item->main == x.second; })) shared += (n++ ? ", " : "") + std::string(kColorNames[x.second]);
    for (int t : kLooks) if (n < 3 && busy[t] && std::any_of(g.on.begin(), g.on.end(), [&](const Worn& w) { return w.item->slot < S_glasses && has(*w.item, t); })) shared += (n++ ? ", " : "") + std::string(kTagNames[t]);
    g.about = std::string("Goes with ") + (who == WOMEN ? "Jason" : "Lucia") + "'s" + (shared.empty() ? "" : ": " + shared);
    return g;
}

// ---- What the menu reads -------------------------------------------------------------------------------------------------------
// What's put on: with a switch off, the player's own stays. Hair stays by itself when the outfit has none; jewelry comes off with the clothes, so
// what's worn now goes into the outfit (own, as the game has it: piece and place).
struct Keep { bool hair = true, jewelry = true; std::vector<std::pair<uint32_t, uint32_t>> own; };
inline bool shown(Slot s, const Keep& k) { return isHair(s) ? k.hair : isJewelry(s) ? k.jewelry : true; }
inline const Item* itemOf(uint32_t id) { static const std::unordered_map<uint32_t, const Item*> m = [] { std::unordered_map<uint32_t, const Item*> x; for (const Item& i : kItems) x[i.id] = &i; return x; }(); const auto f = m.find(id); return f == m.end() ? nullptr : f->second; }
// A saved outfit of SolaceVI: clothes only, so makeup and tattoos stay. Each piece as =id:place, with its id alone before
// it, as the menu writes its own. Hair as hair:, and "hairset:" to say that the save has hair in it.
inline std::string outfit(const Fit& f, const Keep& k = {}) {
    std::string s = "only:clothes", exact, hair; char b[64];
    auto piece = [&](uint32_t id, uint32_t at) { snprintf(b, sizeof b, ",%08X", id), s += b, snprintf(b, sizeof b, ",=%08X:%08X", id, at), exact += b; };
    for (const Worn& w : f.on) {
        if (!shown(w.item->slot, k)) continue;
        if (clothing(w.item->slot)) piece(w.item->id, kPlaces[w.item->slot]);
        else snprintf(b, sizeof b, ",hair:%08X", w.item->id), hair += b, snprintf(b, sizeof b, ",hair:%08X:%08X", w.item->id, kPlaces[w.item->slot]), hair += b;
    }
    if (!k.jewelry) for (const auto& o : k.own) piece(o.first, o.second);
    return s + exact + hair + (hair.empty() ? "" : ",hairset:00000000:00000000");
}
inline std::string json(const Fit& f, int who, const std::string& shown, long long now, const Keep& k = {}) {
    auto q = [](const std::string& s) { std::string o; for (char c : s) { if (c == '"' || c == '\\') o += '\\'; if ((unsigned char)c >= 0x20) o += c; } return o; };
    return "{\n  \"type\": \"outfit\",\n  \"format\": 1,\n  \"name\": \"" + q(shown) + "\",\n  \"who\": \"" + (who == MEN ? "jason" : "lucia") + "\",\n  \"outfit\": \"" + outfit(f, k) + "\",\n  \"created\": " + std::to_string(now) + "\n}\n";
}
// The outfit as a code of SolaceVI's (OUTFIT1-), which its app takes: a 1, the outfit as JSON the way zlib packs it, and a sum over both, in letters.
inline std::string code(const Fit& f, int who, const std::string& name, const Keep& k = {}) {
    std::string n; for (char c : name) if (c != '"' && c != '\\' && (unsigned char)c >= 0x20) n += c;
    auto big = [](std::string& s, uint32_t v) { for (int i = 24; i >= 0; i -= 8) s += char(v >> i & 0xFF); };
    std::string out;
    for (int go = 0; go < 400; ++go) {  // one that chat apps leave alone: "_-", "__" and a last "_" get eaten there. "n" is passed over by everything that reads it
        const std::string j = "{" + (go ? "\"n\":" + std::to_string(go) + "," : std::string()) + "\"name\":\"" + n + "\",\"outfit\":\"" + outfit(f, k) + "\",\"who\":\"" + (who == MEN ? "jason" : "lucia") + "\"}";
        std::string b("\x01\x78\x01", 3);
        for (size_t a = 0; a < j.size(); a += 65535) { const size_t len = std::min<size_t>(65535, j.size() - a); b += char(a + len == j.size()), b += char(len & 0xFF), b += char(len >> 8), b += char(~len & 0xFF), b += char(~len >> 8 & 0xFF), b += j.substr(a, len); }
        uint32_t x = 1, y = 0; for (unsigned char c : j) x = (x + c) % 65521, y = (y + x) % 65521;
        big(b, y << 16 | x);
        uint32_t sum = ~0u; for (unsigned char c : b) { sum ^= c; for (int i = 0; i < 8; ++i) sum = sum >> 1 ^ (sum & 1 ? 0xEDB88320u : 0); }
        big(b, ~sum);
        static const char* const kLetters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        out.clear();
        for (size_t i = 0; i < b.size(); i += 3) {
            const uint32_t v = uint32_t((unsigned char)b[i]) << 16 | (i + 1 < b.size() ? uint32_t((unsigned char)b[i + 1]) << 8 : 0) | (i + 2 < b.size() ? uint32_t((unsigned char)b[i + 2]) : 0);
            for (int q = 0; q < 4 && (q < 2 || i + size_t(q) - 1 < b.size()); ++q) out += kLetters[v >> (18 - 6 * q) & 63];
        }
        if (out.find("_-") == std::string::npos && out.find("__") == std::string::npos && out.back() != '_') break;
    }
    return "OUTFIT1-" + out;
}
}  // namespace fit
