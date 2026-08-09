# Map symbols and fixtures

Map cells are 20 by 23 VGA pixels. A cell can contain terrain, floor items or fixtures, fields, and an actor; the renderer draws the highest-priority visible layer. Walls and rubble come from `VGATERR`; fixtures come from `VGAPIC`. All images below are direct lossless SVG transcriptions of those resources.

The floor has several visually varied rubble/floor tiles selected when a level is generated. Closed doors block movement and sight; `o` opens or closes an adjacent door, and locked doors may require the appropriate held lock tool. Concealed fixtures and traps are revealed with `s`.

| Picture | Fixture family | Variants | Gameplay role |
|---|---|---|---|
| <img src="../assets/player-guide/map/fixture-00-fungus.svg" width="60" height="69" alt="fungus"> | fungus | ickey fungus, blue fungus, grey fungus, spotted fungus, yellow fungus | — |
| <img src="../assets/player-guide/map/fixture-01-plant.svg" width="60" height="69" alt="plant"> | plant | cactus, palmtree fragment, branch of leaves, peyote button, sprig of poison ivy, jimsonweed | — |
| <img src="../assets/player-guide/map/fixture-02-floor.svg" width="60" height="69" alt="floor"> | floor | floor, room floor | — |
| <img src="../assets/player-guide/map/fixture-03-wall.svg" width="60" height="69" alt="wall"> | wall | wall, boundry wall, low wall | — |
| <img src="../assets/player-guide/map/fixture-04-door.svg" width="60" height="69" alt="door"> | door | paneled door, grated door, solid core door, swinging door | door, not drawn as a loose object |
| <img src="../assets/player-guide/map/fixture-05-downstairs.svg" width="60" height="69" alt="downstairs"> | downstairs | downstairs, winding staircase down, tunnel down, manhole cover | door, not drawn as a loose object |
| <img src="../assets/player-guide/map/fixture-06-upstairs.svg" width="60" height="69" alt="upstairs"> | upstairs | upstairs, winding staircase up, tunnel up, manhole cover | door, not drawn as a loose object |
| <img src="../assets/player-guide/map/fixture-07-debris.svg" width="60" height="69" alt="debris"> | debris | broken stick, filthy rag, empty bag, beer can, pile of coffee grounds, cigarette butt, dusty bone, broken crockery, pile of garbage, yellow snowball | — |
| <img src="../assets/player-guide/map/fixture-08-wall.svg" width="60" height="69" alt="wall"> | wall | wall, boundry wall, low wall | — |
| <img src="../assets/player-guide/map/fixture-09-rubble.svg" width="60" height="69" alt="rubble"> | rubble | pile of rubble, pile of bricks | — |

## Terrain tiles

| Picture | Meaning |
|---|---|
| <img src="../assets/player-guide/map/terrain-00-floor-variation-1.svg" width="60" height="69" alt="floor variation 1"> | floor variation 1 |
| <img src="../assets/player-guide/map/terrain-01-floor-variation-2.svg" width="60" height="69" alt="floor variation 2"> | floor variation 2 |
| <img src="../assets/player-guide/map/terrain-02-floor-variation-3.svg" width="60" height="69" alt="floor variation 3"> | floor variation 3 |
| <img src="../assets/player-guide/map/terrain-03-floor-variation-4.svg" width="60" height="69" alt="floor variation 4"> | floor variation 4 |
| <img src="../assets/player-guide/map/terrain-04-rubble.svg" width="60" height="69" alt="rubble"> | rubble |
| <img src="../assets/player-guide/map/terrain-05-stone-wall.svg" width="60" height="69" alt="stone wall"> | stone wall |
