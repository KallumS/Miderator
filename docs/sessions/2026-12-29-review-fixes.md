# 2026-12-29 - An outside review's findings fixed

Another service reviewed both apps and reported six problems. All six were
reproduced in both before anything was changed, then fixed with a test each:
exports that could lose the file they replaced, Vary Notes going by the order
bars were clicked, and four in MIDI files (0060, 0061).

Found on the way:

- A file's first key change counted from the start, like its first tempo and
  meter.
- JUCE's `replaceWithData` ignores a failed write, so taking out the delete
  before it was not enough. Saving a project had the same fault in
  `replaceWithText`: on a full disk it put half a project over a whole one and
  said "Saved". It now goes through `replaceFile` too.
- Apple's synth has more outputs than two and refuses to be cut down to them.
  `PluginSynth` gave it a two-channel buffer, so it was handed a null pointer
  for the rest on every block. It now gets a buffer as wide as it asks for.
  The assertion only shows in a Debug build on a Mac, and CI builds Release.
The shared files came from Noterator with the sync script; the controller, the window and `AudioEngine.cpp` were changed by hand.
