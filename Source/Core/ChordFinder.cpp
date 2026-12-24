#include "ChordFinder.h"

#include <algorithm>
#include <cmath>
namespace nt
{
// Found by trying songs made for it, none of them the ones it's checked with (Kalibre's decision 0232).
struct Settings { double weight, stray, lowWeight, change, changeHalf, changeBeat, rare, outOfKey; };
// `weight`: how much a beat's sound counts against changing chord; `lowWeight`: and its bass.
// `stray`: the share of a stretch's sound each note outside its chord is expected to have.
// `change`: what a change of chord costs on the bar, in the middle of one, and on another beat.
// `rare`: how much more a less usual kind of chord has to explain. `outOfKey`: what a note outside the song's key costs a chord.
constexpr Settings written { 5.0, 0.06, 0.25, 0.5, 1.0, 3.2, 3.2, 0.7 }, recorded { 5.5, 0.15, 0.38, 0.5, 0.8, 2.3, 2.2, 0.8 };
constexpr int longest = 16;

bool BeatHeard::silent() const { double t = 0; for (double x : notes) t += x; return t <= 1e-9; }

const std::vector<Quality>& qualities()
{
    static const std::vector<Quality> all {
        { "", { 0, 4, 7 }, 0 }, { "m", { 0, 3, 7 }, 0 }, { "7", { 0, 4, 7, 10 }, 0.5 }, { "m7", { 0, 3, 7, 10 }, 0.5 }, { "maj7", { 0, 4, 7, 11 }, 0.5 },
        { "dim", { 0, 3, 6 }, 1.2 }, { "m7b5", { 0, 3, 6, 10 }, 1.0 }, { "dim7", { 0, 3, 6, 9 }, 1.2 }, { "aug", { 0, 4, 8 }, 1.6 },
        { "sus4", { 0, 5, 7 }, 1.4 }, { "sus2", { 0, 2, 7 }, 1.6 }, { "6", { 0, 4, 7, 9 }, 1.3 }, { "m6", { 0, 3, 7, 9 }, 1.5 },
        { "add9", { 0, 2, 4, 7 }, 1.4 }, { "9", { 0, 2, 4, 7, 10 }, 1.7 }, { "m9", { 0, 2, 3, 7, 10 }, 1.6 }, { "maj9", { 0, 2, 4, 7, 11 }, 1.6 }, { "7sus4", { 0, 5, 7, 10 }, 1.7 },
        { "5", { 0, 7 }, 2.2 } };
    return all;
}

namespace
{
// The log of each pitch class's share of the sound, for a chord on C; and of the bass's.
struct Shape { std::array<double, 12> notes {}, low {}; };
std::vector<Shape> shapesFor (double stray)
{
    {
        std::vector<Shape> out;
        for (auto& q : qualities())
        {
            Shape s;
            std::array<double, 12> n, l;
            n.fill (stray);
            l.fill (0.02);
            for (size_t i = 0; i < q.notes.size(); ++i)
            {
                const int iv = q.notes[i];
                n[(size_t) iv] = iv == 0 ? 1.15 : iv == 7 ? 0.95 : iv == 2 && q.notes.size() > 3 ? 0.7 : 1.0;
                l[(size_t) iv] = iv == 0 ? 1.0 : iv == 7 ? 0.22 : iv == 3 || iv == 4 ? 0.16 : 0.07;
            }
            double nt = 0, lt = 0;
            for (double x : n) nt += x;
            for (double x : l) lt += x;
            for (size_t i = 0; i < 12; ++i) { s.notes[i] = std::log (n[i] / nt); s.low[i] = std::log (l[i] / lt); }
            out.push_back (s);
        }
        return out;
    }
}
const std::vector<Shape>& shapes (FromWhat from)
{
    static const std::vector<Shape> notes = shapesFor (written.stray), sound = shapesFor (recorded.stray);
    return from == FromWhat::Notes ? notes : sound;
}

double changing (const BeatHeard& b, const Settings& with)
{
    if (b.beatInBar == 0) return with.change;
    return b.beatsInBar % 2 == 0 && b.beatInBar == b.beatsInBar / 2 ? with.changeHalf : with.changeBeat;
}

std::vector<FoundChord> best (const std::vector<BeatHeard>& beats, FromWhat from, const std::array<double, 12>* inKey)
{
    const auto& with = from == FromWhat::Notes ? written : recorded;
    const auto& shape = shapes (from);
    const int n = (int) beats.size(), nq = (int) qualities().size(), states = 12 * nq;
    // What a beat says for each chord; then a stretch's is the sum of its beats'.
    std::vector<double> says ((size_t) (n * states));
    for (int b = 0; b < n; ++b)
    {
        double nt = 0, lt = 0;
        for (size_t i = 0; i < 12; ++i) { nt += beats[(size_t) b].notes[i]; lt += beats[(size_t) b].low[i]; }
        if (nt <= 0) continue;
        // A beat with a lot going on counts for no more than one with a few long notes.
        const double nw = with.weight * std::min (1.0, nt / 1.5) / nt, lw = lt > 0 ? with.lowWeight * std::min (1.0, lt / 0.5) / lt : 0;
        for (int q = 0; q < nq; ++q)
            for (int r = 0; r < 12; ++r)
            {
                const auto& s = shape[(size_t) q];
                double x = 0;
                for (int pc = 0; pc < 12; ++pc)
                {
                    const auto part = (size_t) ((pc - r + 12) % 12);
                    x += nw * beats[(size_t) b].notes[(size_t) pc] * s.notes[part] + lw * beats[(size_t) b].low[(size_t) pc] * s.low[part];
                }
                says[(size_t) (b * states + q * 12 + r)] = x;
            }
    }
    std::vector<double> prior ((size_t) states);
    for (int q = 0; q < nq; ++q)
        for (int r = 0; r < 12; ++r)
        {
            double p = -with.rare * qualities()[(size_t) q].rarity;
            if (inKey) for (int iv : qualities()[(size_t) q].notes) p -= with.outOfKey * (1.0 - (*inKey)[(size_t) ((r + iv) % 12)]);
            prior[(size_t) (q * 12 + r)] = p;
        }
    // The best way to cut the song into stretches, a chord each (nothing: a silent one).
    std::vector<double> top ((size_t) n + 1, -1e18), sum ((size_t) states);
    std::vector<int> begins ((size_t) n + 1, 0), what ((size_t) n + 1, -1);
    top[0] = 0;
    for (int e = 1; e <= n; ++e)
    {
        if (beats[(size_t) e - 1].silent()) { top[(size_t) e] = top[(size_t) e - 1]; begins[(size_t) e] = e - 1; what[(size_t) e] = -1; }
        std::fill (sum.begin(), sum.end(), 0.0);
        for (int a = e - 1; a >= 0 && e - a <= longest; --a)
        {
            const double* s = &says[(size_t) (a * states)];
            for (int i = 0; i < states; ++i) sum[(size_t) i] += s[i];
            if (beats[(size_t) a].silent()) continue;   // a chord starts where something sounds
            int w = 0;
            double m = -1e18;
            for (int i = 0; i < states; ++i) if (const double v = sum[(size_t) i] + prior[(size_t) i]; v > m) { m = v; w = i; }
            const double v = top[(size_t) a] + m - changing (beats[(size_t) a], with);
            if (v > top[(size_t) e]) { top[(size_t) e] = v; begins[(size_t) e] = a; what[(size_t) e] = w; }
        }
    }
    std::vector<FoundChord> out;
    for (int e = n; e > 0; e = begins[(size_t) e])
        if (what[(size_t) e] >= 0) out.push_back ({ begins[(size_t) e], e, what[(size_t) e] % 12, what[(size_t) e] / 12 });
    std::reverse (out.begin(), out.end());
    std::vector<FoundChord> joined;
    for (auto& c : out)
        if (! joined.empty() && joined.back().to == c.from && joined.back().root == c.root && joined.back().quality == c.quality) joined.back().to = c.to;
        else joined.push_back (c);
    return joined;
}
}

std::vector<KeyFound> findKeys (const std::vector<BeatHeard>& beats, const std::vector<FoundChord>& chords)
{
    // Krumhansl and Kessler's, on the notes; and how each chord sits in the key.
    static constexpr std::array<double, 12> major { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 }, minor { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
    std::array<double, 12> all {};
    double total = 0;
    for (auto& b : beats) for (size_t i = 0; i < 12; ++i) { all[i] += b.notes[i]; total += b.notes[i]; }
    std::vector<KeyFound> out;
    if (total <= 0) return out;
    // A tune by itself makes no chords worth going by: the fewer notes to a beat, the more it's
    // judged as one, by the time on its home chord and where it starts and ends.
    double kinds = 0, sounding = 0;
    int firstNote = -1, lastNote = -1;
    for (auto& b : beats)
    {
        int here = 0, most = 0;
        for (int i = 0; i < 12; ++i) { here += b.notes[(size_t) i] > 0.1; if (b.notes[(size_t) i] > b.notes[(size_t) most]) most = i; }
        if (here == 0) continue;
        kinds += here;
        ++sounding;
        if (firstNote < 0) firstNote = most;
        lastNote = most;
    }
    const double tune = sounding > 0 ? std::clamp (2.5 - kinds / sounding, 0.0, 1.0) : 0;
    for (int t = 0; t < 12; ++t)
        for (int m = 0; m < 2; ++m)
        {
            const auto& p = m ? minor : major;
            double mx = 0, my = 0, xy = 0, xx = 0, yy = 0;
            for (size_t i = 0; i < 12; ++i) { mx += all[i] / 12; my += p[i] / 12; }
            for (int i = 0; i < 12; ++i) { const double x = all[(size_t) ((i + t) % 12)] - mx, y = p[(size_t) i] - my; xy += x * y; xx += x * x; yy += y * y; }
            const double like = xx > 0 ? xy / std::sqrt (xx * yy) : 0;
            double score = like;
            static constexpr std::array<bool, 12> inMajor { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 }, inMinor { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0 };
            const auto in = [&] (int pc) { const auto i = (size_t) ((pc - t + 24) % 12); return m ? (inMinor[i] ? 1.0 : i == 11 ? 0.6 : i == 9 ? 0.3 : 0.0) : inMajor[i] ? 1.0 : 0.0; };
            double outside = 0;
            for (int i = 0; i < 12; ++i) outside += all[(size_t) i] * (1 - in (i));
            score -= 3.0 * outside / total;
            // Chords: the key's own three for most, and a fifth falling to it.
            double fit = 0, time = 0, fall = 0;
            for (size_t i = 0; i < chords.size(); ++i)
            {
                const auto& c = chords[i];
                const double len = c.to - c.from;
                const auto& q = qualities()[(size_t) c.quality].notes;
                const bool min = std::find (q.begin(), q.end(), 3) != q.end(), dim = std::find (q.begin(), q.end(), 7) == q.end();
                const int d = (c.root - t + 12) % 12;
                const bool home = d == 0 && min == (m == 1) && ! dim;
                fit += len * (home ? 1.0 : d == 7 && ! dim && (! min || m) ? 0.6 : d == 5 && min == (m == 1) ? 0.5 : 0.0);
                time += len;
                if (home && i > 0 && chords[i - 1].root == (t + 7) % 12) fall += 1;
            }
            if (time > 0) score += 1.2 * fit / time + std::min (0.3, fall / (double) chords.size());
            if (! chords.empty())
            {
                const auto is = [&] (const FoundChord& c) { const auto& q = qualities()[(size_t) c.quality].notes; return c.root == t && (std::find (q.begin(), q.end(), 3) != q.end()) == (m == 1); };
                score += 0.15 * (is (chords.front()) + 2 * is (chords.back()));
            }
            if (tune > 0)
            {
                const auto at = [&] (int i) { return all[(size_t) ((t + i) % 12)]; };
                double out7 = 0;   // a minor key's raised seventh is its own
                for (int i = 0; i < 12; ++i) if (in (t + i) < 0.5) out7 += at (i);
                const double asTune = like - out7 / total + 0.6 * (at (0) + at (m ? 3 : 4) + at (7)) / total + (lastNote == t ? 0.2 : 0) + (firstNote == t ? 0.05 : 0);
                score = score * (1 - tune) + asTune * tune;
            }
            out.push_back ({ t, m == 1, score });
        }
    std::stable_sort (out.begin(), out.end(), [] (const KeyFound& a, const KeyFound& b) { return a.score > b.score; });
    return out;
}

std::vector<FoundChord> findChords (const std::vector<BeatHeard>& beats, FromWhat from)
{
    if (beats.empty()) return {};
    auto first = best (beats, from, nullptr);
    const auto keys = findKeys (beats, first);
    if (keys.empty()) return first;
    static constexpr std::array<bool, 12> inMajor { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 }, inMinor { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 1 };
    std::array<double, 12> in {};
    double inside = 0, total = 0;
    for (int i = 0; i < 12; ++i) in[(size_t) ((i + keys[0].tonic) % 12)] = (keys[0].minor ? inMinor : inMajor)[(size_t) i];
    for (auto& b : beats) for (size_t i = 0; i < 12; ++i) { total += b.notes[i]; inside += b.notes[i] * in[i]; }
    // Music that isn't in a key isn't pulled into one.
    if (inside < 0.88 * total) return first;
    return best (beats, from, &in);
}
}
