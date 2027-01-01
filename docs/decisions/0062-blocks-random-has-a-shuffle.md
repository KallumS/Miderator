# 0062 - Random in Blocks keeps its order until Shuffle

- **Date:** 2027-01-01
- **Status:** Accepted (Noterator and Miderator alike)

## Context

An arpeggio or a run in the Blocks tab can go in a Random direction. The panel
always asked the engine for seed 1, so Random was one fixed order for each
block, and there was no way to ask for another. Starting Blocks has a Shuffle
button for this (its 0012).

## Decision

A **Shuffle** button between Play and Insert, there only while the direction is
Random. It deals new orders until the chosen block changes, and plays it.
Until it is pressed again the order stays, whatever else is changed and then
changed back.

- The seed belongs to the panel (`BlocksPanel::seed`), which hands it to
  `generate` as the Generate tab does. It starts at 1, so the first order is
  the one there always was.
- Every degree is dealt again, not only the chosen one: one seed, one set.
- The engine's own `seed` and `shuffle` are not used. They keep an order inside
  the engine's state, where the adapter would need a new call to reach them.

## Alternatives considered

- **A new order every time the blocks are made**: they are made again when any
  setting or the key changes, so an order you liked would be lost by touching
  the octave. That is what Starting Blocks did before its 0012.
- **Shuffle beside the Direction menu**, as in Starting Blocks: the menus here
  are drawn from what the adapter says it has, the same for every generator.
  A button among them would be the one exception.

## Consequences

- The order is not saved with the score or kept between launches, as none of the
  Blocks settings are. What was inserted is notes, and stays.
- Shuffle is not a step in Undo. An order that was passed over is gone.
