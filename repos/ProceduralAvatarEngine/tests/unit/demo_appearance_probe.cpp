// Demo B diagnostic: verify clothing/hair shell weights + deformation.
#include "procedural/human_template/HumanTemplateLoader.h"
#include "procedural/human_template/HumanTemplateRigAdapter.h"
#include "procedural/human_template/HumanAppearanceBuilder.h"
#include "skeleton/Skinning.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

using namespace pae;

int main() {
    std::ifstream f(PAE_TEMPLATE_ASSET_PATH, std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    human_template::HumanTemplate t;
    std::string err;
    if (!human_template::loadTemplateBytes(bytes, t, err)) { std::printf("load fail: %s\n", err.c_str()); return 1; }
    human_template::DynamicHumanMesh dyn;
    if (!human_template::buildDynamicHumanMesh(t, dyn, err)) { std::printf("dyn fail: %s\n", err.c_str()); return 1; }

    // UV sanity: are body UVs populated (non-zero)?
    {
        long nonzero = 0;
        for (size_t i = 0; i < dyn.mesh.vertices.size(); ++i) {
            const Vec2& uv = dyn.mesh.vertices[i].uv;
            if (uv.x != 0.0f || uv.y != 0.0f) ++nonzero;
        }
        std::printf("UV nonzero=%ld / %zu; sample v0=(%.3f,%.3f) v100=(%.3f,%.3f) v1000=(%.3f,%.3f)\n",
                    nonzero, dyn.mesh.vertices.size(),
                    dyn.mesh.vertices[0].uv.x, dyn.mesh.vertices[0].uv.y,
                    dyn.mesh.vertices[100].uv.x, dyn.mesh.vertices[100].uv.y,
                    dyn.mesh.vertices[1000].uv.x, dyn.mesh.vertices[1000].uv.y);
    }
    std::printf("--- landmarks (%zu) ---\n", t.landmarks.size());
    // Head front profile: max +Z (face forward) per height band -> locate brow/nose/lips.
    {
        Vec3 hmin{1e9f,1e9f,1e9f}, hmax{-1e9f,-1e9f,-1e9f};
        for (size_t i = 0; i < dyn.mesh.vertices.size(); ++i)
            if (t.regions[i] == human_template::Region::Head) {
                const Vec3& p = dyn.mesh.vertices[i].position;
                hmin = Vec3(std::min(hmin.x,p.x),std::min(hmin.y,p.y),std::min(hmin.z,p.z));
                hmax = Vec3(std::max(hmax.x,p.x),std::max(hmax.y,p.y),std::max(hmax.z,p.z));
            }
        const float hy0 = hmin.y, hy1 = hmax.y;
        std::printf("--- head front profile (y, maxZ, x@maxZ) headY=[%.3f,%.3f] ---\n", hy0, hy1);
        for (int b = 0; b < 16; ++b) {
            const float ylo = hy0 + (hy1-hy0)*b/16, yhi = hy0 + (hy1-hy0)*(b+1)/16;
            float mz = -1e9f, mx = 0;
            for (size_t i = 0; i < dyn.mesh.vertices.size(); ++i) {
                if (t.regions[i] != human_template::Region::Head) continue;
                const Vec3& p = dyn.mesh.vertices[i].position;
                if (p.y < ylo || p.y >= yhi) continue;
                if (std::fabs(p.x) > 0.05f) continue;  // central face only
                if (p.z > mz) { mz = p.z; mx = p.x; }
            }
            if (mz > -1e8f) std::printf("  y=%.3f maxZ=%.3f x=%.3f\n", (ylo+yhi)*0.5f, mz, mx);
        }
    }

    int census[13] = {};
    for (size_t i = 0; i < dyn.mesh.vertices.size() && i < t.regions.size(); ++i)
        census[static_cast<int>(t.regions[i])]++;
    std::printf("regions Head=%d Neck=%d Thorax=%d Abdomen=%d Pelvis=%d Shoulder=%d UpperArm=%d Forearm=%d Hand=%d Thigh=%d LowerLeg=%d Foot=%d\n",
                census[0], census[1], census[2], census[3], census[4], census[5],
                census[6], census[7], census[8], census[9], census[10], census[11]);

    std::printf("--- body UpperArm vertex weights (first 3) ---\n");
    int n = 0;
    for (size_t i = 0; i < dyn.mesh.vertices.size() && n < 3; ++i) {
        if (t.regions[i] != human_template::Region::UpperArm) continue;
        const Vertex& v = dyn.mesh.vertices[i];
        std::printf("  v%zu joints=(%u,%u,%u,%u) w=(%.3f,%.3f,%.3f,%.3f)\n", i,
                    v.joints.x, v.joints.y, v.joints.z, v.joints.w,
                    v.weights.x, v.weights.y, v.weights.z, v.weights.w);
        ++n;
    }

    human_template::AppearanceProfile prof;
    human_template::AppearanceReport rep;
    if (!human_template::applyAppearance(dyn, t, prof, rep, err)) { std::printf("appearance fail: %s\n", err.c_str()); return 1; }
    std::printf("appearance eyes=%ld hair=%ld shirt=%ld pants=%ld total=%ld\n",
                rep.eyeVertices, rep.hairVertices, rep.shirtVertices, rep.pantsVertices, rep.totalVertices);

    std::printf("--- shirt shell vertex weights (materialId 2, first 3) ---\n");
    n = 0;
    for (size_t i = 0; i < dyn.mesh.vertices.size() && n < 3; ++i) {
        const Vertex& v = dyn.mesh.vertices[i];
        if (v.color.w != 2.0f) continue;
        std::printf("  v%zu joints=(%u,%u,%u,%u) w=(%.3f,%.3f,%.3f,%.3f)\n", i,
                    v.joints.x, v.joints.y, v.joints.z, v.joints.w,
                    v.weights.x, v.weights.y, v.weights.z, v.weights.w);
        ++n;
    }

    // Deformation: rotate left upper arm 75 deg about Z.
    std::array<Quat, BoneCount> rot{};
    const float half = 75.0f * 3.14159265f / 360.0f;
    rot[BoneLeftUpperArm] = Quat{0.0f, 0.0f, std::sin(half), std::cos(half)};
    const PoseResult pose = computePose(dyn.skeleton, rot);
    const auto skinned = cpuSkinPositions(dyn.mesh, pose.palette);

    // Measure max displacement of body UpperArm vertices vs shirt shell vertices.
    float bodyMax = 0, shirtMax = 0;
    size_t worst = 0;
    for (size_t i = 0; i < dyn.mesh.vertices.size(); ++i) {
        const float d = (skinned[i] - dyn.mesh.vertices[i].position).length();
        if (i < t.regions.size() && t.regions[i] == human_template::Region::UpperArm)
            bodyMax = std::max(bodyMax, d);
        if (dyn.mesh.vertices[i].color.w == 2.0f && d > shirtMax) { shirtMax = d; worst = i; }
    }
    {
        const Vertex& v = dyn.mesh.vertices[worst];
        std::printf("worst shirt v%zu bind=(%.3f,%.3f,%.3f) skinned=(%.3f,%.3f,%.3f) joints=(%u,%u,%u,%u) w=(%.2f,%.2f,%.2f,%.2f)\n",
                    worst, v.position.x, v.position.y, v.position.z,
                    skinned[worst].x, skinned[worst].y, skinned[worst].z,
                    v.joints.x, v.joints.y, v.joints.z, v.joints.w,
                    v.weights.x, v.weights.y, v.weights.z, v.weights.w);
        std::printf("shoulder=(%.3f,%.3f,%.3f) elbow=(%.3f,%.3f,%.3f)\n",
                    dyn.joints.leftShoulder.x, dyn.joints.leftShoulder.y, dyn.joints.leftShoulder.z,
                    dyn.joints.leftElbow.x, dyn.joints.leftElbow.y, dyn.joints.leftElbow.z);
    }
    std::printf("deformation: bodyUpperArmMaxDisp=%.4f m  shirtShellMaxDisp=%.4f m\n", bodyMax, shirtMax);
    // Stray shirt vertices above the neck (y>1.55) indicate generator mis-sizing.
    int stray = 0;
    for (size_t i = 0; i < dyn.mesh.vertices.size(); ++i) {
        const Vertex& v = dyn.mesh.vertices[i];
        if (v.color.w == 2.0f && v.position.y > 1.55f) {
            if (stray < 8) std::printf("  stray shirt v%zu pos=(%.3f,%.3f,%.3f) joints=(%u,%u,%u,%u)\n",
                i, v.position.x, v.position.y, v.position.z, v.joints.x, v.joints.y, v.joints.z, v.joints.w);
            ++stray;
        }
    }
    std::printf("stray shirt vertices above y=1.55: %d\n", stray);
    // Waist coverage: body vertices near the hips should have a garment vertex
    // (shirt mat2 / pants mat5) close by and OUTSIDE them (no exposed skin).
    {
        const float hy = dyn.joints.hips.y;
        int exposed = 0, total = 0;
        float worstGap = 0;
        for (size_t i = 0; i < dyn.mesh.vertices.size(); ++i) {
            const Vertex& b = dyn.mesh.vertices[i];
            if (b.color.w != 0.0f) continue;                 // skin only
            if (std::fabs(b.position.y - hy) > 0.06f) continue;  // waist band
            const float br = std::sqrt(b.position.x * b.position.x + b.position.z * b.position.z);
            if (br > 0.25f) continue;                        // torso core only (exclude hanging arms)
            ++total;
            float best = 1e9f;
            for (size_t k = 0; k < dyn.mesh.vertices.size(); ++k) {
                const Vertex& g = dyn.mesh.vertices[k];
                if (g.color.w != 2.0f && g.color.w != 5.0f) continue;
                const float d = (g.position - b.position).length();
                if (d < best) best = d;
            }
            worstGap = std::max(worstGap, best);
            if (best > 0.05f) ++exposed;
        }
        std::printf("waist skin verts=%d exposed(no garment within 5cm)=%d worstGap=%.3f m\n",
                    total, exposed, worstGap);
        // Shirt/pants vertex y-distribution (are garment sections present at waist?).
        int shirtWaist = 0, pantsWaist = 0;
        float shirtYmin = 1e9f, shirtYmax = -1e9f;
        for (const Vertex& v : dyn.mesh.vertices) {
            if (v.color.w == 2.0f) {
                shirtYmin = std::min(shirtYmin, v.position.y);
                shirtYmax = std::max(shirtYmax, v.position.y);
                if (std::fabs(v.position.y - hy) < 0.06f) ++shirtWaist;
            }
            if (v.color.w == 5.0f && std::fabs(v.position.y - hy) < 0.06f) ++pantsWaist;
        }
        std::printf("shirt y-range=[%.3f,%.3f] shirtWaist=%d pantsWaist=%d (hips.y=%.3f)\n",
                    shirtYmin, shirtYmax, shirtWaist, pantsWaist, hy);
        float bodyR = 0, shirtR = 0, pantsR = 0;
        for (const Vertex& v : dyn.mesh.vertices) {
            if (std::fabs(v.position.y - hy) > 0.06f) continue;
            const float r = std::sqrt(v.position.x * v.position.x + v.position.z * v.position.z);
            if (v.color.w == 0.0f) bodyR = std::max(bodyR, r);
            if (v.color.w == 2.0f) shirtR = std::max(shirtR, r);
            if (v.color.w == 5.0f) pantsR = std::max(pantsR, r);
        }
        std::printf("waist max radius: body=%.3f shirt=%.3f pants=%.3f\n", bodyR, shirtR, pantsR);
    }
    std::printf("joints neck.y=%.3f head.y=%.3f hips.y=%.3f shoulderL=(%.3f,%.3f) elbowL=(%.3f,%.3f)\n",
                dyn.joints.neck.y, dyn.joints.head.y, dyn.joints.hips.y,
                dyn.joints.leftShoulder.x, dyn.joints.leftShoulder.y,
                dyn.joints.leftElbow.x, dyn.joints.leftElbow.y);
    std::printf("RESULT: %s\n", (shirtMax > 0.05f) ? "CLOTHING DEFORMS" : "CLOTHING STATIC (BUG)");
    return 0;
}