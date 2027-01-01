#include "BlocksPanel.h"

#include "ScaleModel.h"
#include "Spelling.h"
#include "Theme.h"
#include "Timeline.h"

namespace nt
{

namespace
{
const std::string blocksId = "starting-blocks";

// The engine's block kinds, and what the buttons call them.
struct Kind { const char* engineName; const char* shown; const char* tip; };
const Kind kindList[] = {
    { "Chord", "Chord", "The chord on each degree, struck or held" },
    { "Arpeggio", "Arpeggio", "The chord on each degree, one note at a time" },
    { "Run", "Run", "The scale from each degree, up, down or both" },
    { "Melody", "Interval", "A step or a leap from each degree: a 2nd, a 3rd, up to an octave" },
};

// The block placed alone, as it would go into the caret's part: what the
// preview draws. What is heard is the block on a piano (decision 0043).
Score scoreOfBlock (const Controller& c, const GeneratedResult& r)
{
    Score s;
    s.tempos = c.score.tempos;
    const int bar = c.score.barAt (c.caret);
    s.meters = { c.score.meterAtBar (bar) };
    s.meters.front().bar = 0;
    s.keys = { c.score.keyAtBar (bar) };
    s.keys.front().bar = 0;
    Part p;
    p.id = s.newId();
    const auto* cp = c.caretPartPtr();
    p.instrument = cp != nullptr ? cp->instrument : std::string ("pno");
    p.name = instrumentById (p.instrument).name;
    s.parts.push_back (p);
    // As the block goes in: every note of it, thinned for no instrument
    // (decision 0036's one exception).
    InsertOptions options;
    options.fitPolyphony = false;
    insertResult (s, r, p.id, 0, options);
    // A chord the caret's instrument cannot play went to a part of its own:
    // show that one alone.
    if (s.parts.size() > 1 && s.parts.front().notes.empty()) s.parts.erase (s.parts.begin());
    const Tick barLength = s.barStart (1);
    s.bars = std::max (1, static_cast<int> ((r.length + barLength - 1) / std::max<Tick> (1, barLength)));
    s.normalise();
    return s;
}
} // namespace

//==============================================================================

class BlocksPanel::DegreeButton : public juce::Button
{
public:
    DegreeButton() : juce::Button ("degree") {}
    juce::String numeral, name;
    bool chosen = false;
    std::function<void()> onDoubleClick;

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = theme::focusRing (g, *this, getLocalBounds().toFloat()).reduced (1.0f);
        g.setColour (chosen ? theme::accent : over ? theme::controlHover : theme::control);
        if (down) g.setColour (theme::accent.darker (0.1f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (theme::ink);
        g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
        g.drawText (numeral, r.removeFromTop (r.getHeight() * 0.55f), juce::Justification::centredBottom, false);
        g.setFont (juce::FontOptions (12.0f));
        g.drawText (name, r, juce::Justification::centredTop, true);
    }

    void mouseDoubleClick (const juce::MouseEvent&) override { if (onDoubleClick) onDoubleClick(); }
};

class BlocksPanel::Preview : public juce::Component
{
public:
    explicit Preview (Controller& c) : controller (c) {}
    Score score;

    void set (const Score& s)
    {
        score = s;
        repaint();
    }

    // The block as a small piano roll: its bars and beats, and its notes.
    void paint (juce::Graphics& g) override
    {
        const auto c = theme::rollColours (controller.lightTheme);
        const auto box = getLocalBounds().toFloat();
        g.setColour (c.whiteRow);
        g.fillRoundedRectangle (box, 4.0f);
        if (score.parts.empty()) return;
        const auto area = box.reduced (8.0f, 8.0f);
        const Tick end = std::max<Tick> (score.endTick(), 1);
        auto xOf = [&] (Tick t) { return area.getX() + area.getWidth() * static_cast<float> (t) / static_cast<float> (end); };
        for (int bar = 0; bar < score.bars; ++bar)
        {
            const auto& m = score.meterAtBar (bar);
            const Tick start = score.barStart (bar);
            g.setColour (c.beatLine);
            for (Tick t = m.beatTicks(); t < m.barTicks(); t += m.beatTicks()) g.fillRect (xOf (start + t), area.getY(), 1.0f, area.getHeight());
            g.setColour (c.barLine);
            g.fillRect (xOf (start), area.getY(), 1.0f, area.getHeight());
        }
        g.fillRect (xOf (end) - 1.0f, area.getY(), 1.0f, area.getHeight());
        std::vector<Note> notes;
        for (const auto& p : score.parts) notes.insert (notes.end(), p.notes.begin(), p.notes.end());
        paint::Mini mini;
        mini.tallest = 12.0f;
        paint::miniNotes (g, area.reduced (0.0f, 2.0f).withTrimmedBottom (12.0f), notes, xOf, c, mini);
        // The notes' names, low to high, under it all.
        const auto ctx = keyContext (score.keys.front().root, score.keys.front().scale);
        std::vector<int> pitches;
        for (const auto& n : notes) if (std::find (pitches.begin(), pitches.end(), n.pitch) == pitches.end()) pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        juce::StringArray names;
        for (int p : pitches) names.add (pitchName (p, ctx));
        g.setColour (c.page.ink.withAlpha (0.75f));
        g.setFont (juce::FontOptions (11.5f));
        g.drawText (names.joinIntoString (" "), box.reduced (6.0f, 2.0f).removeFromBottom (14.0f), juce::Justification::bottomRight, true);
    }

private:
    Controller& controller;
};

//==============================================================================

BlocksPanel::BlocksPanel (Controller& c) : controller (c)
{
    preview = std::make_unique<Preview> (controller);
    for (auto* comp : std::initializer_list<juce::Component*> { &key, &settings, preview.get(), &playButton, &shuffleButton, &insertButton, &target })
        addAndMakeVisible (comp);

    key.setFont (juce::FontOptions (13.0f));
    key.setColour (juce::Label::textColourId, theme::textDim);
    target.setFont (juce::FontOptions (13.0f));
    target.setColour (juce::Label::textColourId, theme::text);

    for (size_t i = 0; i < std::size (kindList); ++i)
    {
        auto* b = kinds.add (new juce::TextButton (kindList[i].shown));
        b->setTooltip (kindList[i].tip);
        b->setClickingTogglesState (false);
        b->setRadioGroupId (2, juce::dontSendNotification);
        b->onClick = [this, i] { setKind (static_cast<int> (i)); };
        addAndMakeVisible (b);
    }

    settings.context = [this] { return context(); };
    settings.onChange = [this] { remake(); resized(); };

    playButton.setTooltip ("Play the chosen block again");
    shuffleButton.setTooltip ("Play the same notes in another order. The order then stays until you shuffle again.");
    insertButton.setTooltip ("Add the chosen block at the cursor and move the cursor past it");
    playButton.onClick = [this] { choose (chosen, true); };
    shuffleButton.onClick = [this] { shuffle(); };
    insertButton.onClick = [this] { insertChosen(); };

    controller.addChangeListener (this);
    setKind (0);
    theme::clicksKeepFocus (*this);
    preview->setTitle ("Preview");
}

BlocksPanel::~BlocksPanel() { controller.removeChangeListener (this); }

GeneratorContext BlocksPanel::context() const { return controller.generatorContext (false); }

void BlocksPanel::paint (juce::Graphics& g) { g.fillAll (theme::ground); }

void BlocksPanel::setKind (int index)
{
    for (int i = 0; i < kinds.size(); ++i)
    {
        kinds[i]->setToggleState (i == index, juce::dontSendNotification);
        kinds[i]->setColour (juce::TextButton::buttonColourId, i == index ? theme::accent : theme::control);
    }
    // The engine's own list of kinds is the menu this replaces.
    const auto ctx = context();
    for (const auto& s : controller.lua.settings (blocksId, ctx))
        if (s.id == "cat")
            for (size_t i = 0; i < s.names.size(); ++i)
                if (s.names[i] == kindList[index].engineName) controller.lua.set (blocksId, "cat", static_cast<int> (i), ctx);
    settings.show (blocksId, { "cat" });
    remake();
    resized();
}

void BlocksPanel::remake()
{
    const auto ctx = context();
    keyRoot = ctx.root;
    keyScale = ctx.scale;
    controller.lua.useKey (blocksId, ctx.root, ctx.scale);
    const auto out = controller.lua.generate (blocksId, ctx, seed, 0);
    blocks = out.results;
    shuffleButton.setVisible (onRandom());

    const auto& root = scaleview::roots[static_cast<size_t> (std::clamp (ctx.root, 0, static_cast<int> (scaleview::roots.size()) - 1))];
    const auto& scale = scaleview::scales[static_cast<size_t> (std::clamp (ctx.scale, 0, static_cast<int> (scaleview::scales.size()) - 1))];
    key.setText (juce::String ("In ") + root.name + " " + juce::String (scale.name).toLowerCase() + ", the song's key at the cursor",
                 juce::dontSendNotification);

    degrees.clear();
    for (size_t i = 0; i < blocks.size(); ++i)
    {
        const juce::String title (blocks[i].title);
        auto* b = degrees.add (new DegreeButton());
        // "ii  D Minor I Chord Triad": the numeral, then the note it stands on.
        b->numeral = title.upToFirstOccurrenceOf ("  ", false, false);
        b->name = juce::String (blocks[i].detail).upToFirstOccurrenceOf ("  ", false, false);
        b->setTooltip (title + "\n" + juce::String (blocks[i].detail).fromFirstOccurrenceOf ("  ", false, false));
        // VoiceOver reads "ii, D", not "degree" (decision 0048).
        b->setTitle (b->numeral + ", " + b->name);
        b->setRadioGroupId (1, juce::dontSendNotification);
        b->setMouseClickGrabsKeyboardFocus (false);
        b->onClick = [this, i] { choose (static_cast<int> (i), true); };
        b->onDoubleClick = [this, i] { choose (static_cast<int> (i), false); insertChosen(); };
        addAndMakeVisible (b);
    }
    if (! out.error.empty())
    {
        key.setText ("Starting Blocks stopped with an error. Report this as a bug: " + juce::String (out.error), juce::dontSendNotification);
        key.setColour (juce::Label::textColourId, theme::warnText);
    }
    else key.setColour (juce::Label::textColourId, theme::textDim);
    choose (std::clamp (chosen, 0, std::max (0, static_cast<int> (blocks.size()) - 1)), false);
}

bool BlocksPanel::onRandom() const
{
    // Only the settings that apply now are listed, so a chord has neither.
    for (const auto& s : controller.lua.settings (blocksId, context()))
        if (s.id == "pattern" || s.id == "runDir")
            return s.index >= 0 && s.index < static_cast<int> (s.names.size()) && s.names[static_cast<size_t> (s.index)] == "Random";
    return false;
}

void BlocksPanel::shuffle()
{
    if (chosen < 0 || chosen >= static_cast<int> (blocks.size())) return;
    const auto order = [this] (const std::vector<GeneratedResult>& from)
    {
        std::vector<int> pitches;
        if (chosen < static_cast<int> (from.size()))
            for (const auto& part : from[static_cast<size_t> (chosen)].parts)
                for (const auto& n : part.notes) pitches.push_back (n.pitch);
        return pitches;
    };
    // Three notes have only six orders, so another seed often deals the one
    // already there: go on until the chosen block changes. One that never can
    // is given up on.
    const auto was = order (blocks);
    for (int tries = 0; tries < 50; ++tries)
    {
        seed = juce::Random::getSystemRandom().nextInt (1000000) + 1;
        if (order (controller.lua.generate (blocksId, context(), seed, 0).results) != was) break;
    }
    remake();
    choose (chosen, true);
}

void BlocksPanel::choose (int index, bool play)
{
    chosen = index;
    for (int i = 0; i < degrees.size(); ++i)
    {
        degrees[i]->chosen = i == index;
        degrees[i]->setToggleState (i == index, juce::dontSendNotification);
        degrees[i]->repaint();
    }
    insertButton.setEnabled (index >= 0 && index < static_cast<int> (blocks.size()));
    if (index < 0 || index >= static_cast<int> (blocks.size())) { preview->set ({}); return; }
    preview->set (scoreOfBlock (controller, blocks[static_cast<size_t> (index)]));
    if (play)
    {
        controller.audio.play (controller.auditionAlone (blocks[static_cast<size_t> (index)]), 0);
        controller.auditioning = true;
    }
}

void BlocksPanel::insertChosen()
{
    if (chosen < 0 || chosen >= static_cast<int> (blocks.size())) return;
    controller.stop();
    controller.insertGenerated (blocks[static_cast<size_t> (chosen)], false, blocksId);
}

void BlocksPanel::resized()
{
    auto r = getLocalBounds().reduced (10);
    key.setBounds (r.removeFromTop (20));
    r.removeFromTop (6);
    // The kinds, in one row.
    {
        auto line = r.removeFromTop (28);
        const int n = std::max (1, kinds.size());
        const int w = (line.getWidth() - 4 * (n - 1)) / n;
        for (auto* k : kinds)
        {
            k->setBounds (line.removeFromLeft (w));
            line.removeFromLeft (4);
        }
    }
    r.removeFromTop (10);

    // The degrees, four to a row.
    const int perRow = 4, gap = 4;
    const int bw = (r.getWidth() - gap * (perRow - 1)) / perRow;
    const int rows = (degrees.size() + perRow - 1) / perRow;
    auto grid = r.removeFromTop (rows * 50);
    for (int i = 0; i < degrees.size(); ++i)
        degrees[i]->setBounds (grid.getX() + (i % perRow) * (bw + gap), grid.getY() + (i / perRow) * 50, bw, 46);
    r.removeFromTop (8);

    // The settings, then where it goes and the buttons, then the preview -
    // nothing to press along the window's bottom edge (decision 0048).
    const int previewH = std::min (130, std::max (70, (r.getHeight() - 70) / 2));
    settings.setBounds (r.removeFromTop (std::max (60, std::min (settings.contentHeight(), r.getHeight() - previewH - 70))));
    r.removeFromTop (8);
    target.setBounds (r.removeFromTop (20));
    r.removeFromTop (4);
    auto buttons = r.removeFromTop (30);
    const int across = shuffleButton.isVisible() ? 3 : 2;
    const int each = (buttons.getWidth() - 4 * (across - 1)) / across;
    playButton.setBounds (buttons.removeFromLeft (each));
    buttons.removeFromLeft (4);
    if (shuffleButton.isVisible())
    {
        shuffleButton.setBounds (buttons.removeFromLeft (each));
        buttons.removeFromLeft (4);
    }
    insertButton.setBounds (buttons);
    r.removeFromTop (8);
    preview->setBounds (r.withHeight (std::min (r.getHeight(), 130)));
}

void BlocksPanel::changeListenerCallback (juce::ChangeBroadcaster*)
{
    // A new key at the caret makes new blocks.
    const auto ctx = context();
    if (ctx.root != keyRoot || ctx.scale != keyScale) remake();
    juce::String into = "Into: ";
    if (controller.range.active()) into += controller.rangeText();
    else if (const auto* p = controller.caretPartPtr())
    {
        const Tick at = controller.caret;
        const int bar = controller.score.barAt (at);
        const double beat = static_cast<double> (at - controller.score.barStart (bar)) / PPQ + 1.0;
        into += juce::String (p->name) + ", bar " + juce::String (bar + 1) + " beat " + juce::String (beat, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".");
    }
    target.setText (into, juce::dontSendNotification);
    preview->repaint();
}

} // namespace nt
