// Demo axilla H5 experiment: widen the arm/torso skin-weight transition band
// (Top-4 weight diffusion) and measure the worst axilla edge stretch under
// abduction. Evidence (02c) shows rigid > blend, so MORE blending should reduce
// the boundary stretch. This is the untried H5 direction; H1-H4 + offset + DQS
// for shoulder are falsified and not retried here.
#include "procedural/human_template/HumanTemplateLoader.h"
#include "procedural/human_template/HumanTemplateRigAdapter.h"
#include "skeleton/Skinning.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

using namespace pae;

namespace {

std::vector<std::vector<int>> buildAdjacency(const MeshData& m) {
    std::vector<std::vector<int>> adj(m.vertices.size());
    auto add = [&](int a, int b) {
        if (std::find(adj[a].begin(), adj[a].end(), b) == adj[a].end()) adj[a].push_back(b);
        if (std::find(adj[b].begin(), adj[b].end(), a) == adj[b].end()) adj[b].push_back(a);
    };
    for (size_t k = 0; k + 2 < m.indices.size(); k += 3) {
        add(m.indices[k], m.indices[k + 1]);
        add(m.indices[k + 1], m.indices[k + 2]);
        add(m.indices[k + 2], m.indices[k]);
    }
    return adj;
}

// One pass of Top-4 weight diffusion: blend each vertex's weights toward the
// average of its neighbours, widening sharp weight boundaries.
void diffuseWeights(MeshData& m, const std::vector<std::vector<int>>& adj, float alpha) {
    const std::vector<Vertex> old = m.vertices;
    for (size_t i = 0; i < m.vertices.size(); ++i) {
        std::map<int, float> acc;
        const Vertex& v = old[i];
        acc[v.joints.x] += (1.0f - alpha) * v.weights.x;
        acc[v.joints.y] += (1.0f - alpha) * v.weights.y;
        acc[v.joints.z] += (1.0f - alpha) * v.weights.z;
        acc[v.joints.w] += (1.0f - alpha) * v.weights.w;
        if (!adj[i].empty()) {
            const float na = alpha / adj[i].size();
            for (int n : adj[i]) {
                const Vertex& u = old[n];
                acc[u.joints.x] += na * u.weights.x;
                acc[u.joints.y] += na * u.weights.y;
                acc[u.joints.z] += na * u.weights.z;
                acc[u.joints.w] += na * u.weights.w;
            }
        }
        std::vector<std::pair<float, int>> sorted;
        for (auto& kv : acc) sorted.push_back({kv.second, kv.first});
        std::sort(sorted.begin(), sorted.end(), [](auto& a, auto& b) { return a.first > b.first; });
        std::array<int, 4> j = {0, 0, 0, 0};
        std::array<float, 4> w = {0, 0, 0, 0};
        float sum = 0;
        for (int k = 0; k < 4 && k < (int)sorted.size(); ++k) {
            j[k] = sorted[k].second; w[k] = sorted[k].first; sum += w[k];
        }
        const float inv = sum > 1e-8f ? 1.0f / sum : 0.0f;
        Vertex& out = m.vertices[i];
        out.joints = U16Vec4((uint16_t)j[0], (uint16_t)j[1], (uint16_t)j[2], (uint16_t)j[3]);
        out.weights = Vec4(w[0] * inv, w[1] * inv, w[2] * inv, w[3] * inv);
    }
}

// Worst edge stretch ratio in the left axilla box under a given pose.
float worstAxillaStretch(const MeshData& m, const std::vector<Vec3>& skinned,
                         const Vec3& shoulder, int& va, int& vb) {
    float worst = 0;
    const float yLo = shoulder.y - 0.20f, yHi = shoulder.y + 0.04f;
    for (size_t k = 0; k + 2 < m.indices.size(); k += 3) {
        const int idx[3] = {(int)m.indices[k], (int)m.indices[k + 1], (int)m.indices[k + 2]};
        for (int e = 0; e < 3; ++e) {
            const int a = idx[e], b = idx[(e + 1) % 3];
            const Vec3 mid = (m.vertices[a].position + m.vertices[b].position) * 0.5f;
            if (mid.x < 0.0f || mid.x > 0.34f || mid.y < yLo || mid.y > yHi) continue;
            const float rest = (m.vertices[a].position - m.vertices[b].position).length();
            if (rest < 1e-5f) continue;
            const float cur = (skinned[a] - skinned[b]).length();
            const float ratio = cur / rest;
            if (ratio > worst) { worst = ratio; va = a; vb = b; }
        }
    }
    return worst;
}

} // namespace

int main() {
    std::ifstream f(PAE_TEMPLATE_ASSET_PATH, std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    human_template::HumanTemplate t;
    std::string err;
    if (!human_template::loadTemplateBytes(bytes, t, err)) { std::printf("load fail: %s\n", err.c_str()); return 1; }
    human_template::DynamicHumanMesh dyn;
    if (!human_template::buildDynamicHumanMesh(t, dyn, err)) { std::printf("dyn fail: %s\n", err.c_str()); return 1; }

    const auto adj = buildAdjacency(dyn.mesh);
    const Vec3 shoulder = dyn.joints.leftShoulder;

    // 90 deg left-arm abduction about Z.
    std::array<Quat, BoneCount> rot{};
    const float half = 90.0f * 3.14159265f / 360.0f;
    rot[BoneLeftUpperArm] = Quat{0.0f, 0.0f, std::sin(half), std::cos(half)};

    auto measure = [&](const char* label) {
        const PoseResult pose = computePose(dyn.skeleton, rot);
        const auto skinned = cpuSkinPositions(dyn.mesh, pose.palette);
        int va = 0, vb = 0;
        const float w = worstAxillaStretch(dyn.mesh, skinned, shoulder, va, vb);
        const Vertex& a = dyn.mesh.vertices[va];
        const Vertex& b = dyn.mesh.vertices[vb];
        std::printf("%s: worstAxillaEdgeStretch=%.3fx  va=%d w=(%.2f,%.2f,%.2f,%.2f) vb=%d w=(%.2f,%.2f,%.2f,%.2f)\n",
                    label, w, va, a.weights.x, a.weights.y, a.weights.z, a.weights.w,
                    vb, b.weights.x, b.weights.y, b.weights.z, b.weights.w);
        return w;
    };

    const float base = measure("baseline");
    for (int it = 1; it <= 24; ++it) {
        diffuseWeights(dyn.mesh, adj, 0.5f);
        if (it % 4 == 0 || it == 1) {
            char label[64];
            std::snprintf(label, sizeof(label), "diffuse iter%d", it);
            const float w = measure(label);
            const PoseResult pose = computePose(dyn.skeleton, rot);
            const auto skinned = cpuSkinPositions(dyn.mesh, pose.palette);
            // wrist fidelity: max skinned y among left-hand-dominant vertices
            float wy = -1e9f;
            for (size_t i = 0; i < dyn.mesh.vertices.size(); ++i)
                if (dyn.mesh.vertices[i].joints.x == BoneLeftHand)
                    wy = std::max(wy, skinned[i].y);
            std::printf("   iter%d leftHandTopY=%.3f (bind shoulder.y=%.3f)\n", it, wy, shoulder.y);
            if (it == 24) std::printf("improvement: %.3fx -> %.3fx (%.1f%% reduction)\n",
                                     base, w, 100.0f * (base - w) / base);
        }
    }
    return 0;
}