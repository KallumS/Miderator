# What Miderator shares with Noterator

Miderator is Noterator with a piano roll (decision 0026). These files are
Noterator's, **byte for byte**, and are never edited here: a fix is made in
Noterator and copied across.

```sh
tools/sync_from_noterator.sh ../Noterator --check   # which differ
tools/sync_from_noterator.sh ../Noterator           # copy them
```

Then build, run every test, render (`MideratorRender demo out.png`), and
update the commit below.

| Noterator commit | Synced |
| --- | --- |
| `1cb4015` | 2026-10-09 (the copy Miderator started from) |
| `270dfb4` | 2026-10-09: `Follow.h` and `TestFollow.cpp` (0033). Merged into Noterator's main |
| `5291bdc` | 2026-10-09: smooth following and `SmoothClock` in `Follow.h`, `Layout::playheadX` in `Engrave.*`, their tests (0034). Merged into Noterator's main |
| `c6f4c8d` | 2026-10-09: `fitToPolyphony` in `Generators.*` and its tests (0036). On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `4c3f3ba` | 2026-10-09: `Orchestrate.*` (new, listed in the sync script and `CMakeLists.txt`), `insertIntoRange` handing several parts to it, `TestOrchestrate.cpp` (0040). On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `42ba147` | 2026-10-09: `insertWhole` and no added parts in `Generators.*` and `Orchestrate.*`, the Generate tab's "Into" line, their tests (0041). On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `b824612` | 2026-10-09: `isSingleLine`, `fitToSpan` filling once, a tune and second voice split in `Orchestrate.*`, the Generate tab's "Into" line, their tests (0042). On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `271bbc7` | 2026-10-09: `addAudition`, every note of a result on a piano for an audition, and its test (0043). On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `cba16c5` | 2026-10-09: Blocks chords keep their root (`ChordRoot`, `nameFromRoot`, `markChordRoot`), the adapter's root, and their tests (0046). On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `5fae0da` | 2026-10-10: `ScaleModel.h` from ScaleView `b34d6f7` - Starting Blocks' chords decide which roots a chord can have (ScaleView Pro `df4ea43`). On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `58b10f1` | 2026-10-10: Midi Suggester `40c14bc` and Midi Variator `417ed44` vendored - their chord readers take ScaleView Pro's Blocks dictionary too. On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `006bd88` | 2026-10-10: `TestDetect.cpp` holds `detectChords'` result before reading it (the Mac read a destroyed temporary). On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `9f5a00f` | 2026-10-10: Blocks offers each chord the inversions it has (0047): Starting Blocks Notation `79b71f4` vendored, the adapter's Inversion menu the chord's own, the lane test over every inversion. On Noterator's branch `ccr-ac8da7d9-3sbl5x` |
| `79321af` | 2026-10-10: the Generate tab keeps every list it made and steps through them with Undo and Redo (0050), `GeneratorPanel.*`. On Noterator's branch `claude/adoring-feynman-bihxp2` |
| `7e4e38d` | 2026-10-10: the Generate tab names the parts chosen (0051), `GeneratorPanel.cpp`. On Noterator's branch `claude/adoring-feynman-bihxp2` |
| `d1c9b2a` | 2026-10-10: no More button in the Generate tab (0052), `GeneratorPanel.*`. On Noterator's branch `claude/adoring-feynman-bihxp2` |
| `72f57c7` | 2026-10-10: the Generate tab says where Vary Notes on several parts goes (0053), `GeneratorPanel.cpp`. On Noterator's branch `claude/adoring-feynman-bihxp2` |
| `3f40a87` | 2026-10-14: the Generate tab's and export's text to Apple's writing guidelines (0054), `GeneratorPanel.*`, `Exporter.cpp`. On Noterator's branch `claude/adoring-feynman-bihxp2` |
| `7539142` | 2026-10-15: the generators' own words (Good Idea's "Kind", title-style values, em dashes) synced from their repositories, `Engines/`, `Tests/TestGenerators.cpp`. On Noterator's branch `claude/adoring-feynman-bihxp2` |
| `4f67cb3` | 2026-10-15: the Generate tab and the settings list follow Apple's guidelines (0048): names for VoiceOver, clicks that leave the keyboard with the roll, a ring when Tab reaches the results, the message under the buttons, errors in `theme::warnText`, Return inserts. Both apps' `Theme.h` now carry what these use. On Noterator's branch `claude/blissful-bohr-lqwr1j` |
| `aeb6a5a` | 2026-10-21: the Generate tab's Put it menu for Vary Notes and its Into line (0055), Good Idea's Voicing starting on Any in the adapter (0056), their test. On Noterator's branch `claude/blissful-bohr-lqwr1j` |
| `dffa6c0` | 2026-10-21: Noterator's two lines of work merged (its PR #9 with 0049-0055): the Generate tab with no More button, Undo's lists, the parts chosen, Vary Notes across parts or in place, Apple's writing guidelines and 0048's keyboard and VoiceOver, `GeneratorPanel.*`. On Noterator's branch `claude/blissful-bohr-lqwr1j` |
| `40e76f3` | 2026-10-22: `AutoCC.*`, the CC7 comment in `Perform.cpp` and the AutoCC tests in `TestScore.cpp` brought up to AutoCC 1.3 (0049 then). On Noterator's branch `claude/autocc-balfe-presets` (PR #11) |
| `110e897` | 2026-11-01: `AutoCC.h`'s comment names AutoCC 1.3's decision by its new number, 0058. On Noterator's branch `claude/festive-shannon-ia27mv` |
| `13656e5` | 2026-11-08: `ScaleModel.h`, `ms_theory.lua` and `mv_theory.lua`, ScaleView Pro's reader with the Blocks dictionary removed. On Noterator's branch `claude/remove-blocks-0011` |
| `ad6b9eb` | 2026-12-29: exports written whole or not at all, `MidiFile.*`, `Perform.*`, `MusicXml.cpp`, `Exporter.*` (0060); `variationSpan` in `Generators.*` and the Generate tab's Into line (0061); their tests; `Engines/VENDORED.md` the same as Noterator's again. On Noterator's branch `claude/review-fixes` |
| `3794695` | 2026-12-29: `replaceFile` in `Exporter.*`, so a project is saved whole or not at all (0060). On Noterator's branch `claude/review-fixes` |
| `b8c5335` | 2026-12-24: `ChordFinder.*` (new, listed in the sync script and `CMakeLists.txt`) and `Detect.*`, Kalibre's chord and key finder, with its tests; Midi Suggester and Midi Variator with it (0059). On Noterator's branch `claude/engines-up-to-date` |
| `7070f2d` | 2026-12-29: Good Idea `26330bf` vendored (its 0033) - no note into the same pitch again, short bars their own length - and its test in `TestGenerators.cpp`. On Noterator's branch `claude/good-idea-fixes` |
| `3f29f10` | 2027-01-01: `sb_engine.lua` from Starting Blocks `10662fb`, where it is edited, by `sync_engines.sh`; `try_generators.lua` checks that Random varies with the seed. On Noterator's branch `claude/engine-from-starting-blocks` |
| `600df1d` | 2027-01-01: Shuffle for Random in Blocks (0062), `BlocksPanel.h`; `BlocksPanel.cpp` and the test changed the same way by hand. On Noterator's branch `claude/blocks-shuffle` |

## Shared

- `Source/Core/` - everything except `Roll.*`
- `Source/Engines/`
- `Engines/` - the engines and their adapters (and `VENDORED.md`, which says
  where the engines came from)
- `Source/App/` - `Exporter.*`, `GeneratorPanel.*`, `SettingsList.*`,
  `AudioEngine.h`, `BlocksPanel.h`
- `Tests/` - `Check.h` and every core test but `TestRoll.cpp`
- `cmake/EmbedLua.cmake`, `tools/try_generators.lua`, `tools/sync_engines.sh`
- `ThirdParty/lua/`

## Miderator's own

Everything else: `Source/Core/Roll.*`, the controller, the tracks, the piano
roll, the workspace and timeline, the toolbar and panels, the theme, the
window, `BlocksPanel.cpp` (its preview), `AudioEngine.cpp` (one name differs),
`Tests/TestRoll.cpp`, `Tests/TestApp.cpp`, `tools/RenderRoll.cpp`, the build,
the CI, the icon and these docs.

## Worth knowing

- A project is the same JSON in both apps: `.miderator` and `.noterator`
  both open in either.
- Two strings in shared files still say Noterator: the project format's own
  name (`"format": "noterator"`, which must stay so the apps read each
  other's files) and the `<software>` line in exported MusicXML.
