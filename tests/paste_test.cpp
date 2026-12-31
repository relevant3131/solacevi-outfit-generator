// How well pasted clothes are found: random outfits from the whole list, written out in several ways, read back.
#include "fit.h"
#include <chrono>
using namespace fit;
int main() {
    Random r(4242);
    std::map<std::string, std::pair<int,int>> tally; std::map<std::string,int> wrong; int bad = 0; std::string sample;
    auto typo = [&](std::string s) { for (int k = 0; k < 2; ++k) { size_t i = 1 + r.next() % (s.size() - 2); if (!isalpha((unsigned char)s[i]) || !isalpha((unsigned char)s[i-1])) continue; if (r.next() & 1) s.erase(i, 1); else std::swap(s[i], s[i-1]); } return s; };
    const char* const kinds[] = {"one a line", "commas", "all small letters", "no brackets", "cluttered page", "bullets", "a typing mistake", "a shop's list", "color on its own line", "all on one line", "a table"};
    auto t0 = std::chrono::steady_clock::now(); int reads = 0;
    for (int who = 1; who <= 2; ++who) for (int round = 0; round < 150; ++round) {
        std::vector<const Item*> o; std::set<int> places;
        while (o.size() < 6) { const Item& i = kItems[r.next() % kItemCount]; if (i.slot >= S_other || (isHair(i.slot) && (i.slot == S_haircolor || split(i.name).size() < 3 || o.size() < 3)) || !fits(i, who)) continue; const int p = place(i.slot);
            if ((i.slot == S_dress || i.slot == S_coverall) || !places.insert(p).second) continue;
            if (i.slot == S_undies && places.count(1)) continue;
            o.push_back(&i); }
        for (int k = 0; k < 11; ++k) {
            std::string t;
            for (size_t n = 0; n < o.size(); ++n) { std::string f = full(*o[n]);
                switch (k) {
                case 0: t += f + "\n"; break;
                case 1: t += (n ? ", " : "") + f; break;
                case 2: for (char& c : f) c = char(tolower((unsigned char)c)); t += f + "\n"; break;
                case 3: t += std::string(o[n]->name) + " " + o[n]->var + "\n"; break;
                case 4: t += (n ? "" : "Home Browse Upload Log in\nSearch fits\nTop fits this week\n1.2K likes 340 saves\nItems in this fit\n") + f + "\n$" + std::to_string(40 + r.next() % 900) + "\nBinco, Vice City\nView item\n" + (n + 1 == o.size() ? "Comments (12)\nthis is so clean\nwhere is the black jacket from\nMore fits you may like\nPrivacy Terms Contact\n" : ""); break;
                case 5: t += "• " + f + " - $" + std::to_string(20 + r.next() % 400) + "\n"; break;
                case 6: t += typo(f) + "\n"; break;
                case 7: { std::string h = f; for (size_t a = 0; (a = h.find('&', a)) != std::string::npos; a += 5) h.replace(a, 1, n % 2 ? "&amp;amp;" : "&amp;"); t += (n ? "" : "Everything in this look\nIn all $1,204\n\n") + h + "\n$" + std::to_string(20 + r.next() % 4000) + "\nGet it at\n" + (n % 3 == 1 ? "Added by\nsomebody_01\n\n\n" : "\n"); break; }
                case 8: t += std::string(o[n]->name) + "\n" + o[n]->var + "\n$" + std::to_string(20 + r.next() % 400) + "\n"; break;
                case 9: t += (n ? " " : "Shop the look Total$812 ") + f + " $" + std::to_string(20 + r.next() % 400) + " Get it at"; break;
                case 10: t += std::string(o[n]->name) + "\t" + o[n]->var + "\t$45\tBinco\r\n"; break; }
            }
            const Fit f = make(t, who, 1); ++reads;
            for (const Item* i : o) { ++tally[kinds[k]].second; bool hit = false; for (const Worn& w : f.on) hit = hit || full(*w.item) == full(*i);
                if (hit) ++tally[kinds[k]].first; else if (++wrong[std::string(kinds[k]) + ": " + full(*i)] == 1 && k != 6) ++bad; }
            // extra pieces nobody wrote
            for (const Worn& w : f.on) if (w.note != "added" && std::none_of(o.begin(), o.end(), [&](const Item* i) { return full(*i) == full(*w.item); })) ++wrong[std::string(kinds[k]) + " EXTRA: " + full(*w.item)];
        }
    }
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / reads;
    for (const char* k : kinds) printf("%-20s %d of %d  %.1f%%\n", k, tally[k].first, tally[k].second, 100.0 * tally[k].first / tally[k].second);
    printf("%.1f ms a text\n", ms); int n = 0; for (auto& w : wrong) if (w.first.find("mistake") == std::string::npos && n++ < 40) printf("  %s x%d\n", w.first.c_str(), w.second);
}
