cmake_minimum_required(VERSION 3.16)
project(pae_human_template_proof CXX)

# P1-VR-ARCH-1 host-only prototype (chain A). It lives in tools/human-template-poc
# and is NOT referenced by the Android build: it must not touch the Android
# production generator, LegacyRigV1 or the canonical/RenderMesh path.
#
# PAE_REPO points at the engine checkout this folder belongs to (build.ps1
# defaults to the repository root). Only three host evidence helpers are
# compiled from it (ImageWriter, CameraProtocol, ClayRenderer) so the proof uses
# the engine's own PNG writer and fixed seven-view camera protocol. Nothing in
# the engine's native/ tree is modified.

set(PAE_REPO "" CACHE PATH "Path to a ProceduralAvatarEngine checkout (read-only)")
set(PAE_HT_MAKEHUMAN_REPO "" CACHE PATH "Path to the pinned MakeHuman checkout (read-only; required by pae_ht_tests)")
option(PAE_HT_BUILD_TESTS "Build the assert-based host tests" ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT MSVC)
  add_compile_options(-O2 -Wall -Wextra)
endif()

set(PAE_HT_SOURCES
  src/ht_common.cpp
  src/ht_json.cpp
  src/ht_obj.cpp
  src/ht_topology.cpp
  src/ht_target.cpp
  src/ht_measure.cpp
  src/ht_proof.cpp
  src/ht_rig.cpp
  src/ht_template.cpp
  src/ht_render.cpp
)

add_library(pae_ht STATIC ${PAE_HT_SOURCES})
target_include_directories(pae_ht PUBLIC src)

add_executable(pae_ht_pipeline src/pipeline_main.cpp)
target_link_libraries(pae_ht_pipeline PRIVATE pae_ht)

if(PAE_HT_BUILD_TESTS)
  if(NOT PAE_HT_MAKEHUMAN_REPO)
    message(FATAL_ERROR "PAE_HT_MAKEHUMAN_REPO is required when PAE_HT_BUILD_TESTS=ON")
  endif()
  add_executable(pae_ht_tests src/tests_main.cpp)
  target_link_libraries(pae_ht_tests PRIVATE pae_ht)
  enable_testing()
  add_test(NAME pae_ht_tests COMMAND pae_ht_tests
    "${PAE_HT_MAKEHUMAN_REPO}/makehuman/data"
    "${PAE_HT_MAKEHUMAN_REPO}"
    "${CMAKE_CURRENT_BINARY_DIR}/pae_ht_tests-scratch")
endif()

# PAE evidence helpers (read-only use of the engine's host code).
if(PAE_REPO)
  set(PAE_NATIVE "${PAE_REPO}/native")
  add_library(pae_evidence STATIC
    "${PAE_NATIVE}/procedural/shape/ImageWriter.cpp"
    "${PAE_NATIVE}/procedural/shape/CameraProtocol.cpp"
    "${PAE_NATIVE}/procedural/shape/ClayRenderer.cpp"
  )
  target_include_directories(pae_evidence PUBLIC "${PAE_NATIVE}")
  target_compile_definitions(pae_evidence PUBLIC PAE_HT_WITH_PAE_EVIDENCE=1)
  target_link_libraries(pae_ht PUBLIC pae_evidence)

  # WP1 compiler: emits the productized PAHT v3 container. The v3 format module
  # is compiled directly from native/ (same read-only pattern as pae_evidence);
  # it is also part of pae_core for the Android loader and host unit tests.
  add_executable(pae_ht_compiler
    src/wp1_compiler_main.cpp
    "${PAE_NATIVE}/procedural/human_template/PAEHumanTemplateFormat.cpp"
  )
  target_include_directories(pae_ht_compiler PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_ht_compiler PRIVATE pae_ht)

  # WP9 (host-only): PAHT v3 -> OBJ+MTL bridge for the desktop preview.
  add_executable(pae_paeht_obj_export
    src/wp9_paeht_obj_export_main.cpp
    "${PAE_NATIVE}/procedural/human_template/PAEHumanTemplateFormat.cpp"
  )
  target_include_directories(pae_paeht_obj_export PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_paeht_obj_export PRIVATE pae_ht)

  # WP8 Stage1 compiler: Stage1 East Asian Male 01 gray model -> PAHT v3
  # container + sidecar manifest. Asset layout (plan §4.2 option B): body
  # quads in topology (face-corner UV), the two-eye proxy in auxPositions,
  # PAE distance weights over pos+aux; the manifest carries eye faces/UV
  # (aux-relative indices) and input hashes/license. Host-only, additive.
  add_executable(pae_stage1_compiler
    src/wp8_stage1_compiler_main.cpp
    "${PAE_NATIVE}/procedural/human_template/PAEHumanTemplateFormat.cpp"
  )
  target_include_directories(pae_stage1_compiler PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_stage1_compiler PRIVATE pae_ht)

  # WP3 host-only shape study: parameter calibration + named body types.
  add_executable(pae_wp3_shape_study
    src/wp3_shape_study_main.cpp
    "${PAE_NATIVE}/procedural/human_template/PAEHumanTemplateFormat.cpp"
    "${PAE_NATIVE}/procedural/human_template/HumanTemplateLoader.cpp"
  )
  target_include_directories(pae_wp3_shape_study PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp3_shape_study PRIVATE pae_ht)

  # VR-1B-WP3-HOST-01: full parameterization experiment. Reuses PAE's own
  # topology / self-intersection checkers read-only (compiled directly, the
  # pae_evidence pattern); no native/ source is modified.
  set(PAE_WP3_CHECKER_SOURCES
    "${PAE_NATIVE}/procedural/MeshTopology.cpp"
    "${PAE_NATIVE}/procedural/humanoid/canonical/CanonicalTopology.cpp"
  )
  add_executable(pae_wp3_experiment
    src/wp3_experiment_main.cpp
    src/wp3_measure.cpp
    src/wp3_quality.cpp
    "${PAE_NATIVE}/procedural/human_template/PAEHumanTemplateFormat.cpp"
    "${PAE_NATIVE}/procedural/human_template/HumanTemplateLoader.cpp"
    ${PAE_WP3_CHECKER_SOURCES}
  )
  target_include_directories(pae_wp3_experiment PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp3_experiment PRIVATE pae_ht)
  if(WIN32)
    target_link_libraries(pae_wp3_experiment PRIVATE psapi)
  endif()

  add_executable(pae_wp3_tests
    src/wp3_tests.cpp
    src/wp3_measure.cpp
  )
  target_include_directories(pae_wp3_tests PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp3_tests PRIVATE pae_ht)
  add_test(NAME pae_wp3_tests COMMAND pae_wp3_tests)

  # VR-1B WP3-R2 (M1): forward model + bounded inverse parameter solver.
  # The experiment runner is the M1 test vehicle (known-solution recovery,
  # holdout, unreachable, non-additivity, determinism, mesh quality, profiles).
  add_executable(pae_wp3_r2_experiment
    src/wp3_r2_main.cpp
    src/wp3_r2.cpp
    src/wp3_measure.cpp
  )
  target_include_directories(pae_wp3_r2_experiment PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp3_r2_experiment PRIVATE pae_ht)

  # WP4-HOST-RIG-01: PAE-owned Rig V2 + joint resolver + weights + CPU LBS.
  # Reuses PAE's topology / self-intersection checkers read-only (pae_evidence
  # pattern); no native/ source is modified, no Android path is touched.
  set(PAE_WP4_SOURCES
    src/wp4_rig.cpp
    src/wp4_skin.cpp
    src/wp4_weights.cpp
    src/wp4_poses.cpp
    src/wp4_quality.cpp
    src/wp3_quality.cpp
    ${PAE_WP3_CHECKER_SOURCES}
  )
  add_executable(pae_wp4_experiment
    src/wp4_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp4_experiment PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_experiment PRIVATE pae_ht)

  add_executable(pae_wp4_tests
    src/wp4_tests.cpp
    src/wp4_rig.cpp
    src/wp4_skin.cpp
    src/wp4_weights.cpp
    src/wp4_quality.cpp
  )
  target_include_directories(pae_wp4_tests PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_tests PRIVATE pae_ht)
  add_test(NAME pae_wp4_tests COMMAND pae_wp4_tests)

  # M2 deformation-quality improvement: shoulder joint-center offset sweep +
  # extreme-pose flip attribution. Reuses wp4 modules + PAE self-intersection
  # checker read-only; no native/ source modified, no Android, no DQS.
  add_executable(pae_wp4_q2
    src/wp4_q2_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp4_q2 PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_q2 PRIVATE pae_ht)

  # M2-DEFORMATION-QUALITY-TRIAGE-02: whole-body 22-pose region-level defect
  # attribution (flip rate / localized self-int / edge stretch / area ratio /
  # weight purity) + factor classification + DQS-vs-M6 ordering signal.
  add_executable(pae_wp4_triage
    src/wp4_triage_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp4_triage PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_triage PRIVATE pae_ht)

  # M2-SHOULDER-ABDUCTION-DIAG-01: shoulder/axilla deep diagnosis across
  # abduction/flexion poses; worst-edge localization + rigid-vs-blend stretch
  # decomposition + self-int region pairs + weight distribution + joint geometry.
  add_executable(pae_wp4_shoulder_diag
    src/wp4_shoulder_diag_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp4_shoulder_diag PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_shoulder_diag PRIVATE pae_ht)

  # M2-SHOULDER-H1H2-VERIFY-01: scapular/clavicle motion sharing (H1) + pose
  # limit (H2) vs baseline pure-upper_arm abduction; same-pose Before/After
  # axilla edgeMax / self-int. Test-pose input only; production rig unchanged.
  add_executable(pae_wp4_shoulder_h1h2
    src/wp4_shoulder_h1h2_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp4_shoulder_h1h2 PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_shoulder_h1h2 PRIVATE pae_ht)

  # PAE-M2-AXILLA-POSE-CORRECTIVE-PROTOTYPE-01 (H3): Host-only axilla pose-space
  # corrective prototype, independent post-LBS experiment layer. Fixed mask /
  # camera Before/After; single amplitude scan; expanded-neighborhood guard.
  add_executable(pae_wp4_axilla_corrective
    src/wp4_axilla_corrective_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp4_axilla_corrective PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_axilla_corrective PRIVATE pae_ht)

  # M2-AXILLA-SLACK-TOPOLOGY-01 (H4): structured axilla slack topology — uniform
  # 1-level subdivision + local inward-normal rest slack; weights regenerated;
  # fixed-mask Before/After vs original LBS baseline. Host-only experiment.
  add_executable(pae_wp4_axilla_topology
    src/wp4_axilla_topology_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp4_axilla_topology PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_axilla_topology PRIVATE pae_ht)

  # M2 adoption verification: shoulder proximal offset adopted into RigDefinition
  # (v2.2); 9-shape joint sync + full-pose regression vs legacy v2.1.
  add_executable(pae_wp4_adopt
    src/wp4_adopt_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp4_adopt PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_adopt PRIVATE pae_ht)

  # M6 finger geometry refinement research: finger topology measurement +
  # conforming subdivision with weight transfer + fist base-vs-refined study.
  add_executable(pae_wp6_finger
    src/wp6_finger_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp6_finger PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp6_finger PRIVATE pae_ht)

  # M2-POSE-FRAME-AUDIT-01: 22-pose Before/After regression (legacy world-axis
  # formula vs fixed local-unit-axis), per-region metrics + images.
  add_executable(pae_wp4_frame_audit
    src/wp4_frame_audit_main.cpp
    ${PAE_WP4_SOURCES}
  )
  target_include_directories(pae_wp4_frame_audit PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_wp4_frame_audit PRIVATE pae_ht)

  # Geometry & Rendering Recovery, Stage 1: East Asian Male 01 head & face grey
  # clay (MakeHuman CC0 macro targets + eye proxy via .mhclo binding). Host-only.
  add_executable(pae_face_recovery src/wp7_face_recovery_main.cpp)
  target_include_directories(pae_face_recovery PRIVATE "${PAE_NATIVE}")
  target_link_libraries(pae_face_recovery PRIVATE pae_ht)
else()
  message(STATUS "PAE_REPO not set: PNG output and PAE clay cross-check are disabled")
endif()
