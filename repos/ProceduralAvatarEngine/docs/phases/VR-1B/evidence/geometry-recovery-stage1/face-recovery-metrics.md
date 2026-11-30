# Stage 1 — East Asian Male 01 head & face (neutral grey clay)

Host-only. Inputs: MakeHuman CC0 base.obj + macro targets (universal-male-young-averagemuscle-averageweight 1.0, asian-male-young 1.0) + eyes/high-poly proxy positioned by its .mhclo barycentric binding. Renders are neutral grey clay with no texture; every structure visible is geometry.

## Requirement check (geometric evidence)

| Req | Meaning | Evidence | Result |
|---|---|---|---|
| R1 | eye socket is part of base facial geometry | body verts within 30 mm of L eye centre: 663; socket z-extent (depth) 40.3 mm (z -22.6..17.8 mm rel. centre) | PASS |
| R2 | eyelids are modelled geometry, not ellipsoids | base mesh ships joint-l-upperlid (4.0,5.9,28.7 mm rel. eye centre) and joint-l-lowerlid (4.0,-17.4,27.3 mm); front lid rim verts 247 spanning 41.1 mm (palpebral fissure) | PASS |
| R3 | eyeball occupies independent space with correct occlusion | separate two-eye proxy mesh: 532 verts / 510 faces per side (approx. half), median radius 12.1 mm (diameter 24.2 mm); socket body verts inside the eyeball sphere (r < 0.95R): front (lid side, z > centre) 54, behind centre (hidden socket floor) 8, of 663 socket verts; closest front body vertex to the globe centre 6.3 mm (lid inner lining, hidden inside the globe). Face-level: skin faces crossing the globe surface 66 (lid margins resting on the eye), of which any vertex deeper than 0.85R: 19 (deepest crossing vertex 6.3 mm); fully-hidden lining faces 29. Eyeball centre is 17.8 mm behind the lid rim | PARTIAL (hidden intersection: socket-closing faces pass through the globe interior, occluded by the eyeball and lids; no visible poke-through in the clay renders) |
| R4 | sufficient local facial resolution | face region (95 mm around mid-eye) 2909 verts / 2856 faces, mean edge 4.2 mm vs whole body 9.0 mm | PASS |
| R5 | morph targets act on stable local topology | targets only move vertices: 19158 verts / 13378 quads identical before/after; ethnic+gender targets moved 4271 head verts (max 51.5 mm, mean 31.0 mm) | PASS |
| R6 | no fake structure from surface colour | all evidence renders are untextured neutral grey clay; wireframe view shows the eyelid loops and the eyeball grid | PASS (by construction) |

Geometric checks: 4 / 5 PASS. Human clay acceptance of the renders is a separate owner gate.

## Measurements

| Item | Value |
|---|---|
| base mesh | 19158 full verts (13380 body), 13378 body quads, unit scale 0.10 m/unit |
| head joint / neck joint | (0.0000, 0.6575, 0.0469) / (0.0000, 0.5666, 0.0041) m |
| head region | 4271 verts / 4242 faces, mean edge 5.4 mm |
| universal-male-young-average* target | 0 data rows in this data release (empty placeholder: gender/age/muscle/weight are encoded in the ethnic macro targets); moved 0 verts |
| asian-male-young target (ethnic macro, weight 1.0) | 19150 data rows, moved 19150 verts, max 114.1 mm, mean 47.3 mm |
| eye proxy (two eyes, .mhclo bound) | 1064 verts / 1020 faces total, 0 binding rows; L bbox 31.4 x 29.8 x 23.4 mm |
| eye L / R centre | (0.0294, 0.7019, 0.1235) / (-0.0294, 0.7019, 0.1235) m; interpupillary 58.8 mm |
| L/R symmetry | dx 0.000 mm, dy 0.000 mm, dz 0.000 mm (right eye = mirrored proxy) |
| socket L / R | verts 663 / 663, inside eyeball 62 / 62, radial range 6.3..30.0 mm (L) |
| eye-target joint | (4.0, -6.2, 30.4) mm rel. L eye centre (gaze direction hint) |
| neutral (before) eye centre | L (0.0308, 0.7284, 0.1298); head morph displacement max 27.3 mm |

## Renders

`images/after-head-front.png`, `after-head-3q-left.png`, `after-head-profile-left.png`, `after-eyes-3q-left.png`, `after-eye-left-clay.png`, `after-eye-left-wire.png`, `after-eye-left-wireonly.png`, `after-body-front.png`; `before-*` = neutral base (no macro targets, no ethnic target) with the same cameras.

## Build / run

Host tool `pae_face_recovery` (C++17, links `pae_ht` only). Run time 983 ms for the whole pipeline (load + targets + eye binding + 12 renders at 420-960 px + metrics). Exported model: `east-asian-male-01-body-eyes.obj` (20222 verts, 14398 triangles, metres, +y up, origin-centred as the base mesh). This is the HOST software clay renderer (PAE ClayRenderer shading formula), not the Android GLES renderer.
