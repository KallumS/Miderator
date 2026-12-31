#include "Check.h"

#include "MidiFile.h"
#include "Perform.h"
#include "Spelling.h"

#include <algorithm>
#include <cmath>

using namespace nt;

namespace
{
Score sample()
{
    Score s;
    s.title = "Sample";
    s.meters = { { 0, 3, 4 } };
    s.keys = { { 0, rootIndexByName ("E"), 1 } };
    s.tempos = { { 0, 90.0 } };
    Part a; a.id = s.newId(); a.name = "Flute"; a.instrument = "fl";
    Part d; d.id = s.newId(); d.name = "Drums"; d.instrument = "kit";
    for (int i = 0; i < 6; ++i)
    {
        Note n; n.start = i * PPQ; n.length = PPQ / 2; n.pitch = 64 + i; n.velocity = 80 + i; n.id = s.newId();
        a.notes.push_back (n);
        Note k = n; k.pitch = 36; k.id = s.newId();
        d.notes.push_back (k);
    }
    s.parts = { a, d };
    s.normalise();
    return s;
}
} // namespace

TEST ("midi: notes, tempo, meter and key survive a round trip")
{
    const auto s = sample();
    PerformOptions o;
    o.autoCC = false;
    const auto bytes = writeMidiFile (s, o);
    const auto back = readMidiFile (bytes);
    CHECK (back.ok);
    CHECK_EQ (back.score.parts.size(), size_t (2));
    CHECK_EQ (back.score.meters.front().num, 3);
    CHECK (std::abs (back.score.tempos.front().bpm - 90.0) < 0.01);
    CHECK_EQ (back.score.keys.front().root, rootIndexByName ("E"));
    CHECK_EQ (back.score.keys.front().scale, 1);
    const Part* flute = nullptr;
    const Part* drums = nullptr;
    for (const auto& p : back.score.parts)
    {
        if (p.instrument == "kit") drums = &p;
        else flute = &p;
    }
    CHECK (flute != nullptr && drums != nullptr);
    if (flute != nullptr)
    {
        CHECK_EQ (flute->instrument, std::string ("fl"));
        CHECK_EQ (flute->name, std::string ("Flute"));
        CHECK_EQ (flute->notes.size(), size_t (6));
        CHECK_EQ (flute->notes[3].start, 3 * PPQ);
        CHECK_EQ (flute->notes[3].length, PPQ / 2);
        CHECK_EQ (flute->notes[3].pitch, 67);
        CHECK_EQ (flute->notes[3].velocity, 83);
    }
}

TEST ("midi: drums go on channel 10, pitched parts skip it")
{
    Score s;
    for (int i = 0; i < 12; ++i)
    {
        Part p; p.id = s.newId(); p.instrument = "fl";
        s.parts.push_back (p);
    }
    Part d; d.id = s.newId(); d.instrument = "kit";
    s.parts.push_back (d);
    const auto ch = channelsForParts (s);
    for (size_t i = 0; i < 12; ++i) CHECK (ch[i] != 9);
    CHECK_EQ (ch[9], 10);
    CHECK_EQ (ch[12], 9);
}

TEST ("midi: exporting a range of bars starts it at zero")
{
    const auto s = sample();
    PerformOptions o;
    o.from = s.barStart (1);
    o.to = s.barStart (2);
    o.autoCC = false;
    const auto back = readMidiFile (writeMidiFile (s, o));
    CHECK (back.ok);
    for (const auto& p : back.score.parts)
    {
        CHECK_EQ (p.notes.size(), size_t (3));
        if (! p.notes.empty()) CHECK_EQ (p.notes.front().start, Tick (0));
    }
}

TEST ("perform: mute and solo")
{
    auto s = sample();
    s.parts[1].mute = true;
    for (const auto& e : perform (s)) CHECK (e.part != 1);
    s.parts[1].mute = false;
    s.parts[1].solo = true;
    for (const auto& e : perform (s)) CHECK (e.part == 1);
}

TEST ("perform: AutoCC rides a string part and not a piano")
{
    Score s;
    Part v; v.id = s.newId(); v.instrument = "vla";
    Part p; p.id = s.newId(); p.instrument = "pno";
    Note n; n.start = 0; n.length = 4 * PPQ; n.pitch = 60; n.id = s.newId();
    v.notes = { n };
    n.id = s.newId();
    p.notes = { n };
    s.parts = { v, p };
    s.normalise();
    PerformOptions o;
    o.includeSetup = false;
    int violaCC = 0, pianoCC = 0;
    for (const auto& e : perform (s, o))
        if (e.type == PlayEvent::controller) (e.part == 0 ? violaCC : pianoCC)++;
    CHECK (violaCC > 10);
    CHECK_EQ (pianoCC, 0);
}

TEST ("midi: rubbish is refused, not crashed on")
{
    CHECK (! readMidiFile ({}).ok);
    CHECK (! readMidiFile ({ 'M', 'T', 'h', 'd', 0, 0 }).ok);
    std::vector<uint8_t> truncated = writeMidiFile (sample());
    truncated.resize (truncated.size() / 2);
    readMidiFile (truncated);   // whatever it says, it must not crash
}

//==============================================================================
// Decision 0060: a file keeps what the score has, and says when it is damaged.

namespace
{
using Bytes = std::vector<uint8_t>;

void put32 (Bytes& out, size_t v)
{
    for (int s = 24; s >= 0; s -= 8) out.push_back (static_cast<uint8_t> ((v >> s) & 0xff));
}

// A file of 960 ticks a quarter from tracks written out by hand.
Bytes midiFile (int format, int declaredTracks, const std::vector<Bytes>& tracks)
{
    Bytes out { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, static_cast<uint8_t> (format), 0, static_cast<uint8_t> (declaredTracks), 3, 0xc0 };
    for (const auto& t : tracks)
    {
        out.insert (out.end(), { 'M', 'T', 'r', 'k' });
        put32 (out, t.size());
        out.insert (out.end(), t.begin(), t.end());
    }
    return out;
}

Bytes joined (std::initializer_list<Bytes> pieces)
{
    Bytes out;
    for (const auto& p : pieces) out.insert (out.end(), p.begin(), p.end());
    return out;
}

const Bytes quarterNote { 0, 0x90, 60, 80, 0x87, 0x40, 0x80, 60, 0 };   // 0x87 0x40: 960 ticks
const Bytes endOfTrack { 0, 0xff, 0x2f, 0 };
const Bytes tempo60 { 0xff, 0x51, 3, 0x0f, 0x42, 0x40 }, threeFour { 0xff, 0x58, 4, 3, 2, 24, 8 }, dMajor { 0xff, 0x59, 2, 2, 0 };
const Bytes now { 0 }, twoBars { 0xbc, 0x00 };                          // 7680 ticks

Score oneNote (int bars)
{
    Score s;
    s.bars = bars;
    Part p; p.id = s.newId(); p.instrument = "pno";
    Note n; n.id = s.newId(); n.start = 0; n.length = PPQ; n.pitch = 60;
    p.notes = { n };
    s.parts = { p };
    s.normalise();
    return s;
}

// The tick of each track's End of Track, read with nothing of readMidiFile's:
// the file holds only what writeMidiFile writes.
std::vector<long> trackEnds (const Bytes& b)
{
    std::vector<long> ends;
    size_t p = 14;
    while (p + 8 <= b.size())
    {
        const size_t end = p + 8 + ((size_t (b[p + 4]) << 24) | (size_t (b[p + 5]) << 16) | (size_t (b[p + 6]) << 8) | b[p + 7]);
        p += 8;
        long at = 0;
        while (p < end)
        {
            long delta = 0;
            do delta = (delta << 7) | (b[p] & 0x7f); while (b[p++] & 0x80);
            at += delta;
            if (b[p] == 0xff) p += 3 + size_t (b[p + 2]);               // names here are short
            else p += (b[p] & 0xf0) == 0xc0 ? 2 : 3;
        }
        ends.push_back (at);
    }
    return ends;
}
} // namespace

TEST ("midi: silence at the end is written and read back (decision 0060)")
{
    const auto s = oneNote (4);
    const auto bytes = writeMidiFile (s);
    const auto ends = trackEnds (bytes);
    CHECK_EQ (ends.size(), size_t (2));
    for (const long e : ends) CHECK_EQ (e, static_cast<long> (16 * PPQ));
    CHECK_EQ (readMidiFile (bytes).score.bars, 4);

    // Bars 1-3 of it, the last two silent.
    PerformOptions o;
    o.from = 0;
    o.to = s.barStart (3);
    const auto some = writeMidiFile (s, o);
    for (const long e : trackEnds (some)) CHECK_EQ (e, static_cast<long> (12 * PPQ));
    CHECK_EQ (readMidiFile (some).score.bars, 3);
}

TEST ("midi: a track that ends a hair past the bar line adds no bar, and an absurd one not thousands")
{
    const Bytes fourBeats { 0, 0x90, 60, 80, 0x9e, 0x00, 0x80, 60, 0 };  // 3840 ticks
    CHECK_EQ (readMidiFile (midiFile (0, 1, { joined ({ fourBeats, { 1, 0xff, 0x2f, 0 } }) })).score.bars, 1);
    const auto far = readMidiFile (midiFile (0, 1, { joined ({ quarterNote, { 0xff, 0xff, 0xff, 0x7f, 0xff, 0x2f, 0 } }) }));
    CHECK (far.ok);
    CHECK (far.score.bars <= 10000);
}

TEST ("midi: before the first tempo, meter and key, a file is at MIDI's own (decision 0060)")
{
    const auto r = readMidiFile (midiFile (1, 1, { joined ({ twoBars, tempo60, now, threeFour, now, dMajor, quarterNote, endOfTrack }) }));
    CHECK (r.ok);
    const auto& s = r.score;
    CHECK_EQ (s.tempos.size(), size_t (2));
    CHECK_EQ (s.meters.size(), size_t (2));
    CHECK_EQ (s.keys.size(), size_t (2));
    if (s.tempos.size() != 2 || s.meters.size() != 2 || s.keys.size() != 2) return;
    CHECK (std::abs (s.tempos[0].bpm - 120.0) < 0.01);
    CHECK_EQ (s.tempos[1].at, 8 * PPQ);
    CHECK (std::abs (s.tempos[1].bpm - 60.0) < 0.01);
    CHECK_EQ (s.meters[0].num, 4);
    CHECK_EQ (s.meters[1].bar, 2);
    CHECK_EQ (s.meters[1].num, 3);
    CHECK_EQ (s.keys[0].root, rootIndexByName ("C"));
    CHECK_EQ (s.keys[1].bar, 2);
    CHECK_EQ (s.keys[1].root, rootIndexByName ("D"));

    // Given at the very start, they are the only ones.
    const auto z = readMidiFile (midiFile (1, 1, { joined ({ now, tempo60, now, threeFour, now, dMajor, quarterNote, endOfTrack }) })).score;
    CHECK_EQ (z.tempos.size(), size_t (1));
    CHECK_EQ (z.meters.size(), size_t (1));
    CHECK_EQ (z.keys.size(), size_t (1));
    CHECK (std::abs (z.tempos[0].bpm - 60.0) < 0.01);
    CHECK_EQ (z.meters[0].num, 3);
    CHECK_EQ (z.keys[0].root, rootIndexByName ("D"));
}

TEST ("midi: a damaged file is refused, or opened with a warning (decision 0060)")
{
    const auto track = joined ({ quarterNote, endOfTrack });
    const auto whole = readMidiFile (midiFile (1, 2, { track, track }));
    CHECK (whole.ok && whole.warning.empty());
    CHECK (readMidiFile (writeMidiFile (sample())).warning.empty());

    CHECK (! readMidiFile (midiFile (1, 2, {})).ok);                    // no track at all
    CHECK (! readMidiFile (midiFile (2, 2, { track, track })).ok);      // separate sequences

    const auto missing = readMidiFile (midiFile (1, 2, { track }));     // one of its two
    CHECK (missing.ok && ! missing.warning.empty());
    auto cut = midiFile (1, 1, { track });
    cut.resize (cut.size() - 2);
    const auto r = readMidiFile (cut);
    CHECK (r.ok && ! r.warning.empty());
    CHECK_EQ (r.score.parts.size(), size_t (1));

    // A first track that lies about an event's length keeps out of the second.
    const auto liar = readMidiFile (midiFile (1, 2, { { 0, 0xff, 0x01, 0x20, 'x' }, track }));
    CHECK (liar.ok && ! liar.warning.empty());
    CHECK_EQ (liar.score.parts.size(), size_t (1));
    // An unknown chunk between tracks is allowed.
    auto extra = midiFile (1, 1, {});
    extra.insert (extra.end(), { 'X', 'F', 'I', 'H', 0, 0, 0, 1, 7, 'M', 'T', 'r', 'k' });
    put32 (extra, track.size());
    extra.insert (extra.end(), track.begin(), track.end());
    const auto x = readMidiFile (extra);
    CHECK (x.ok && x.warning.empty());
}

TEST ("midi: a file gives fifteen pitched parts a channel each, drums their own (decision 0060)")
{
    for (const int pitched : { 13, 14, 15, 16 })
    {
        Score s;
        for (int i = 0; i < pitched; ++i)
        {
            Part p; p.id = s.newId(); p.instrument = i == 13 ? "fl" : "pno";
            s.parts.push_back (p);
        }
        Part d; d.id = s.newId(); d.instrument = "kit";
        s.parts.push_back (d);
        PerformOptions o;
        o.forFile = true;
        std::vector<int> channel (s.parts.size(), -1);
        for (const auto& e : perform (s, o)) channel[static_cast<size_t> (e.part)] = e.channel;
        std::vector<int> uses (16, 0);
        for (int i = 0; i < pitched; ++i)
        {
            const int ch = channel[static_cast<size_t> (i)];
            CHECK (ch >= 0 && ch < 16 && ch != drumChannel);
            ++uses[static_cast<size_t> (std::clamp (ch, 0, 15))];
        }
        CHECK_EQ (channel.back(), drumChannel);
        CHECK_EQ (*std::max_element (uses.begin(), uses.end()), pitched <= 15 ? 1 : 2);
        // What is written is what was planned: the last pitched part's program.
        const auto bytes = writeMidiFile (s);
        const auto want = static_cast<uint8_t> (0xc0 | channel[static_cast<size_t> (pitched - 1)]);
        CHECK (std::find (bytes.begin(), bytes.end(), want) != bytes.end());
    }
}
