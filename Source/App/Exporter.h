/*
    Exporter - a score, or some of its bars, out as a MIDI file or as audio.

    Both read the same performance playback plays (Perform.h). A MIDI file
    carries all four of AutoCC's lanes, for a sample library; audio is
    rendered through the same synth the app plays with, off the audio thread
    and faster than real time.

    A file already there is replaced only by a finished one: an export that is
    cancelled or fails leaves it as it was (decision 0060).
*/

#pragma once

#include "AudioEngine.h"
#include "Score.h"

#include <juce_audio_formats/juce_audio_formats.h>

namespace nt
{

struct ExportRange
{
    Tick from = 0;
    Tick to = -1;   // -1: to the end
};

// Writes a file whole or not at all: beside the target first, and in its
// place only once every byte is down (decision 0060). Exports and saved
// projects go through it: JUCE's replaceWithData and replaceWithText do not
// look at whether the writing worked.
bool replaceFile (const juce::File& file, const void* data, size_t size, juce::String& error);

bool exportMidi (const Score& score, ExportRange range, bool withAutoCC, const juce::File& file, juce::String& error);

// The score, or the bars `range` covers, as MusicXML. A range is cut on bar
// lines (it is always whole bars from the window).
bool exportMusicXml (const Score& score, ExportRange range, const juce::File& file, juce::String& error);

// Renders on the calling thread. `progress` gets 0..1 and returns false to
// cancel. The synth is made by the caller, on the message thread, because an
// Audio Unit has to be.
bool renderAudio (const Score& score, ExportRange range, SynthRack& synth, const juce::File& file,
                  const std::function<bool (double)>& progress, juce::String& error);

} // namespace nt
