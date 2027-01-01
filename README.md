# Miderator

A Mac app that writes music with you, on a piano roll. Most of the music
comes from the family's generators - **Generate Notes** (Good Idea) first,
**Suggest Notes** (Midi Suggester) for ideas around what you have, **Vary
Notes** (Midi Variator) to change it, and **Starting Blocks** as a toolbox of
chords, arpeggios, runs and intervals - and lands as MIDI notes on a piano
roll you can edit, play and export, the way Cubase and Ableton show them.

Miderator is [Noterator](https://github.com/KallumS/Noterator) with the
notation taken out and a piano roll put in. Everything else - the
generators, the ensembles, the instruments, the sound, the files - is
Noterator's, and the two open each other's projects.

![Generate Notes filling four bars of a string quartet, the second violin in the piano roll](docs/piano-roll.png)

## What it does

- **Tracks and a piano roll.** Every instrument is a track along the top,
  its notes drawn small in its bars. Click a track and its notes open in the
  piano roll below: a keyboard down the side, each note a bar as long as it
  sounds, the other instruments shown faintly behind, and how hard each note
  is played in the Velocity lane underneath.
- **Generators built in.** Drag across some bars in the tracks, choose a
  generator, press Generate, click a result to hear it, press Insert: the
  music fills exactly those bars. Choose several parts and it is
  orchestrated: in each section the tune goes to the top instrument, the bass
  to the bottom one (the double bass an octave under the cellos), the chord's
  other notes to the ones between, each moving as little as it can - choose a
  whole orchestra and every part plays. Choose nothing and it is
  shared across every part from the cursor's bar; choose bars of one part and
  all of it goes there. A tune on its own goes to one part, and chosen bars
  are filled once - never repeated, never past their end. Every instrument gets only what it can play: a
  violin never gets chords, only their top line.
- **Starting Blocks as a toolbox.** Pick a chord, arpeggio, run or interval;
  every degree of the key is a button. Click one to see and hear it, Insert
  to put it at the cursor - then the next one goes after it.
- **Edit it like a DAW.** Click a note to hear it, drag it to move it, drag
  its end to make it longer, Alt-drag to copy it, double-click to draw one -
  or switch to the Draw tool. Everything snaps to a grid you choose, from a
  bar down to a 1/32, with triplets. Quantise pulls notes onto the grid.
- **Play it in.** Turn on Step input and play a MIDI keyboard: each note
  goes in at the cursor, one grid step long, and the cursor moves on.
- **Start from an ensemble.** New offers small groups, whole orchestral
  sections, a chamber or full orchestra, and a big band - every instrument
  with a sound of its own.
- **It knows the instruments.** Beside the keys, a bracket shows each
  instrument's range, thick where it sounds best. Notes it cannot play turn
  red, notes outside where it sounds best turn grey, and a chord on a
  one-line instrument, a run faster than it can play or a leap too wide get
  a red corner - hover over a note to see why.
- **Chords and scales on the timeline.** Two lanes along the top name the
  chords and the scale as you write. Click a chord to hear it.
- **Hear it.** Plays through the General MIDI orchestra built into macOS - no
  sounds to install - with AutoCC's swells on strings, wind and brass.
- **Follow the music.** While it plays, the tracks and the roll scroll
  smoothly along with it, the playhead a third of the way across so you see
  what is coming. Or turn a page at a time, or keep the view still (the
  **Follow** button, or **F**).
- **Take it with you.** Export the whole song or the chosen bars as MIDI
  (with all four AutoCC lanes, for sample libraries), as MusicXML for
  Dorico, Sibelius, MuseScore or Finale, or as WAV audio. Open or drop in a
  MIDI or MusicXML file to bring one in.
- **Dark**, as a DAW is, or light if you prefer (**File** > **Light Theme**).

![The light look, with the Blocks toolbox](docs/piano-roll-light.png)

### What each file keeps

| | Keeps | Leaves out |
| --- | --- | --- |
| **Project** (.miderator) | Everything | - |
| **MIDI** | Notes, tempo, time and key signatures, instruments, all four AutoCC lanes, silence at the end; **muted parts too** | Mute and solo |
| **MusicXML** | The song as notation, muted parts too | AutoCC |
| **WAV** | What you hear: mute and solo count | - |

A MIDI file has 16 channels: one for drums and 15 for everything else. In a
song with more than 15 pitched parts, some share a channel. Each part is still
on its own track, so give each track its own instrument in your DAW; a player
that sends the whole file to one synth will play parts on a shared channel
with the same sound.

## Installing on a Mac

The app is built automatically on GitHub every time the code changes.

1. Open the repository's **Actions** tab on GitHub, click the latest green
   **Build** run, and download **Miderator-macOS** under *Artifacts*. (Once a
   version is tagged, it is also under **Releases**.)
2. Unzip it and open `Miderator-macOS.dmg`. Drag Miderator into Applications.
3. The first time only, **right-click** Miderator in Applications and choose
   **Open**. macOS asks because the app is not yet signed with an Apple
   Developer certificate. If it says the app is "damaged", see
   [docs/INSTALL-MAC.txt](docs/INSTALL-MAC.txt) - it is one line in Terminal.

It needs a Mac with Apple silicon (M1 or later).

### Or build it on your own Mac

`build-mac.command`, at the top of the code, builds Miderator on your Mac and puts
it in Applications - no GitHub build needed.

1. Once: install [Homebrew](https://brew.sh) (copy its one line into
   Terminal). The script installs everything else itself, and offers
   Apple's Command Line Tools if they are missing.
2. Download the code (the green **Code** button, then **Download ZIP**),
   unzip it, and keep `build-mac.command` somewhere handy, such as the
   Desktop.
3. Double-click it (the first time: right-click, **Open**, **Open**). Press
   Return for the latest version, or type a branch name to try one before
   it is merged. The first build takes 10 to 30 minutes; later ones are
   quicker.

Each run fetches the newest code into `~/Developer/Miderator`, so the same file
keeps working for every future version.

## Using it

| | |
| --- | --- |
| Start a song | **File** > **New**: a small group, a whole orchestral section, a chamber or full orchestra, or a big band |
| Bring music in | **File** > **Open**, or drop a MIDI, MusicXML or project file on the window |
| Show a part in the piano roll | click its name in the tracks (**Alt+Up/Down** for the next) |
| Choose bars | click a bar in a track; drag across bars and tracks for more; drag along the Chords lane for every part; **Esc** lets go |
| Generate | **Generate** tab: choose a generator, **Generate**, click a result to hear it, **Insert** - into the chosen bars, or the part in the roll |
| Every instrument at once | **Esc** lets go of everything - notes, bars and the instrument - so the next idea goes to every part (a single melody to the top one); click a name to choose one again |
| Lost an idea? | **Cmd+Z** after a **Generate** brings back the ideas listed before it; **Shift+Cmd+Z** goes forward again |
| Several instruments | **Cmd**-click names to add or take away one; **Shift**-click to choose every one in between; **Cmd+A** chooses every instrument (press it again for every note too). An idea goes to the instruments chosen, a single melody to the first chosen |
| Bars here and there | **Cmd**-click (or Cmd-drag) bars to add them to the chosen bars; each block is filled on its own |
| Vary Notes | **Put it**: **After the Selection** (the original stays) or **In Place of the Selection** (the variation replaces it) |
| Blocks | **Blocks** tab: choose a kind, click a degree to see and hear it, **Insert** at the cursor; with the direction on Random, **Shuffle** for another order |
| Draw notes | double-click the roll, or **D** for the Draw tool: click to draw, drag to make it longer, click a note to delete it |
| Select | click a note; **Shift**-click for more; drag on empty space to lasso |
| Change notes | drag to move, drag an end to stretch, **Alt**-drag to copy; **Up/Down** a semitone, **Shift+Up/Down** an octave; **Delete** |
| The grid | **1-6** a bar down to 1/32, **T** triplets, **Snap** on or off, **Q** quantise |
| Velocity | drag across the Velocity lane under the roll |
| Play it in | **R** (or **File** > **Step input**), then play a MIDI keyboard |
| Hear | **Space** plays from bar 1; **Shift+Space** (or **Play**) plays from the cursor - click the bar numbers or a note to move it |
| Start and end | **\|◀** beside Play (or **Home**) goes back to bar 1; **▶\|** (or **End**) to the end of the music |
| Follow the music | **Follow** (or **F**) scrolls along with the music as it plays, the playhead a third of the way across; switch it off to keep the view still. To turn a page at a time instead: **Play** menu, **Turn a Page at a Time** |
| Take it out | **File** > **Export**: the song or the chosen bars as MIDI, MusicXML or WAV |
| Undo | **Cmd+Z**, **Shift+Cmd+Z**, or **File** > **Undo** |
| Start again | **Clear All** (toolbar, right) takes every note out of every part and keeps the parts; it asks first, and **Cmd+Z** brings them back |
| Without the mouse | **Tab** and **Shift+Tab** go through every button and menu (the one reached has a light ring), **Space** or **Return** presses it, **Esc** goes back to the roll; **Cmd+1, 2, 3** the Generate, Blocks and Parts tabs |
| Larger | **View** > **Interface Size**: 125%, 150%, 175% or 200% |
| All the keys | **H** |

The **Parts** tab adds and removes instruments, and shows what each one can
do. **File** > **Song Settings** sets the title, tempo, time signature, key,
bars and sound.

## Apple's guidelines

The window follows Apple's Human Interface Guidelines (decision 0048): text
clear enough to read (7:1), the Mac's **Increase Contrast** and **Reduce
Motion** settings respected, every control reachable from the keyboard and
named for VoiceOver, nothing important along the bottom edge of the window,
and the Mac's own alerts. [docs/apple-hig-review.md](docs/apple-hig-review.md)
goes through every page of the guidelines: what changed, what was already
so, and what is not done yet.

![The window: the status line under the toolbar, Play reached with the Tab key](docs/window.png)

## Where it is going

Next, roughly in order:

- CC lanes you can draw on, under the roll beside the velocity lane, seeded
  by AutoCC;
- articulations, and articulation switching for sample libraries;
- VST3 and CLAP instruments per part, and SoundFonts through the Mac's synth;
- real-time recording from a MIDI keyboard;
- Windows.

## For developers

```sh
# the core and its tests: no JUCE, seconds
cmake -B build-core -G Ninja -DMIDERATOR_BUILD_APP=OFF && cmake --build build-core
ctest --test-dir build-core --output-on-failure

# the generators, outside the app
lua5.4 tools/try_generators.lua

# everything: the app and the PNG renderer (downloads JUCE)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build
./build/MideratorRender_artefacts/Release/MideratorRender demo roll.png
```

[CLAUDE.md](CLAUDE.md) is the working guide, [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
the shape of it and every big decision, [docs/decisions](docs/decisions/README.md)
the reasons in full, [docs/SHARED.md](docs/SHARED.md) what is shared with
Noterator, and [docs/NEXT-SESSION.md](docs/NEXT-SESSION.md) the prompt to
carry on in a new session.

## Credits

- The generators are KallumS's Good Idea, Midi Catalogue, Midi Suggester, Midi
  Variator and Starting Blocks; chord naming is ScaleView's; AutoCC's curves
  are AutoCC's; everything underneath the piano roll is Noterator's.
- [Lua](https://www.lua.org) 5.4, MIT. [JUCE](https://juce.com) 8.
