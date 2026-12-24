#include "Detect.h"

#include "ChordFinder.h"
#include "Instruments.h"
#include "ScaleModel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <utility>

namespace nt
{

std::vector<TimedPitch> collectPitches (const Score& score, Tick from, Tick to,
                                        const std::vector<uint32_t>& onlyParts)
{
    std::vector<TimedPitch> out;
    for (const auto& part : score.parts)
    {
        if (! onlyParts.empty() && std::find (onlyParts.begin(), onlyParts.end(), part.id) == onlyParts.end())
            continue;
        if (instrumentById (part.instrument).drums) continue;
        for (const auto& n : part.notes)
            if (n.end() > from && n.start < to)
                out.push_back ({ n.pitch, n.start, n.length });
    }
    std::sort (out.begin(), out.end(), [] (const TimedPitch& a, const TimedPitch& b)
    {
        if (a.start != b.start) return a.start < b.start;
        return a.pitch < b.pitch;
    });
    return out;
}

//==============================================================================
// Each beat's notes, for ChordFinder: Kalibre's (its Harmony.cpp).

namespace
{
size_t pcIndex (int pc) { return static_cast<size_t> (((pc % 12) + 12) % 12); }

struct Beat { Tick a, b; int inBar, ofBar; };

// How much each note tells of the harmony. The tune tells least: the highest thing sounding,
// struck by itself or well above what's struck with it. A short note off the beat tells more
// than its length: that's where a broken chord's other notes are, a strum's and a comp's.
std::vector<double> says (const std::vector<TimedPitch>& notes)
{
    constexpr Tick together = PPQ / 16;
    constexpr double offBeat = 2.6;
    std::vector<double> out (notes.size(), 1.0);
    Tick longest = 0;
    for (auto& n : notes) longest = std::max (longest, n.length);
    for (size_t i = 0; i < notes.size(); ++i)
    {
        const auto& n = notes[i];
        if (n.length < PPQ * 3 / 5 && (n.start + PPQ / 16) % PPQ > PPQ / 5) out[i] = offBeat;
        if (n.pitch < 60) continue;
        const Tick end = n.start + n.length;
        Tick covered = 0;
        bool under = false, ofChord = false;
        int with = 0;
        const auto look = [&] (const TimedPitch& o)
        {
            const Tick shared = std::min (end, o.start + o.length) - std::max (n.start, o.start);
            if (shared <= PPQ / 50) return;
            if (o.pitch > n.pitch) { covered += shared; return; }
            under = true;
            const int apart = n.pitch - o.pitch;
            if (std::abs (o.start - n.start) >= together) return;
            // Close above another, or the top of a chord of three or more struck and let go together.
            if (apart <= 3 || (apart <= 16 && std::abs (o.start + o.length - end) < together && ++with >= 2)) ofChord = true;
        };
        for (size_t j = i + 1; j < notes.size() && notes[j].start < end; ++j) look (notes[j]);
        for (size_t j = i; j-- > 0 && notes[j].start + longest > n.start;) look (notes[j]);
        if (under && ! ofChord && covered * 5 < n.length) out[i] *= 0.15;
    }
    return out;
}

std::vector<double> asLong (std::vector<double> tells)
{
    for (auto& t : tells) t = std::min (1.0, t);
    return tells;
}

void add (std::vector<BeatHeard>& heard, const std::vector<Beat>& beats, const std::vector<TimedPitch>& notes, const std::vector<double>& tells)
{
    // Which beat a note is in: they're in order.
    const auto firstAt = [&] (Tick t) { return (size_t) (std::partition_point (beats.begin(), beats.end(), [t] (const Beat& b) { return b.b <= t; }) - beats.begin()); };
    std::vector<int> lowest (beats.size(), 200);
    const auto each = [&] (const TimedPitch& n, auto&& f)
    {
        for (size_t b = firstAt (n.start); b < beats.size() && beats[b].a < n.start + n.length; ++b)
            f (b, (double) (std::min (beats[b].b, n.start + n.length) - std::max (beats[b].a, n.start)) / (double) (beats[b].b - beats[b].a));
    };
    for (auto& n : notes) each (n, [&] (size_t b, double much) { if (much > 0.1) lowest[b] = std::min (lowest[b], n.pitch); });
    for (size_t i = 0; i < notes.size(); ++i)
        each (notes[i], [&] (size_t b, double much)
        {
            const double w = much * tells[i];
            heard[b].notes[pcIndex (notes[i].pitch)] += w;
            if (notes[i].pitch < 60 && notes[i].pitch < lowest[b] + 3) heard[b].low[pcIndex (notes[i].pitch)] += w;
        });
}

} // namespace

//==============================================================================
// Keys: ChordFinder's, from the notes and the chords they make.

namespace
{
// How a key on each pitch class is conventionally written.
const std::array<const char*, 12> majorRoot { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
const std::array<const char*, 12> minorRoot { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "G#", "A", "Bb", "B" };

// Noterator's own: the written key settles a near tie (detectKeys).
constexpr double signatureBonus = 0.12;

int rootIndexOf (const char* name)
{
    for (size_t i = 0; i < scaleview::roots.size(); ++i)
        if (std::string (scaleview::roots[i].name) == name) return static_cast<int> (i);
    return 0;
}

} // namespace

// What the music starts and ends on, ChordFinder counts itself.
std::vector<KeyCandidate> rankKeys (const std::vector<TimedPitch>& notes, int /*firstPc*/, int /*lastPc*/)
{
    std::vector<KeyCandidate> ranked;
    if (notes.empty()) return ranked;
    Tick first = std::numeric_limits<Tick>::max(), last = 0;
    for (const auto& n : notes) { first = std::min (first, n.start); last = std::max (last, n.start + n.length); }
    first -= first % (PPQ * 4);
    std::vector<Beat> beats;
    for (Tick t = first; t < last; t += PPQ) beats.push_back ({ t, t + PPQ, static_cast<int> (((t - first) / PPQ) % 4), 4 });
    std::vector<BeatHeard> heard (beats.size());
    for (size_t b = 0; b < beats.size(); ++b) heard[b].beatInBar = beats[b].inBar;
    auto inOrder = notes;
    std::sort (inOrder.begin(), inOrder.end(), [] (const TimedPitch& a, const TimedPitch& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    auto forKey = heard;
    const auto tells = says (inOrder);
    add (heard, beats, inOrder, tells);
    add (forKey, beats, inOrder, asLong (tells));
    for (const auto& k : findKeys (forKey, findChords (heard)))
    {
        KeyCandidate c;
        c.root = rootIndexOf ((k.minor ? minorRoot : majorRoot)[static_cast<size_t> (k.tonic)]);
        c.scale = k.minor ? 1 : 0;
        c.score = k.score;
        ranked.push_back (c);
    }
    std::stable_sort (ranked.begin(), ranked.end(), [] (const KeyCandidate& a, const KeyCandidate& b)
    {
        if (a.score != b.score) return a.score > b.score;
        if (a.root != b.root) return a.root < b.root;
        return a.scale < b.scale;
    });
    return ranked;
}

namespace
{
// The lowest note of the first and the last moments: what a piece starts and
// ends on in the bass, which is how a musician settles relative keys.
std::pair<int, int> firstAndLastBass (const std::vector<TimedPitch>& notes)
{
    if (notes.empty()) return { -1, -1 };
    const Tick first = notes.front().start;
    Tick last = 0;
    for (const auto& n : notes) last = std::max (last, n.start);
    int lo = 200, loLast = 200;
    for (const auto& n : notes)
    {
        if (n.start == first) lo = std::min (lo, n.pitch);
        if (n.start == last) loLast = std::min (loLast, n.pitch);
    }
    return { lo % 12, loLast % 12 };
}

std::string labelFor (int root, int scale)
{
    return std::string (scaleview::roots[static_cast<size_t> (root)].name) + " "
         + (scale == 0 ? "major" : "minor");
}
} // namespace

std::vector<KeySpan> detectKeys (const Score& score, bool leanOnSignature)
{
    std::vector<KeySpan> spans;
    const auto all = collectPitches (score, 0, score.endTick());
    if (all.empty()) return spans;

    const auto [firstPc, lastPc] = firstAndLastBass (all);
    auto ranking = rankKeys (all, firstPc, lastPc);
    if (leanOnSignature)
    {
        // The signature's own key, read as major or minor the way ranking
        // names them.
        const auto& k = score.keys.front();
        const int sigPc = scaleview::roots[static_cast<size_t> (k.root)].pitchClass();
        const std::string scaleName = scaleview::scales[static_cast<size_t> (k.scale)].name;
        const int mode = (scaleName.find ("Minor") != std::string::npos || scaleName == "Aeolian") ? 1 : 0;
        for (auto& c : ranking)
            if (c.scale == mode && scaleview::roots[static_cast<size_t> (c.root)].pitchClass() == sigPc) c.score += signatureBonus;
        std::stable_sort (ranking.begin(), ranking.end(), [] (const KeyCandidate& a, const KeyCandidate& b) { return a.score > b.score; });
    }
    const auto global = ranking.front();

    // Bar by bar, a window of eight bars around it. A bar goes to another key
    // only when that key fits its window clearly better than the piece's own
    // key does there.
    const int bars = score.bars;
    std::vector<KeyCandidate> perBar (static_cast<size_t> (bars), global);
    if (bars > 8)
    {
        for (int b = 0; b < bars; ++b)
        {
            const int from = std::max (0, b - 3), to = std::min (bars, b + 5);
            const auto window = collectPitches (score, score.barStart (from), score.barStart (to));
            if (window.size() < 6) continue;
            const auto ranked = rankKeys (window, -1, -1);
            double globalHere = 0;
            for (const auto& c : ranked)
                if (c.root == global.root && c.scale == global.scale) globalHere = c.score;
            if (ranked.front().score - globalHere > 0.15)
                perBar[static_cast<size_t> (b)] = ranked.front();
        }
        // A change has to last four bars or it was colour, not a new key.
        size_t i = 0;
        while (i < perBar.size())
        {
            size_t j = i;
            while (j < perBar.size() && perBar[j].root == perBar[i].root && perBar[j].scale == perBar[i].scale) ++j;
            if (j - i < 4 && ! (perBar[i].root == global.root && perBar[i].scale == global.scale))
                for (size_t k = i; k < j; ++k) perBar[k] = global;
            i = j;
        }
    }

    for (int b = 0; b < bars; ++b)
    {
        const auto& c = perBar[static_cast<size_t> (b)];
        if (! spans.empty() && spans.back().root == c.root && spans.back().scale == c.scale)
        {
            spans.back().end = score.barStart (b + 1);
            continue;
        }
        KeySpan s;
        s.start = score.barStart (b);
        s.end = score.barStart (b + 1);
        s.root = c.root;
        s.scale = c.scale;
        s.label = labelFor (c.root, c.scale);
        spans.push_back (s);
    }
    return spans;
}

//==============================================================================
// Chords

namespace
{
// A chord's name from the pitches that make it. The finder's root is kept where the same notes have two names (C6, Am7).
std::string nameOf (const std::vector<int>& pitches, int root, const std::vector<int>& chord, int keyRoot, int keyScale)
{
    const auto asPlayed = nameSounding (pitches, keyRoot, keyScale);
    std::vector<int> plain;
    for (int iv : chord) plain.push_back (48 + root + iv);
    const auto rooted = nameSounding (plain, keyRoot, keyScale);
    const auto letterOf = [] (const std::string& n) { size_t e = n.empty() ? 0 : 1; while (e < n.size() && (n[e] == '#' || n[e] == 'b')) ++e; return n.substr (0, e); };
    if (asPlayed.empty() || rooted.empty() || letterOf (asPlayed) == letterOf (rooted)) return asPlayed;
    // Only for the very same notes: more of them is another chord, and named as it's played.
    std::array<bool, 12> a {}, b {};
    for (int x : pitches) a[pcIndex (x)] = true;
    for (int x : plain) b[pcIndex (x)] = true;
    if (a != b) return asPlayed;
    const int bass = *std::min_element (pitches.begin(), pitches.end());
    // C E G A over C is a C6, not an A minor seventh turned over.
    if (chord == std::vector<int> { 0, 3, 7, 10 } && pcIndex (bass) == pcIndex (root + 3)) return asPlayed;
    return pcIndex (bass) == pcIndex (root) ? rooted
         : rooted + "/" + scaleview::chordNoteName (static_cast<int> (pcIndex (bass)), scaleview::buildKey (keyRoot, keyScale));
}
} // namespace

std::string nameSounding (const std::vector<int>& pitches, int keyRoot, int keyScale)
{
    if (pitches.empty()) return {};
    const auto key = scaleview::buildKey (keyRoot, keyScale);
    std::vector<int> held (pitches);
    std::sort (held.begin(), held.end());
    held.erase (std::unique (held.begin(), held.end()), held.end());
    return scaleview::chordName (held, key);
}

std::string nameFromRoot (const std::vector<int>& pitches, int root, int keyRoot, int keyScale)
{
    if (pitches.empty()) return {};
    std::array<bool, 12> classes {};
    std::array<int, 12> voices {};
    for (int p : pitches) { classes[pcIndex (p)] = true; ++voices[pcIndex (p)]; }
    const size_t r = pcIndex (root);
    if (! classes[r]) return nameSounding (pitches, keyRoot, keyScale);
    const auto key = scaleview::buildKey (keyRoot, keyScale);
    const int bass = static_cast<int> (pcIndex (*std::min_element (pitches.begin(), pitches.end())));
    std::array<bool, 12> has {};
    int count = 0;
    for (size_t pc = 0; pc < 12; ++pc)
        if (classes[pc]) { has[(pc + 12 - r) % 12] = true; ++count; }
    std::string quality;
    if (count == 1) return scaleview::chordNoteName (static_cast<int> (r), key);
    // Two notes, as ScaleView names them: a fifth, or a third with its fifth
    // said to be missing; any other interval as ScaleView reads it from there.
    if (count == 2 && has[7]) quality = "5";
    else if (count == 2 && has[4]) quality = "maj(no5)";
    else if (count == 2 && has[3]) quality = "min(no5)";
    else quality = scaleview::analyse (has, static_cast<int> (r), bass).name;
    std::string name = scaleview::chordNoteName (static_cast<int> (r), key) + quality;
    if (! scaleview::readAsRootPosition (static_cast<int> (r), bass, voices, key))
        name += "/" + scaleview::chordNoteName (bass, key);
    return name;
}

std::vector<ChordSpan> detectChords (const Score& score, Tick from, Tick to,
                                     const std::vector<uint32_t>& onlyParts)
{
    std::vector<ChordSpan> out;
    from = std::max<Tick> (0, from);
    to = std::min (to, score.endTick());
    if (to <= from) return out;
    const auto notes = collectPitches (score, from, to, onlyParts);
    if (notes.empty()) return out;

    std::vector<Beat> beats;
    for (int bar = score.barAt (from); bar < score.bars && score.barStart (bar) < to; ++bar)
    {
        const auto& m = score.meterAtBar (bar);
        const Tick start = score.barStart (bar), beat = m.beatTicks();
        const int count = static_cast<int> (m.barTicks() / beat);
        for (int i = 0; i < count; ++i)
            if (const Tick t = start + i * beat; t + beat > from && t < to) beats.push_back ({ std::max (t, from), std::min (t + beat, to), i, count });
    }
    if (beats.empty()) return out;
    std::vector<BeatHeard> heard (beats.size());
    for (size_t b = 0; b < beats.size(); ++b) { heard[b].beatInBar = beats[b].inBar; heard[b].beatsInBar = beats[b].ofBar; }
    const auto tells = says (notes);
    add (heard, beats, notes, tells);

    for (const auto& f : findChords (heard))
    {
        const auto& chord = qualities()[static_cast<size_t> (f.quality)].notes;
        std::array<bool, 12> member {};
        for (int iv : chord) member[pcIndex (f.root + iv)] = true;
        ChordSpan span;
        span.start = beats[static_cast<size_t> (f.from)].a;
        span.end = beats[static_cast<size_t> (f.to) - 1].b;

        // The notes that make it: the chord's own, and others that sound through most of it.
        std::array<double, 12> much {}, low {};
        for (int b = f.from; b < f.to; ++b)
            for (size_t pc = 0; pc < 12; ++pc) low[pc] += heard[static_cast<size_t> (b)].low[pc];
        const double beat = static_cast<double> (std::max<Tick> (1, beats[static_cast<size_t> (f.from)].b - beats[static_cast<size_t> (f.from)].a));
        std::array<int, 12> lowestOf;
        lowestOf.fill (200);
        double sounding = 0;
        int together = 0, most = 0;
        std::vector<std::pair<Tick, int>> edges;
        for (size_t i = 0; i < notes.size() && notes[i].start < span.end; ++i)
        {
            const auto& n = notes[i];
            const Tick a = std::max (span.start, n.start), b = std::min (span.end, n.start + n.length);
            if (b <= a) continue;
            lowestOf[pcIndex (n.pitch)] = std::min (lowestOf[pcIndex (n.pitch)], n.pitch);
            much[pcIndex (n.pitch)] += static_cast<double> (b - a) / beat * std::min (1.0, tells[i]);
            edges.push_back ({ a, 1 });
            edges.push_back ({ b, -1 });
        }
        std::sort (edges.begin(), edges.end());   // one ending where another starts isn't with it
        Tick since = span.start;
        for (const auto& e : edges)
        {
            if (together > 0) sounding += static_cast<double> (e.first - since);
            since = e.first;
            together += e.second;
            most = std::max (most, together);
        }
        const double beatsSounding = sounding / beat;
        for (size_t pc = 0; pc < 12; ++pc)
            if (lowestOf[pc] < 200 && (member[pc] || much[pc] >= 0.6 * beatsSounding)) span.pitches.push_back (lowestOf[pc]);
        std::sort (span.pitches.begin(), span.pitches.end());

        const auto& k = score.keyAtBar (score.barAt (span.start));
        // Named from these: what sounds is kept as it's played, for hearing it again.
        auto named = span.pitches;
        // A seventh whose third nobody plays is still that seventh here: the key says which.
        if (chord.size() > 3 && nameSounding (named, k.root, k.scale).find ("(no3)") != std::string::npos)
            for (int iv : chord)
                if ((iv == 3 || iv == 4) && lowestOf[pcIndex (f.root + iv)] == 200) named.push_back (60 + static_cast<int> (pcIndex (f.root + iv)));
        // The bass: what's lowest for most of it, when that's one of them; else what it starts on (a walking bass comes from there).
        size_t bass = static_cast<size_t> (std::max_element (low.begin(), low.end()) - low.begin());
        double lowAll = 0;
        for (double x : low) lowAll += x;
        bool plain = lowAll > 0 && member[bass] && low[bass] > lowAll * 0.5;
        if (! plain && lowAll > 0)
        {
            const auto& first = heard[static_cast<size_t> (f.from)].low;
            bass = static_cast<size_t> (std::max_element (first.begin(), first.end()) - first.begin());
            plain = first[bass] > 0 && member[bass];
        }
        if (plain)
        {
            for (auto& x : named) while (pcIndex (x) != bass && x < 36 + static_cast<int> (bass) + 12) x += 12;
            for (auto& x : named) if (pcIndex (x) == bass) x = 36 + static_cast<int> (bass);
        }
        std::sort (named.begin(), named.end());

        // One note at a time is a tune, unless it plays the chord's own notes and nothing else.
        bool outlined = span.pitches.size() >= 3;
        for (size_t pc = 0; pc < 12; ++pc) outlined = outlined && (member[pc] || much[pc] <= 0);
        if ((most >= 2 || outlined) && span.pitches.size() >= 2) span.name = nameOf (named, f.root, chord, k.root, k.scale);
        if (! out.empty())
        {
            // Through a silence the chord before is still the harmony.
            if (out.back().end < span.start) out.back().end = span.start;
            if (out.back().name == span.name) { out.back().end = span.end; continue; }
        }
        out.push_back (span);
    }
    // A rest at the end holds the last one.
    if (! out.empty()) out.back().end = std::max (out.back().end, beats.back().b);

    // A chord made on a known root (decision 0046) is named from it, for as
    // long as the notes sounding there are still exactly its notes.
    for (const auto& cr : score.chordRoots)
    {
        const Tick a = std::max (cr.start, from), b = std::min (cr.end, to);
        if (b <= a) continue;
        std::map<int, int> lowestOf;
        for (const auto& n : notes)
        {
            if (n.start + n.length <= a || n.start >= b) continue;
            const int pc = static_cast<int> (pcIndex (n.pitch));
            auto it = lowestOf.find (pc);
            if (it == lowestOf.end() || n.pitch < it->second) lowestOf[pc] = n.pitch;
        }
        std::vector<int> pcs;
        for (const auto& [pc, p] : lowestOf) pcs.push_back (pc);
        if (pcs != cr.pitchClasses) continue;
        ChordSpan span;
        span.start = a;
        span.end = b;
        for (const auto& [pc, p] : lowestOf) span.pitches.push_back (p);
        std::sort (span.pitches.begin(), span.pitches.end());
        const auto& k = score.keyAtBar (score.barAt (a));
        span.name = nameFromRoot (span.pitches, cr.root, k.root, k.scale);
        // What the reader found there gives way; around it, it stays - but
        // rests after the chord go on holding it, as they hold any chord.
        auto soundsIn = [&notes] (Tick x, Tick y)
        {
            for (const auto& n : notes) if (n.start < y && n.start + n.length > x) return true;
            return false;
        };
        std::vector<ChordSpan> kept;
        for (const auto& o : out)
        {
            if (o.end <= a || o.start >= b) { kept.push_back (o); continue; }
            if (o.start < a) { auto left = o; left.end = a; kept.push_back (left); }
            if (o.end > b)
            {
                if (soundsIn (b, o.end)) { auto right = o; right.start = b; kept.push_back (right); }
                else span.end = std::max (span.end, o.end);
            }
        }
        kept.push_back (span);
        std::sort (kept.begin(), kept.end(), [] (const ChordSpan& x, const ChordSpan& y) { return x.start < y.start; });
        out.clear();
        for (const auto& k2 : kept)
        {
            if (! out.empty() && out.back().name == k2.name && out.back().end == k2.start) { out.back().end = k2.end; continue; }
            out.push_back (k2);
        }
    }
    return out;
}

} // namespace nt
