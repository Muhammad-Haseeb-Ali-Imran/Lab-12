# Task 10: Playtest Observation and Demonstration Checks

## Playtest Observation
- Started from the broken Engineer plan (`B2 -> A2`, no waits).
- On Tick 2, the telemetry panel highlighted `Runner at B3 | C3 blocked by closed gate | Move retained` and flashed the blocked tile in red on the board.
- The tester immediately saw that the Engineer left the pressure plate too early, clicked **Reset**, inserted a **+ Wait** step for the Engineer (`B2 -> Wait -> A2`), and completed the mission on Tick 4.

## Demonstration Checklist

| Demonstration | Observed Evidence |
|---|---|
| **Pause and step** | Paused the simulation for 5 seconds; the board stayed responsive and the tick counter remained fixed. Clicking **Step** advanced by exactly one tick. |
| **Compare two runs** | Executed the fixed reference plan in both console (`--verify`) and the raylib GUI; robot positions, queue fronts, and the Tick 4 win matched tick by tick. |
| **Change map size** | Generated a 7x7 board, selected a robot, and clicked tiles near the board edges; the highlighted cells matched the clicked coordinates. |
| **Repeat a seed** | Generated a winning replay with Seed 42 (`Win T11`), clicked **Reset**, and re-ran the same plan to reproduce the identical winning outcome. |
