#include "Exporter.h"

#include "Edit.h"
#include "MidiFile.h"
#include "MusicXml.h"

namespace nt
{

namespace
{
juce::String writeProblem (const juce::File& file)
{
    return "There was a problem writing " + file.getFullPathName() + ". Check that the folder exists and you can save there.";
}

// Writes a file whole or not at all: beside the target first, and in its
// place only once every byte is down (decision 0060). JUCE's replaceWithData
// and replaceWithText do not look at whether the writing worked.
bool replaceFile (const juce::File& file, const void* data, size_t size, juce::String& error)
{
    juce::TemporaryFile temp (file, juce::TemporaryFile::useHiddenFile);
    bool written = false;
    {
        juce::FileOutputStream out (temp.getFile());
        written = out.openedOk() && out.write (data, size);
        out.flush();
        written = written && out.getStatus().wasOk();
    }
    if (written && temp.getFile().getSize() == static_cast<juce::int64> (size) && temp.overwriteTargetFileWithTemporary()) return true;
    error = writeProblem (file);
    return false;
}
} // namespace

bool exportMidi (const Score& score, ExportRange range, bool withAutoCC, const juce::File& file, juce::String& error)
{
    PerformOptions o;
    o.from = range.from;
    o.to = range.to;
    o.autoCC = withAutoCC;
    o.honourMuteAndSolo = false;   // a file holds every part; muting is for listening
    const auto bytes = writeMidiFile (score, o);
    return replaceFile (file, bytes.data(), bytes.size(), error);
}

bool exportMusicXml (const Score& score, ExportRange range, const juce::File& file, juce::String& error)
{
    Score slice = score;
    if (range.from > 0 || range.to >= 0)
    {
        const int first = score.barAt (range.from);
        const int last = range.to < 0 ? score.bars - 1 : std::max (first, score.barAt (range.to - 1));
        if (last + 1 < slice.bars) deleteBars (slice, last + 1, slice.bars - last - 1);
        if (first > 0) deleteBars (slice, 0, first);
    }
    const auto text = writeMusicXml (slice);
    return replaceFile (file, text.data(), text.size(), error);
}

bool renderAudio (const Score& score, ExportRange range, SynthRack& synth, const juce::File& file,
                  const std::function<bool (double)>& progress, juce::String& error)
{
    constexpr double rate = 48000.0;
    constexpr int block = 512;
    PerformOptions o;
    o.autoCCControllers = { 7, 11 };
    const auto seq = makeSequence (score, range.from, range.to, o);
    const double tail = 2.5;
    const auto total = static_cast<juce::int64> ((seq->length + tail) * rate);

    // The rack must already have a synth for every bank: an Audio Unit is
    // made on the message thread, and this runs on its own (decision 0023).
    if (synth.banks() < seq->banks) { error = "There aren't enough instruments loaded to play this score. Try again."; return false; }

    // Rendered beside the target, which is replaced only by a finished file
    // (decision 0060). `temp` outlives the writer, and takes a half-made file
    // away with it.
    juce::TemporaryFile temp (file, juce::TemporaryFile::useHiddenFile);
    auto fileStream = std::make_unique<juce::FileOutputStream> (temp.getFile());
    if (! fileStream->openedOk()) { error = writeProblem (file); return false; }
    auto* const written = fileStream.get();   // the writer's, while there is one
    std::unique_ptr<juce::OutputStream> stream (std::move (fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (2).withBitsPerSample (24));
    if (writer == nullptr) { error = "The WAV file couldn't be created."; return false; }

    synth.prepare (rate, block);
    juce::AudioBuffer<float> buffer (2, block);
    BankMidi midi;
    // Silence on every channel to start, whatever the synths were doing.
    for (auto& bank : midi)
        for (int ch = 1; ch <= 16; ++ch) bank.addEvent (juce::MidiMessage::allNotesOff (ch), 0);
    size_t cursor = 0;
    for (juce::int64 done = 0; done < total; done += block)
    {
        const double t0 = static_cast<double> (done) / rate, t1 = static_cast<double> (done + block) / rate;
        while (cursor < seq->events.size() && seq->events[cursor].seconds < t1)
        {
            const auto& e = seq->events[cursor++];
            midi[static_cast<size_t> (e.bank)].addEvent (e.message, juce::jlimit (0, block - 1, static_cast<int> ((e.seconds - t0) * rate)));
        }
        synth.render (buffer, midi);
        for (auto& bank : midi) bank.clear();
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            for (int i = 0; i < block; ++i) d[i] = std::tanh (d[i] * 0.9f);
        }
        const int n = static_cast<int> (std::min<juce::int64> (block, total - done));
        if (! writer->writeFromAudioSampleBuffer (buffer, 0, n))
        {
            error = writeProblem (file);
            synth.release();
            return false;
        }
        if (progress && ! progress (static_cast<double> (done) / static_cast<double> (total)))
        {
            error = "The export was cancelled.";
            synth.release();
            return false;
        }
    }
    synth.release();
    // Everything out to the disk, then closed, before it takes the target's place.
    const bool complete = writer->flush() && written->getStatus().wasOk();
    writer.reset();
    constexpr int bytesPerFrame = 2 * 3;
    if (complete && temp.getFile().getSize() > total * bytesPerFrame && temp.overwriteTargetFileWithTemporary()) return true;
    error = writeProblem (file);
    return false;
}

} // namespace nt
