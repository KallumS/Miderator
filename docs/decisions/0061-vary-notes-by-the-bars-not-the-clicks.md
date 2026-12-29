# 0061 - Vary Notes goes by the bars chosen, not the order they were clicked

- **Date:** 2026-12-29
- **Status:** Accepted (Noterator and Miderator alike). Makes 0055 do what
  0051 says.

## Context

0051 decided that Vary Notes uses the bars from the first chosen to the last.
With bars chosen apart in one instrument, the code used the block clicked
last instead: bars 5 and then 2 put a variation of both, squeezed into one
bar, over bar 3; bars 2 and then 5 put it over bar 6.

## Decision

The bars a variation takes are worked out in one place, `variationSpan` in
`Generators.*`, which both apps share, and which placing, auditioning and the
Generate tab's Into line all use: the first bar chosen to the last, or as many
bars after them. The Into line names those bars ("the variation goes in bars
6-9").

## Consequences

- In place of bars 2 and 5, a variation takes bars 3 and 4 as well, as it
  already did across several instruments. The Into line says so first, and
  Undo brings them back.
