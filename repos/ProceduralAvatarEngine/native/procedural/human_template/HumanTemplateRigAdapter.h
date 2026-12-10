#pragma once

// PAE Human Avatar Demo D1 (additive): adapt the stored PAHT human template
// (20-bone PAE HumanRigV2 core + Top-4 weights) into the runtime's frozen
// 22-bone LegacyRigV1 skeleton convention so the EXISTING ML Kit pose chain
// (MotionRuntime / retargetPose / computePose / UBO[22]) can drive it.
//
// This is purely additive: it does not modify LegacyRigV1, UBO[22], the 64B
// vertex packing, the static render-mesh builder, or mode-3/mode-4 defaults.
// The PAHT weights are remapped from PAHT-core bone indices to BoneId indices;
// joint heads come from the PAHT rig (grounded to match the mesh). Skinning
// deformation is rotation about joint heads, independent of bind-frame
// convention, so the translation-only LegacyRigV1 bind is self-consistent.

#include "procedural/MeshData.h"
#include "procedural/human_template/PAEHumanTemplateFormat.h"
#include "skeleton/Skeleton.h"

#include <string>

namespace pae::human_template {

struct DynamicHumanMesh {
    MeshData mesh;          // grounded, weights remapped to BoneId (Top-4)
    Skeleton skeleton;      // 22-bone LegacyRigV1 convention, PAHT proportions
    BodyJoints joints;      // PAHT joint heads (grounded)
    int mappedBones = 0;    // PAHT bones successfully mapped to BoneId
    long weightedVertices = 0;
    float groundOffset = 0.0f; // body ground translation; aux (eyes) needs the same offset

};

// Build a pose-drivable render mesh from a parsed template. Returns false on
// empty topology / mesh failure. Unmapped weight influences are dropped and the
// remaining weights renormalised; a vertex with no mapped influence falls back
// to BoneRoot identity (stays at bind).
bool buildDynamicHumanMesh(const HumanTemplate& t, DynamicHumanMesh& out, std::string& error);

} // namespace pae::human_template