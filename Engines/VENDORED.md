# The engines, and where they came from

Everything in these folders except `adapters/` is copied **unchanged** from the
app's own repository (decision 0003). Do not edit them here: fix them there,
then run `tools/sync_engines.sh` and update this table.

| Folder | Repository | Commit | Files |
| --- | --- | --- | --- |
| `good-idea/` | KallumS/Good-Idea | 26330bf | gi_theory.lua, gi_idea.lua |
| `midi-catalogue/` | KallumS/Midi-Catalogue | 950ec3f | mc_theory.lua, mc_orchestra.lua, mc_catalogue.lua |
| `midi-suggester/` | KallumS/Midi-Suggester | bdc3842 | ms_theory.lua, ms_read.lua, ms_harmony.lua, ms_melody.lua |
| `midi-variator/` | KallumS/Midi-Variator | d57d7de | mv_theory.lua, mv_vary.lua |
| `starting-blocks/` | KallumS/Starting-Blocks | 10662fb | sb_engine.lua |

Also vendored: `Source/Core/ScaleModel.h` from KallumS/ScaleView at `084120c`
(unchanged) - the plugin's port of ScaleView Pro's engine at
ScaleView-for-Reaper `f13f8a6` (Pro 1.3.0, which took Starting Blocks' chords
back out as a dictionary: its decision 0011, reversed), diffed against Pro
itself,
Lua 5.4.7 in `ThirdParty/lua` (without lua.c, luac.c and the test files), and
Bravura in `Resources/Fonts`.

**23 December 2026:** all five brought up to date from their `main` with
`tools/sync_engines.sh`. Only `gi_idea.lua` and `sb_engine.lua` had changed: a
variable written and never read, and a function never called, taken out.

**8 November 2026:** `ms_theory.lua` and `mv_theory.lua` are taken from
Midi Suggester `3d5b911` and Midi Variator `4a858ef`, and `ScaleModel.h` from
ScaleView `084120c` - each the removal of ScaleView Pro's Blocks dictionary,
on a branch awaiting merge in its own repository (the other files keep the
commits in the table). Each is byte-identical to its source, and each names
427,776 voicings exactly as Pro 1.3.0 does. Noterator's own Blocks behaviour
is untouched: a chord inserted from Blocks still records its root (0046).


**24 December 2026:** Midi Suggester and Midi Variator again: both find chords
and keys with Kalibre's finder now, as `ChordFinder.*` does here (0059).

**29 December 2026:** ScaleView Pro's 0015 and 0016 are in this copy: a draw
nothing else settles counts up from the key's root, so a chord reads the same
way in every key, and a five- or six-note scale's 3rd and 5th are its own.
`Source/Core/ScaleModel.h` is the plugin's file, byte for byte; `ms_theory.lua`
and `mv_theory.lua` are Midi Suggester's and Midi Variator's (their branches
`claude/scaleview-chord-fixes`), whose scales all have seven notes, so only
0015 changes anything there.

**29 December 2026:** `gi_idea.lua` is Good Idea's `26330bf` (its decision
0033): a note lets go before the same pitch comes again, the same drum twice at
once is one stroke, and bars under a quarter note (3/16, 1/8) are their own
length. An idea number gives the same music otherwise.

**30 December 2026:** `ms_read.lua` is Midi Suggester `a79fddd` (its branch
`claude/review-fixes`): on Auto, a selection that strikes some chords and breaks
others is read as chords, not a melody. `ms_harmony.lua` is `bdc3842`, on the
same branch: splitting a chord never repeats the one beside it. Nothing here
splits chords yet. The other two files are the same at both commits.

**1 January 2027:** `sb_engine.lua` comes from Starting Blocks, where it is
edited, and no longer from Starting Blocks Notation, whose file is itself a
checked copy (its 0022; stage 5 of Starting Blocks' `docs/shared-code-plan.md`).
This one is `10662fb`, version 2.10: an order for Random that can be kept, and a
count of the notes outside MIDI's range. Neither is used here, and Blocks makes
the same notes as before. `tools/try_generators.lua` now checks that two seeds
still give Random two orders.
