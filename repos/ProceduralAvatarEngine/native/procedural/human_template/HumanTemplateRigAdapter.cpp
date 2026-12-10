#include "procedural/human_template/HumanTemplateRigAdapter.h"

#include "procedural/human_template/BaseHumanRenderMeshBuilder.h"

#include <array>
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

namespace pae::human_template {

namespace {

// PAHT HumanRigV2 core bone name -> frozen LegacyRigV1 BoneId. The 20 core
// bones fit inside the 22-slot palette; LeftToe/RightToe have no PAHT driver.
int boneIdForName(const std::string& n) {
    static const std::map<std::string, int> kMap = {
        {"root", BoneRoot}, {"spine05", BoneHips}, {"spine03", BoneSpine},
        {"spine01", BoneChest}, {"neck01", BoneNeck}, {"head", BoneHead},
        {"clavicle.L", BoneLeftShoulder}, {"upperarm01.L", BoneLeftUpperArm},
        {"lowerarm01.L", BoneLeftLowerArm}, {"wrist.L", BoneLeftHand},
        {"clavicle.R", BoneRightShoulder}, {"upperarm01.R", BoneRightUpperArm},
        {"lowerarm01.R", BoneRightLowerArm}, {"wrist.R", BoneRightHand},
        {"upperleg01.L", BoneLeftUpperLeg}, {"lowerleg01.L", BoneLeftLowerLeg},
        {"foot.L", BoneLeftFoot},
        {"upperleg01.R", BoneRightUpperLeg}, {"lowerleg01.R", BoneRightLowerLeg},
        {"foot.R", BoneRightFoot},
    };
    auto it = kMap.find(n);
    return it != kMap.end() ? it->second : -1;
}

// H5 (Demo axilla专项): widen the arm/torso skin-weight transition band around
// the shoulders. The 02c diagnosis showed rigid > blend at the axilla boundary,
// so additional blending reduces the worst-edge stretch under abduction (host
// probe: 12.3x -> 8.3x, arm raise preserved). Updates are confined to a sphere
// around each shoulder so elbow/knee/hand weights stay sharp. Additive runtime
// smoothing of the remapped weights; the PAHT asset and its weights are untouched.
void diffuseAxillaWeights(MeshData& mesh, const BodyJoints& j) {
    const size_t n = mesh.vertices.size();
    std::vector<std::vector<int>> adj(n);
    auto add = [&](int a, int b) {
        if (std::find(adj[a].begin(), adj[a].end(), b) == adj[a].end()) adj[a].push_back(b);
        if (std::find(adj[b].begin(), adj[b].end(), a) == adj[b].end()) adj[b].push_back(a);
    };
    for (size_t k = 0; k + 2 < mesh.indices.size(); k += 3) {
        add(mesh.indices[k], mesh.indices[k + 1]);
        add(mesh.indices[k + 1], mesh.indices[k + 2]);
        add(mesh.indices[k + 2], mesh.indices[k]);
    }
    std::vector<bool> active(n, false);
    const float r2 = 0.20f * 0.20f;
    for (size_t i = 0; i < n; ++i) {
        const Vec3& p = mesh.vertices[i].position;
        if ((p - j.leftShoulder).dot(p - j.leftShoulder) < r2 ||
            (p - j.rightShoulder).dot(p - j.rightShoulder) < r2)
            active[i] = true;
    }
    const float alpha = 0.5f;
    for (int iter = 0; iter < 16; ++iter) {
        const std::vector<Vertex> old = mesh.vertices;
        for (size_t i = 0; i < n; ++i) {
            if (!active[i] || adj[i].empty()) continue;
            std::map<int, float> acc;
            const Vertex& v = old[i];
            acc[v.joints.x] += (1.0f - alpha) * v.weights.x;
            acc[v.joints.y] += (1.0f - alpha) * v.weights.y;
            acc[v.joints.z] += (1.0f - alpha) * v.weights.z;
            acc[v.joints.w] += (1.0f - alpha) * v.weights.w;
            const float na = alpha / adj[i].size();
            for (int nb : adj[i]) {
                const Vertex& u = old[nb];
                acc[u.joints.x] += na * u.weights.x;
                acc[u.joints.y] += na * u.weights.y;
                acc[u.joints.z] += na * u.weights.z;
                acc[u.joints.w] += na * u.weights.w;
            }
            std::vector<std::pair<float, int>> sorted;
            for (auto& kv : acc) sorted.push_back({kv.second, kv.first});
            std::sort(sorted.begin(), sorted.end(),
                      [](const auto& a, const auto& b) { return a.first > b.first; });
            std::array<int, 4> jj{0, 0, 0, 0};
            std::array<float, 4> ww{0, 0, 0, 0};
            float sum = 0;
            for (int k = 0; k < 4 && k < (int)sorted.size(); ++k) {
                jj[k] = sorted[k].second; ww[k] = sorted[k].first; sum += ww[k];
            }
            const float inv = sum > 1e-8f ? 1.0f / sum : 0.0f;
            Vertex& out = mesh.vertices[i];
            out.joints = U16Vec4((uint16_t)jj[0], (uint16_t)jj[1], (uint16_t)jj[2], (uint16_t)jj[3]);
            out.weights = Vec4(ww[0] * inv, ww[1] * inv, ww[2] * inv, ww[3] * inv);
        }
    }
}

} // namespace

bool buildDynamicHumanMesh(const HumanTemplate& t, DynamicHumanMesh& out, std::string& error) {
    out = DynamicHumanMesh{};
    out.groundOffset = 0.0f;
    MeshData mesh;
    StaticRenderMeshReport report;
    if (!buildStaticRenderMesh(t, mesh, report, error)) return false;

    // Ground the body (same convention as the static mode-4 path).
    const float groundOffset = -mesh.bounds.min.y;
    Aabb grounded;
    for (Vertex& v : mesh.vertices) {
        v.position.y += groundOffset;
        grounded.expand(v.position);
    }
    mesh.bounds = grounded;
    out.groundOffset = groundOffset;

    // Index PAHT rig bones by name; helpers to read grounded joint positions.
    std::map<std::string, const RigBone*> byName;
    for (const RigBone& b : t.rig.bones) byName[b.name] = &b;
    auto head = [&](const std::string& n) -> Vec3 {
        auto it = byName.find(n);
        if (it == byName.end()) return Vec3{};
        const D3& h = it->second->head;
        return Vec3(static_cast<float>(h.x), static_cast<float>(h.y) + groundOffset, static_cast<float>(h.z));
    };
    auto tail = [&](const std::string& n) -> Vec3 {
        auto it = byName.find(n);
        if (it == byName.end()) return Vec3{};
        const D3& tl = it->second->tail;
        return Vec3(static_cast<float>(tl.x), static_cast<float>(tl.y) + groundOffset, static_cast<float>(tl.z));
    };

    BodyJoints j;
    j.root = head("root");
    j.hips = head("spine05");
    j.spine = head("spine03");
    j.chest = head("spine01");
    j.neck = head("neck01");
    j.head = head("head");
    j.leftShoulder = head("upperarm01.L");
    j.leftElbow = head("lowerarm01.L");
    j.leftWrist = head("wrist.L");
    j.leftHand = tail("wrist.L");
    j.leftHip = head("upperleg01.L");
    j.leftKnee = head("lowerleg01.L");
    j.leftAnkle = head("foot.L");
    j.leftToe = tail("foot.L");
    j.rightShoulder = head("upperarm01.R");
    j.rightElbow = head("lowerarm01.R");
    j.rightWrist = head("wrist.R");
    j.rightHand = tail("wrist.R");
    j.rightHip = head("upperleg01.R");
    j.rightKnee = head("lowerleg01.R");
    j.rightAnkle = head("foot.R");
    j.rightToe = tail("foot.R");

    // Remap PAHT Top-4 weights (PAHT bone index -> BoneId) onto the render mesh.
    // Render vertex i corresponds 1:1 to template body vertex i.
    const size_t vc = mesh.vertices.size();
    const auto& sw = t.weights;
    for (size_t i = 0; i < vc; ++i) {
        std::array<uint16_t, 4> joints{0, 0, 0, 0};
        std::array<float, 4> w{0, 0, 0, 0};
        float sum = 0;
        if (i < sw.bone.size()) {
            const int count = i < sw.count.size() ? sw.count[i] : 4;
            for (int k = 0; k < 4 && k < count; ++k) {
                const uint16_t pahtBone = sw.bone[i][static_cast<size_t>(k)];
                if (pahtBone >= t.rig.bones.size()) continue;
                const int id = boneIdForName(t.rig.bones[pahtBone].name);
                if (id < 0) continue;
                const float weight = i < sw.w.size() ? sw.w[i][static_cast<size_t>(k)] : 0.0f;
                if (weight <= 0) continue;
                joints[static_cast<size_t>(k)] = static_cast<uint16_t>(id);
                w[static_cast<size_t>(k)] = weight;
                sum += weight;
            }
        }
        if (sum > 1e-8f) {
            const float inv = 1.0f / sum;
            for (float& x : w) x *= inv;
            mesh.vertices[i].joints = U16Vec4(joints[0], joints[1], joints[2], joints[3]);
            mesh.vertices[i].weights = Vec4(w[0], w[1], w[2], w[3]);
            ++out.weightedVertices;
        } else {
            mesh.vertices[i].joints = U16Vec4(BoneRoot, 0, 0, 0);
            mesh.vertices[i].weights = Vec4(1, 0, 0, 0);
        }
    }

    for (const RigBone& b : t.rig.bones) if (boneIdForName(b.name) >= 0) ++out.mappedBones;

    diffuseAxillaWeights(mesh, j);
    out.mesh = std::move(mesh);
    out.joints = j;
    out.skeleton = buildHumanoidSkeleton(j);
    return true;
}

} // namespace pae::human_template