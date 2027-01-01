# 2027-01-01 - The Blocks engine from where it is edited

Stage 5 of Starting Blocks' shared-code plan, in both apps.

- `tools/sync_engines.sh` takes `sb_engine.lua` from Starting Blocks. It took it
  from Starting Blocks Notation, which only has a copy.
- The engine is now Starting Blocks 2.10's (`10662fb`). Before it was copied,
  10,000 settings chosen at random were put through the adapter with the old
  engine and the new one: every note was the same.
- `tools/try_generators.lua` checks that Random gives two seeds two orders, and
  one seed the same order twice. Starting Blocks 2.10 can keep an order, and an
  engine that always did would have frozen Random here with every other check
  passing. The new check was seen to fail on an engine changed to do that.

Noticed, and left alone: the Blocks toolbox always asks for seed 1
(`BlocksPanel.cpp`), so Random there is one fixed order for each block, with no
way to ask for another. It was so before this. Starting Blocks has Shuffle for it.
