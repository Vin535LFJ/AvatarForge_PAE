# Geometry & Rendering Recovery — Stage 1: East Asian Male 01 head & face (grey clay)

Scope: head/face geometry only, neutral grey clay, host-only. No Android, no PAHT v3 / 64B / LegacyRigV1 / UBO[22] / JNI change. Not committed.

## Result in one line

A recognisable human head with real eye sockets, eyelids that wrap separate eyeballs, nose with ala/nostrils, lips, ears and jaw — produced from MakeHuman CC0 data (pinned `a8bc2d54`) by PAE's own host tool, rendered as untextured grey clay. Geometric checks: **R1, R2, R4, R5 PASS; R3 PARTIAL** (hidden socket-closing faces pass through the globe interior; no visible poke-through in the renders). **Owner clay acceptance is still pending** — that gate is yours.

Key evidence (same camera, before = neutral base without the ethnic macro target and without eyeballs):

| view | before | after |
|---|---|---|
| head front | `images/before-head-front.png` | `images/after-head-front.png` |
| head 3/4 | `images/before-head-3q-left.png` | `images/after-head-3q-left.png` |
| eye close-up | `images/before-eye-left-clay.png` | `images/after-eye-left-clay.png` / `after-eye-left-wire.png` / `after-eye-left-wireonly.png` |
| profile / both eyes / full body | — | `after-head-profile-left.png`, `after-eyes-3q-left.png`, `after-body-front.png` |

Deterministic render checks: all 12 images non-blank (coverage 11–75 %); before/after pixel hashes differ in every view (macro target visibly reshapes the head); clay / wire-overlay / wire-only close-ups are three distinct images.

## What was built

`tools/human-template-poc/host/src/wp7_face_recovery_main.cpp` (target `pae_face_recovery`, links `pae_ht` only):

1. Load full `base.obj` (19,158 verts incl. helper/joint groups) via the existing host reader.
2. Apply the macro shape target `targets/macrodetails/asian-male-young.target` at weight 1.0 (0-based ids, deltas in mesh units → scaled ×0.1 like `ht_proof`). `universal-male-young-averagemuscle-averageweight.target` has **0 data rows** in this data release — gender/age/ethnicity are encoded in the ethnic macro targets; muscle/weight are not part of "Male 01".
3. Position both eyeballs from `eyes/high-poly/high-poly.mhclo`: each proxy vertex = barycentric combination of 3 base-mesh vertices (`helper-l/r-eye`) + offset. The proxy is a **two-eye mesh (1064 verts / 1020 faces)** bound to both eye helpers, so it follows the deformed head automatically. Index base is 0 (verified: row ids land exactly on `helper-l-eye` 14598..14669).
4. Render with PAE's ClayRenderer formula; `ht_render` gained an **opt-in `RenderSurface::smoothShading`** (area-weighted vertex normals + Gouraud). Default off → all existing evidence images are byte-identical.
5. Metrics + OBJ export + 12 renders.

## Requirement check (from `evidence/geometry-recovery-stage1/face-recovery-metrics.md`)

| Req | Evidence | Result |
|---|---|---|
| R1 socket part of base geometry | 663 body verts within 30 mm of the L eye centre; socket z-extent 40.3 mm (−22.6…+17.8 mm) | PASS |
| R2 lids are geometry, not ellipsoids | base mesh ships `joint-l-upperlid` (+5.9 mm above centre) and `joint-l-lowerlid` (−17.4 mm); 247 front lid-rim verts spanning 41 mm | PASS |
| R3 eyeball independent, correct occlusion | separate proxy, median radius 12.1 mm (Ø 24.2 mm), centre 17.8 mm behind the lid rim; **66 skin faces cross the globe surface (lid margins), 19 reach deeper than 0.85 R (deepest 6.3 mm); 29 fully hidden lining faces** | PARTIAL — hidden intersection, no visible poke-through in renders |
| R4 local facial resolution | face region (95 mm) 2909 verts / 2856 faces, mean edge 4.2 mm vs body 9.0 mm | PASS |
| R5 stable morph topology | 19,158 verts / 13,378 quads identical before/after; macro target moved 4,271 head verts (max 51.5 mm, mean 31.0 mm) | PASS |
| R6 no fake structure from colour | all evidence is untextured grey clay; wireframe shows eyelid loops + eyeball grid | PASS (by construction) |

Also: L/R eye centres mirrored (interpupillary 58.8 mm, dy = dz = 0).

## Deliverables / files

- Modified model: `evidence/geometry-recovery-stage1/east-asian-male-01-body-eyes.obj` (20,222 verts / 14,398 faces, metres, +y up, origin-centred like the base mesh; body + both eyeballs). Regenerate: `pae_face_recovery.exe --data <mh>/makehuman/data --repo <mh> --out <dir>`.
- Renders: 12 PNG (losslessly recompressed 15.9 MB → 0.86 MB, pixel round-trip verified).
- Metrics + logs: `face-recovery-metrics.md`, `face-recovery.log`, `recompress.log`.
- Code: `wp7_face_recovery_main.cpp` (new), `CMakeLists.txt` (+target), `ht_render.h/.cpp` (+opt-in smooth shading, default off).

## Build / performance

Host build zero warnings (`build.ps1`, Cygwin gcc, C++17). Whole pipeline (load + target + eye binding + 12 renders up to 640×800 + metrics + OBJ) runs in **983 ms** on the host; the exported OBJ is 1.06 MB. Software renderer only — this proves geometry, not GLES rendering.

## Remaining visual defects (honest)

1. **Owner clay acceptance not yet given** — this is the gate for Stage 1.
2. The base mesh's socket-closing surface intersects the eyeball (hidden). If a clean model is wanted later, delete the fully-hidden lining faces (29) — a mesh operation, not done in this stage.
3. "Male 01" is currently only the **ethnic macro target**; no individual face parameters (head shape, nose, chin, cheek targets exist in the asset and can be added as a named profile once you accept the base).
4. Faceting in the flat-shaded views is the software renderer; smooth-shaded views show the form. No texture, hair, clothing or lighting work was done (deliberately — Stage 3).
5. Dynamic quality (M2) is untouched: a better-looking static head does not change `M2_DEFORMATION_QUALITY = TECHNICAL PARTIAL`.

## Next step

You look at `after-head-3q-left.png` and `after-eye-left-wire.png`. If the clay head is accepted as the Male 01 base, Stage 1 continues with named face-profile targets; if not, the specific defects you name drive the fix. Stage 2 (body) starts only after Stage 1 is signed.
