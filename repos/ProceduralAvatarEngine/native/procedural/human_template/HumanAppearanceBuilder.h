#pragma once

// PAE Human Avatar Demo B (additive): appearance for the pose-driven PAHT human
// (mode-5). Builds eyes / hair / clothing as real geometry (not region recolor)
// and combines them with the skinned body. Reuses FaceGenerator (landmark-driven
// ellipsoid eyes) and the existing materialId shader model (color.w). Attachments
// are weighted to the frozen 22-bone palette (eyes/hair -> BoneHead; clothing
// shells copy body weights). No UBO[22] / 64B packing / JNI / mode-3/4 change.

#include "procedural/human_template/HumanTemplateRigAdapter.h"
#include "procedural/human_template/PAEHumanTemplateFormat.h"

#include <string>

namespace pae::human_template {

struct AppearanceProfile {
    // Skin / hair / cloth / eye / pants colors are uploaded via the existing
    // nativeSetAppearance chain; these flags toggle geometry attachments.
    bool eyes = true;
    bool hair = true;
    bool shirt = true;
    bool pants = true;
    float hairThickness = 0.010f;   // metres, scalp shell offset
    float shirtThickness = 0.007f;
    float pantsThickness = 0.006f;
    float eyeSpacing = 0.95f;
    float eyeSize = 1.0f;
};

struct AppearanceReport {
    long eyeVertices = 0;
    long hairVertices = 0;
    long shirtVertices = 0;
    long pantsVertices = 0;
    long totalVertices = 0;
};

// Augment a dynamic human mesh (body already skinned) with appearance geometry.
// `t` provides per-vertex region labels (render vertex i <-> template vertex i).
// Mutates dyn.mesh in place (appends attachments, recomputes bounds). Additive:
// call AFTER buildDynamicHumanMesh, never inside the static builder (mode-4 safe).
bool applyAppearance(DynamicHumanMesh& dyn, const HumanTemplate& t,
                     const AppearanceProfile& profile, AppearanceReport& report,
                     std::string& error);

} // namespace pae::human_template