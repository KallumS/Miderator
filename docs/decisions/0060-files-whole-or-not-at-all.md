# 0060 - Files keep what the score has, and are written whole or not at all

- **Date:** 2026-12-29
- **Status:** Accepted (Noterator and Miderator alike). Refines 0007 and the
  file channels of 0023.

## Context

An outside review of both apps found, and tests here confirmed, that an
export could lose the file it was replacing, and that MIDI files lost or
changed music on the way out and back in.

## Decision

**Writing any export, or a project.** The new file is written beside the old one and takes
its place only once every write, the last flush included, has worked. A
cancelled or failed one leaves the old file as it was, and a project that
failed to save is still marked unsaved. The apps do this themselves
(`replaceFile`, and `renderAudio` for WAV): JUCE's
`replaceWithData` and `replaceWithText` use a temporary file too, but do not
look at whether writing it worked, so a full disk would put half a file in
place of a whole one.

**MIDI out.** Every track's End of Track is at the end of the bars exported,
so the silence after the last note is kept, as a loop needs.

**MIDI in.**

- The score is as long as the longest track. Less than a 32nd past a bar line
  adds no bar - some programs close a track a tick late - and silence alone
  never makes more than 10,000 bars.
- Before a file's first tempo, meter or key change it is at 120, in 4/4, in C:
  MIDI's own defaults. The first change used to count from the start.
- A damaged file (a track missing, or cut short, or an event running past its
  track) is refused if no notes could be read, and otherwise opened with a
  warning that some of its music may be missing. Each track is read within
  its own length, so damage in one does not reach the next.
- Format 2 files, which hold separate sequences, are refused.

**Channels in a file.** A file has sixteen channels and no banks. Exports
(MIDI and MusicXML) deal them on their own (`fileChannelsForParts`), with 15
and 16 among them, which playback keeps for the keyboard and previews (0023).
Fifteen pitched parts and the drums each have a channel; the sixteenth pitched
part shares the first's.

## Consequences

- In a score of more than fifteen pitched parts, a program that plays the
  whole file through one MIDI port gives parts on the same channel the same
  sound. Each part is still its own track, so a DAW with an instrument on each
  track is not affected. Several files, or MIDI port messages, would lift the
  limit; both were left out as more than the need, and the README says so.
- A file's channels can differ from the ones playback uses.
