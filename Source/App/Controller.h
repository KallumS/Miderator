/*
    Controller - the open score and everything that can be done to it.

    The window's pieces (the tracks, the piano roll, the toolbar, the panels)
    never change the score themselves: they ask this, and it makes the change
    through Edit.h or Roll.h, keeps the score from before for undo, re-reads
    the chords, the keys and what each instrument cannot play, hands the new
    music to playback, and tells everyone it changed. One place for all of
    that is what keeps undo, the screen and the sound from ever disagreeing.
*/

#pragma once

#include "AudioEngine.h"
#include "Detect.h"
#include "Edit.h"
#include "Follow.h"
#include "Generators.h"
#include "LuaEngine.h"
#include "Roll.h"
#include "Score.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>

#include <map>

namespace nt
{

// Whole bars across some parts, chosen by dragging over the page: where a
// generator's music goes (decision 0019).
struct Bars
{
    int first = -1, last = -1;
    std::vector<uint32_t> parts;   // top to bottom
    bool active() const { return first >= 0 && last >= first && ! parts.empty(); }
    int bars() const { return active() ? last - first + 1 : 0; }
    bool has (uint32_t partId) const { return std::find (parts.begin(), parts.end(), partId) != parts.end(); }
};

// The bars chosen: the block chosen last, and any chosen before it with Cmd
// held (decision 0051). Each block is filled on its own.
struct BarRange : Bars
{
    std::vector<Bars> more;
    // Every block: those added first, this one last.
    std::vector<Bars> blocks() const
    {
        std::vector<Bars> all;
        for (const auto& b : more)
            if (b.active()) all.push_back (b);
        if (active()) all.push_back (static_cast<const Bars&> (*this));
        return all;
    }
};

class Controller : public juce::ChangeBroadcaster
{
public:
    explicit Controller (AudioEngine& audioEngine);

    //==========================================================================
    // State, read by everything that draws
    Score score;
    Selection selection;
    BarRange range;               // set: the selection is everything in these bars
    uint32_t caretPart = 0;       // the part the piano roll shows and writes into
    bool noPartChosen = false;    // Escape let go of the caret's part too (decision 0049)
    // Two or more parts chosen by name, in the order chosen (decision 0051);
    // empty: the caret's part alone, or none.
    std::vector<uint32_t> chosenParts;
    Tick caret = 0;               // where playback starts and pasting and step input go
    roll::Grid grid;              // what notes snap to
    bool drawTool = false;        // a click on the roll draws a note (decision 0028)
    bool stepInput = false;       // a MIDI keyboard writes at the caret
    bool lightTheme = false;      // dark unless the user asks for light (decision 0031)
    bool followPlayback = true;   // the view moves with the playhead (decision 0033)
    FollowStyle followStyle = FollowStyle::smooth;   // scrolling along, or a page at a time (decision 0034)
    // Vary Notes puts its variation after the selection, or in its place
    // (decision 0055) - the user's choice, kept between launches.
    bool varyReplaces = false;
    bool reduceMotion = false;    // the Mac's Reduce Motion: smooth following turns pages instead (decision 0048)
    FollowStyle followStyleNow() const { return reduceMotion ? FollowStyle::page : followStyle; }
    float zoom = 32.0f;           // pixels per quarter note, across the tracks and the roll
    float rowHeight = 12.0f;      // pixels per key in the piano roll

    roll::Warnings warnings;      // what each instrument cannot play, note by note
    std::vector<ChordSpan> chords;
    std::vector<KeySpan> keys;
    juce::File file;
    bool dirty = false;
    bool auditioning = false;     // playing a generated result, not the score
    juce::String status;          // the last thing worth telling the user

    AudioEngine& audio;
    LuaEngine lua;

    //==========================================================================
    // Changes
    void edit (const juce::String& what, const std::function<void (Score&)>& fn);
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    void undo();
    void redo();
    // A Generate is a step of its own in Undo (decision 0050): undoing it
    // brings back the ideas listed before it, redoing it the ones after.
    // The Generate tab keeps the lists and is told to step through them.
    void generated();
    std::function<void (int direction)> stepResults;   // -1 back, +1 forward
    void selectionChanged();
    void viewChanged();           // zoom, theme, grid: a repaint, no undo
    void setStatus (const juce::String& s);
    // The view in words, for VoiceOver: the song, where the caret is, what
    // is selected (decision 0048).
    juce::String describe() const;

    //==========================================================================
    // Writing
    void setCaret (uint32_t partId, Tick t);
    // A part's name clicked: the caret goes to that part, and bars chosen in
    // other parts are let go, so the next idea goes to the part clicked
    // (decision 0044). Bars chosen that include it stay chosen.
    void choosePart (uint32_t partId);
    // Escape: playing and note input stop, and every choice is let go -
    // the selection, chosen bars and the caret's part - so the next idea
    // goes to every part, a single line to the top one (decision 0049).
    // Choosing a part again, by name, by click or by keys, ends it.
    void letGoOfEverything();
    // A part's name clicked with Cmd (add it, or take it away) or Shift
    // (every part from the one clicked before) held (decision 0051). An
    // idea then goes to the parts chosen, a single line to the first chosen.
    void clickPart (uint32_t partId, bool add, bool extend);
    // The parts chosen, in the order chosen: several, the caret's, or none.
    std::vector<uint32_t> partsChosen() const;
    bool isPartChosen (uint32_t partId) const;
    // "every part", or the parts chosen by name - for the Generate tab.
    juce::String partsText() const;
    // A note clicked, drawn or written there: that part is chosen, unless it
    // is already one of several chosen.
    void workIn (uint32_t partId);
    void moveCaret (int direction);                  // a grid step either way
    void caretToPart (int direction);
    // A note drawn on the roll: `length` 0 means one grid step.
    uint32_t drawNoteAt (uint32_t partId, Tick at, int pitch, Tick length = 0);
    void writePitch (int pitch, bool addToChord);    // step input, from a MIDI key
    void setGrid (Tick base, bool triplet);
    void toggleSnap();
    void toggleDrawTool();
    void toggleStepInput();

    //==========================================================================
    // The selection
    void select (const Selection& s, bool preview = false);
    void selectAll();
    void selectNext (int direction, bool extend);
    void transposeSelection (int semitones);
    void moveSelection (int direction);              // a grid step either way
    // A drag on the roll: by `by` ticks and `semitones`; copies with `copy`.
    void dragSelection (Tick by, int semitones, bool copy);
    // A drag on a note's end (or its start, `fromStart`).
    void stretchSelection (Tick by, bool fromStart);
    void setVelocities (const std::map<uint32_t, int>& velocities);
    void quantiseSelection();
    void duplicateSelection();                       // a copy straight after it
    void deleteSelection();
    void copySelection();
    void cutSelection();
    void paste();
    void previewSelection();
    // Bars `a` to `b` across the parts at indices `fromPart` to `toPart`,
    // in either order; the notes in them become the selection.
    // `keepOthers`: the blocks added with Cmd stay chosen (decision 0051).
    void selectRange (int a, int b, int fromPart, int toPart, bool keepOthers = false);
    // Bars added to those chosen, with Cmd held (0051). The same single bar
    // again takes it away.
    void addRange (int a, int b, int fromPart, int toPart);
    // "Bars 2-5, Violin I to Cello", for whatever shows the range.
    // The part a single line of music goes to (decision 0042): the caret's,
    // or with bars chosen the caret's among them, else the top one - and
    // the top one when Escape let go of every part (0049).
    uint32_t lineTarget() const;
    uint32_t lineTargetIn (const Bars& block) const;
    // The parts with notes selected, top to bottom.
    std::vector<uint32_t> partsWithSelection() const;
    // Vary Notes on music in several parts: the variation goes after it,
    // shared across those parts as if they were chosen (decision 0053).
    bool variesAcrossParts (const std::string& generatorId) const;
    juce::String rangeText() const;
    // The bars the range or the selection covers, or the caret's bar.
    std::pair<int, int> selectedBars() const;

    //==========================================================================
    // Parts and score
    uint32_t addPart (const std::string& instrumentId);
    void removePart (uint32_t partId);
    void movePart (uint32_t partId, int direction);
    void setPartInstrument (uint32_t partId, const std::string& instrumentId);
    void setKeyAt (int bar, int root, int scale);
    // The key signature at the caret's bar becomes the scale the Scale lane
    // shows there; false, with a message, when there is nothing to hear yet.
    bool useHeardKey();
    void setMeterAt (int bar, int num, int den);
    void setTempo (double bpm);
    void setBars (int bars);
    void insertBarsAtCaret (int count);
    void deleteSelectedBars();
    // Every note out of every part, the parts, tempo, key and bars kept
    // (decision 0057). One step to undo.
    void clearAllNotes();

    //==========================================================================
    // Sound
    // Space plays from bar 1; Shift+Space and the Play button play from the
    // caret. Either stops it if it is playing (decision 0035).
    void togglePlay (bool fromStart = false);
    // Back to bar 1 - playing on from there if it was playing.
    void returnToStart();
    // To the end of the music, the bar line after its last note; playing stops.
    void skipToEnd();
    // That bar line, or the end of the song when there are no notes.
    Tick musicEnd() const;
    void toggleFollow();
    void setFollowStyle (FollowStyle style);
    void playFrom (Tick t);
    void stop();
    void previewPitches (const std::vector<int>& pitches, uint32_t partId, double seconds = 0.9);
    // Where the playhead is, carried smoothly between the sound's steps.
    Tick playheadTick() const;

    //==========================================================================
    // Files. Read with some of it missing, one still returns true, with a
    // warning in `error` (decision 0060).
    void newScore (const juce::String& templateName);
    bool load (const juce::File& f, juce::String& error);
    // Adds a MIDI or MusicXML file's parts to this score, at the caret's bar.
    bool importFile (const juce::File& f, juce::String& error);
    // A project, MIDI file or MusicXML file (.musicxml, .xml, .mxl) as a score.
    static bool readScoreFile (const juce::File& f, Score& out, juce::String& error);
    bool save (const juce::File& f, juce::String& error);
    static juce::StringArray templates();

    // The part a generator writes into and the context it is asked in.
    GeneratorContext generatorContext (bool withSelection) const;
    // A result from a generator that works on the selection goes beside or
    // after it (decision 0011); any other goes into the caret's part, or
    // fills the selected bars when there are some (decision 0019).
    void insertGenerated (const GeneratedResult& r, bool fromSelection, const std::string& generatorId);
    void auditionGenerated (const GeneratedResult& r, bool fromSelection, const std::string& generatorId);
    // What an audition plays (decision 0043): every note of the result on a
    // piano, where it would go, with the music around it and the parts it
    // would replace silent there - or, a block at the caret, on its own.
    // [from, to) is the stretch to play.
    Score auditionScore (const GeneratedResult& r, bool fromSelection, const std::string& generatorId,
                         Tick& from, Tick& to) const;
    // The result on its own, from bar 1, in the caret's metre and key.
    Score auditionAlone (const GeneratedResult& r) const;

    const Part* caretPartPtr() const { return score.partById (caretPart); }
    int keyRootAt (Tick t) const { return score.keyAtBar (score.barAt (t)).root; }

private:
    // The score as it was before an edit - or, marked `results`, a Generate.
    struct Step { bool results = false; Score score; };
    std::vector<Step> undoStack, redoStack;
    void pushUndo (Step step);
    uint32_t partAnchor = 0;      // the part a Shift-click on a name counts from
    void setChosen (const std::vector<uint32_t>& parts, uint32_t shown);
    Selection notesInBlocks() const;
    mutable SmoothClock playheadClock;
    std::vector<Note> clipboard;
    bool clipboardFromDrums = false;
    Tick lastWriteStart = 0;
    Tick lastWriteLength = PPQ;
    double lastMidiTime = 0;
    Tick midiChordAt = -1;

    void refresh();               // re-detect, re-check, re-send to playback
    // Puts a result into `s` where it belongs; returns where it starts.
    Tick place (Score& s, const GeneratedResult& r, bool fromSelection, const std::string& generatorId, InsertReport& report) const;
    void ensureCaretPart();
};

} // namespace nt
