# 0059 - Chords and keys found by Kalibre's finder

- **Date:** 2026-12-24
- **Status:** Accepted. In place of how 0014 cut the chords and found the key; what 0014 says of names and of only naming harmony stands.

## Context

Kalibre's chord and key finding was measured and written again (its decision
0232). This app's reading came from the same family code, so it made the same
mistakes: a tune's passing notes over broken chords made chords of their own.

## Decision

`Source/Core/ChordFinder.*` is Kalibre's file, the same but for its namespace:
a change is made in Kalibre first, scored there, and copied. `Detect.cpp` gives
it each beat's notes as Kalibre does and names what it finds.

- The whole piece is cut at once, a chord to each stretch, in the way that
  explains it best. A change costs something, least on the bar.
- A tune on top tells little; a broken chord's short notes tell more.
- A bass that keeps to one note names the slash; a walking one, the note it
  starts on. C E G A over C is C6, over A it is Amin7.
- The key is told by the chords as well as the notes; a tune by itself by its
  home notes and the note it ends on.

ScaleView's names and scales are unchanged.

## Consequences

Scored on songs made for it (never the ones its settings were chosen with):
72 block chords in every voicing, an 80-bar band arrangement, 24 clips for
their keys, and 150 practice songs with tunes, broken chords and basses.

| | Before | Now |
| --- | --- | --- |
| Block chords wrong | 9 of 72 | 0 |
| Arrangement wrong | 22 of 80 | 4 |
| Practice songs exactly right | 56 % | 87 % |
| Clips' keys right | 20 of 24 | 23 |

(Before: the same method as this app's, as Kalibre had it.)

- 200 bars of 8 parts are still read in 0.02 s.
- `rankKeys` keeps its first and last notes, for its callers; the finder counts
  them itself.

## Alternatives

**Tuning the old weights.** Rejected: beat by beat it can't tell a passing note
from a change of chord, whatever they are.
