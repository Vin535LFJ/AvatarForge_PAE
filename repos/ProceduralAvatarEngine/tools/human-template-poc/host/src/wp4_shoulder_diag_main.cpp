// M2-SHOULDER-ABDUCTION-DIAG-01 (RESEARCH_ONLY, WP4 host whitelist).
// Deep diagnosis of shoulder/axilla deformation across abduction/flexion poses,
// focused on the arms_raised 16.74x edge stretch + self-intersection. Attributes
// the stretch to joint placement / weight gradient / LBS geometry by:
//   - per-pose axilla metrics (flip rate, edge stretch, area ratio, self-int),
//   - worst-edge localization (endpoints, rest/posed positions, bone weights),
//   - rigid-vs-blend decomposition (dominant-bone-only vs current LBS stretch),
//   - self-intersection region-pair localization,
//   - axilla weight distribution + acromion-vs-joint-center geometry.
// Host-only; no Android, no DQS, no production code change.

#include "ht_common.h"
#include "ht_proof.h"
#include "ht_render.h"
#include "ht_rig.h"
#include "wp3_quality.h"
#include "wp4_poses.h"
#include "wp4_quality.h"
#include "wp4_rig.h"
#include "wp4_skin.h"
#include "wp4_weights.h"

#include "procedural/MeshData.h"
#include "procedural/humanoid/canonical/CanonicalTopology.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

using namespace pae;
using ht::D3;
using ht::fmt;

namespace {
std::string arg(int argc, char** argv, const std::string& k, const std::string& d) {
    for (int i = 1; i + 1 < argc; ++i) if (k == argv[i]) return argv[i + 1];
    return d;
}
void fitOne(ht::Camera& cam, const std::vector<D3>& pos) {
    std::vector<ht::Camera> v{cam}; std::vector<const std::vector<D3>*> s{&pos};
    ht::fitSharedFrames(v, s); cam = v[0];
}
D3 acromionLandmark(const ht::ProofContext& c, const D3& shJ, int& vid) {
    double bestY = -1e30; D3 best; vid = -1;
    for (size_t v = 0; v < c.body.pos.size(); ++v) {
        const D3& p = c.body.pos[v];
        if (p.x < 0.10 || p.x > 0.24) continue;
        if (p.y < shJ.y - 0.06) continue;
        if (p.y > bestY) { bestY = p.y; best = p; vid = static_cast<int>(v); }
    }
    return best;
}
std::string weightsOf(const ht::SkinWeights& sw, const wp4::RigV2& rig, size_t v) {
    std::string s;
    for (int k = 0; k < sw.count[v]; ++k) {
        const int b = sw.bone[v][static_cast<size_t>(k)];
        if (b < 0 || static_cast<size_t>(b) >= rig.bones.size()) continue;
        const double w = sw.w[v][static_cast<size_t>(k)];
        if (w < 0.01) continue;
        if (!s.empty()) s += " ";
        s += fmt("%s=%.2f", rig.bones[static_cast<size_t>(b)].name.c_str(), w);
    }
    return s;
}
int dominantBone(const ht::SkinWeights& sw, size_t v) {
    int best = -1; double bw = -1;
    for (int k = 0; k < sw.count[v]; ++k) {
        const double w = sw.w[v][static_cast<size_t>(k)];
        if (w > bw) { bw = w; best = sw.bone[v][static_cast<size_t>(k)]; }
    }
    return best;
}
std::vector<std::array<uint32_t, 2>> selfIntSamples(const ht::PolyMesh& body, const std::vector<D3>& pos,
                                                    std::vector<int>& triToFace, size_t& totalPairs) {
    pae::MeshData mesh; mesh.vertices.resize(pos.size());
    std::vector<D3> accum(pos.size()); triToFace.clear();
    auto tri = [&](int a, int b, int c, int face) {
        const D3 fn = (pos[static_cast<size_t>(b)] - pos[static_cast<size_t>(a)]).cross(pos[static_cast<size_t>(c)] - pos[static_cast<size_t>(a)]);
        accum[static_cast<size_t>(a)] += fn; accum[static_cast<size_t>(b)] += fn; accum[static_cast<size_t>(c)] += fn;
        mesh.indices.push_back(static_cast<uint32_t>(a)); mesh.indices.push_back(static_cast<uint32_t>(b)); mesh.indices.push_back(static_cast<uint32_t>(c));
        triToFace.push_back(face);
    };
    for (size_t f = 0; f < body.faces.size(); ++f) {
        const auto& v = body.faces[f].v;
        if (v.size() == 4) { tri(v[0], v[1], v[2], static_cast<int>(f)); tri(v[0], v[2], v[3], static_cast<int>(f)); }
        else for (size_t k = 1; k + 1 < v.size(); ++k) tri(v[0], v[k], v[k + 1], static_cast<int>(f));
    }
    pae::Aabb bounds;
    for (size_t i = 0; i < mesh.vertices.size(); ++i) {
        mesh.vertices[i].position = pae::Vec3(static_cast<float>(pos[i].x), static_cast<float>(pos[i].y), static_cast<float>(pos[i].z));
        const D3 n = accum[i].normalized();
        mesh.vertices[i].normal = pae::Vec3(static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z));
        bounds.expand(mesh.vertices[i].position);
    }
    mesh.bounds = bounds;
    const auto si = pae::canonical::detectSelfIntersections(mesh, 256);
    totalPairs = si.intersectingPairs;
    return si.samples;
}
} // namespace

int main(int argc, char** argv) {
    const std::string dataDir = arg(argc, argv, "--data", "");
    const std::string repoRoot = arg(argc, argv, "--repo", "");
    const std::string outDir = arg(argc, argv, "--out", "wp4shoulder-out");
    if (dataDir.empty() || repoRoot.empty()) { std::printf("usage: --data --repo --out\n"); return 2; }
    ht::makeDirs(outDir); ht::makeDirs(outDir + "/images");
    std::string log;
    auto say = [&](const std::string& s) { log += s + "\n"; std::printf("%s\n", s.c_str()); };

    ht::ProofContext ctx; std::string err;
    if (!ctx.load(dataDir, repoRoot, err)) { std::printf("load failed: %s\n", err.c_str()); return 1; }
    const int rootV = wp4::resolveRootAnchor(ctx.obj, ctx.full);
    wp4::JointSet js0; wp4::resolveJoints(ctx.obj, ctx.full, rootV, js0);
    wp4::RigV2 rig0; wp4::buildRig(js0, wp4::Profile::Full92, rig0, err, /*anatomicalShoulder=*/false);
    const ht::Rig hr0 = rig0.asHtRig();
    const std::vector<ht::Region> regions0 = ht::labelRegions(ctx.body, hr0);
    wp4::WeightOptions opt;
    const ht::SkinWeights w0 = wp4::generateWeights(ctx.body, ctx.topo, rig0, wp4::WeightMethod::Region, opt);
    const auto jregions = wp4::jointRegions(rig0, js0);
    std::vector<bool> axMask;
    for (const auto& jr : jregions) if (jr.name == "shoulder_axilla.L") axMask = wp4::regionMask(ctx.body, ctx.body.pos, regions0, jr);
    say(fmt("[load] body=%zu rig=%zu axilla.L verts=%zu", ctx.body.pos.size(), rig0.bones.size(),
            static_cast<size_t>(std::count(axMask.begin(), axMask.end(), true))));

    const int W = 360, H = 720;
    ht::Camera front = ht::makeCamera("front", 0, 0, W, H); fitOne(front, ctx.body.pos);
    const D3 shFocus = js0.group["joint-l-shoulder"];

    // shoulder pose sweep
    std::vector<wp4::Pose> poses;
    poses.push_back({"shoulder_forward_flexion", {{"upper_arm.L", 0, -60}, {"upper_arm.R", 0, -60}}});
    for (double ang : {30, 60, 90, 120, 150, 180}) {
        const std::string nm = "abduction_" + std::to_string(static_cast<int>(ang));
        poses.push_back({nm, {{"upper_arm.L", 2, ang}, {"upper_arm.R", 2, -ang}}});
    }
    poses.push_back({"arms_raised", {{"upper_arm.L", 2, 150}, {"upper_arm.R", 2, -150}}});
    poses.push_back({"one_arm_raised", {{"upper_arm.L", 2, 150}}});

    std::string csv = "pose,axillaFlips,axillaFaces,flipRate,edgeP99,edgeMax,areaRatio,selfIntPairs,worstEdgeBlend,worstEdgeRigid,va,vb,vaDom,vbDom\n";
    std::string worstMd = "# Shoulder worst-edge localization (generated)\n\n";
    std::string siMd = "# Shoulder self-intersection region pairs (generated)\n\n";

    for (const auto& pose : poses) {
        const auto g = wp4::poseGlobals(rig0, pose);
        const auto skin = wp4::skinMatrices(rig0, g);
        const auto posed = wp4::skinPositions(ctx.body.pos, w0, skin);
        const auto rm = wp4::evaluateRegion(ctx.body, ctx.topo, ctx.body.pos, posed, axMask, "shoulder_axilla.L");
        const double flipRate = rm.faces > 0 ? static_cast<double>(rm.flippedFaces) / rm.faces : 0.0;
        std::vector<int> triToFace; size_t totalPairs = 0;
        const auto samples = selfIntSamples(ctx.body, posed, triToFace, totalPairs);
        // worst stretched edge within axilla mask
        double worst = 1.0; int wa = -1, wb = -1;
        for (const auto& e : ctx.topo.edges) {
            if (!axMask[static_cast<size_t>(e[0])] || !axMask[static_cast<size_t>(e[1])]) continue;
            const double lr = (ctx.body.pos[static_cast<size_t>(e[1])] - ctx.body.pos[static_cast<size_t>(e[0])]).length();
            const double lp = (posed[static_cast<size_t>(e[1])] - posed[static_cast<size_t>(e[0])]).length();
            if (lr > 1e-9 && lp / lr > worst) { worst = lp / lr; wa = e[0]; wb = e[1]; }
        }
        double rigid = 1.0; std::string vaDom = "?", vbDom = "?";
        if (wa >= 0) {
            const int da = dominantBone(w0, static_cast<size_t>(wa)), db = dominantBone(w0, static_cast<size_t>(wb));
            if (da >= 0 && db >= 0) {
                const D3 ra = skin[static_cast<size_t>(da)].apply(ctx.body.pos[static_cast<size_t>(wa)]);
                const D3 rb = skin[static_cast<size_t>(db)].apply(ctx.body.pos[static_cast<size_t>(wb)]);
                const double lr = (ctx.body.pos[static_cast<size_t>(wb)] - ctx.body.pos[static_cast<size_t>(wa)]).length();
                if (lr > 1e-9) rigid = (rb - ra).length() / lr;
                vaDom = rig0.bones[static_cast<size_t>(da)].name; vbDom = rig0.bones[static_cast<size_t>(db)].name;
            }
            worstMd += fmt("## %s  worstEdge blend=%.3f rigid=%.3f\n", pose.name.c_str(), worst, rigid);
            worstMd += fmt("- va=%d rest=(%.3f,%.3f,%.3f) weights[%s]\n", wa, ctx.body.pos[wa].x, ctx.body.pos[wa].y, ctx.body.pos[wa].z, weightsOf(w0, rig0, wa).c_str());
            worstMd += fmt("- vb=%d rest=(%.3f,%.3f,%.3f) weights[%s]\n", wb, ctx.body.pos[wb].x, ctx.body.pos[wb].y, ctx.body.pos[wb].z, weightsOf(w0, rig0, wb).c_str());
            worstMd += fmt("- interpretation: blend>>rigid => weight-gradient pulls endpoints apart; rigid also high => joint motion geometry stretches skin.\n\n");
        }
        // self-int region pairs
        auto faceRegion = [&](int face) -> std::string {
            if (face < 0 || static_cast<size_t>(face) >= ctx.body.faces.size()) return "?";
            std::map<ht::Region, int> cnt;
            for (int v : ctx.body.faces[static_cast<size_t>(face)].v) cnt[regions0[static_cast<size_t>(v)]]++;
            ht::Region best = ht::Region::Unknown; int bc = 0;
            for (const auto& kv : cnt) if (kv.second > bc) { bc = kv.second; best = kv.first; }
            return ht::regionName(best);
        };
        std::map<std::string, long> pairs;
        for (const auto& pr : samples) {
            const int fa = pr[0] < triToFace.size() ? triToFace[pr[0]] : -1;
            const int fb = pr[1] < triToFace.size() ? triToFace[pr[1]] : -1;
            std::string ra = faceRegion(fa), rb = faceRegion(fb);
            if (ra > rb) std::swap(ra, rb);
            pairs[ra + " x " + rb]++;
        }
        siMd += fmt("## %s (totalPairs=%zu sampled=%zu)\n", pose.name.c_str(), totalPairs, samples.size());
        for (const auto& kv : pairs) siMd += fmt("- %s : %ld\n", kv.first.c_str(), kv.second);
        siMd += "\n";

        csv += fmt("%s,%ld,%ld,%.4f,%.4f,%.4f,%.4f,%zu,%.4f,%.4f,%d,%d,%s,%s\n", pose.name.c_str(), rm.flippedFaces, rm.faces,
                   flipRate, rm.edgeRatioP99, rm.edgeRatioMax, rm.areaRatio, totalPairs, worst, rigid, wa, wb, vaDom.c_str(), vbDom.c_str());
        // render
        ht::RenderSurface s{&ctx.body, &posed, &regions0, &w0, &hr0};
        ht::writePngFile(outDir + "/images/" + pose.name + "-clay.png", ht::renderSurface(s, front, ht::ShadeMode::Clay, false));
        ht::Camera cu = ht::makeCamera("cu", 25, 8, 320, 320);
        ht::fitCameraToBox(cu, shFocus - D3(0.12, 0.12, 0.12), shFocus + D3(0.12, 0.12, 0.12));
        ht::writePngFile(outDir + "/images/" + pose.name + "-axilla-closeup.png", ht::renderSurface(s, cu, ht::ShadeMode::Clay, true));
        say(fmt("[pose] %-24s axFlips=%ld edgeMax=%.2f worstBlend=%.2f worstRigid=%.2f selfInt=%zu",
                pose.name.c_str(), rm.flippedFaces, rm.edgeRatioMax, worst, rigid, totalPairs));
    }
    ht::writeFile(outDir + "/shoulder-diag.csv", csv);
    ht::writeFile(outDir + "/worst-edge.md", worstMd);
    ht::writeFile(outDir + "/selfint-pairs.md", siMd);

    // axilla weight distribution
    std::map<std::string, double> mass; double total = 0;
    for (size_t v = 0; v < ctx.body.pos.size() && v < static_cast<size_t>(w0.vertexCount); ++v) {
        if (!axMask[v]) continue;
        for (int k = 0; k < w0.count[v]; ++k) {
            const int b = w0.bone[v][static_cast<size_t>(k)];
            if (b < 0 || static_cast<size_t>(b) >= rig0.bones.size()) continue;
            const double w = w0.w[v][static_cast<size_t>(k)];
            mass[rig0.bones[static_cast<size_t>(b)].name] += w; total += w;
        }
    }
    std::string wmd = "# Axilla.L weight distribution (generated)\n\n";
    std::vector<std::pair<std::string, double>> mv(mass.begin(), mass.end());
    std::sort(mv.begin(), mv.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    for (const auto& kv : mv) if (kv.second / total > 0.01) wmd += fmt("- %s : %.3f\n", kv.first.c_str(), kv.second / total);
    ht::writeFile(outDir + "/axilla-weights.md", wmd);

    // joint geometry
    int acroVid = -1; const D3 acro = acromionLandmark(ctx, shFocus, acroVid);
    const D3 elJ = js0.group["joint-l-elbow"];
    const D3 humerus = (elJ - shFocus).normalized();
    std::string jmd = "# Shoulder joint geometry (generated)\n\n";
    jmd += fmt("- joint-l-shoulder helper centroid (m): (%.4f, %.4f, %.4f)\n", shFocus.x, shFocus.y, shFocus.z);
    jmd += fmt("- acromion surface landmark (m): (%.4f, %.4f, %.4f) vertex %d\n", acro.x, acro.y, acro.z, acroVid);
    jmd += fmt("- helper is %.1f mm inferior, %.1f mm lateral to acromion\n", (acro.y - shFocus.y) * 1000, (shFocus.x - acro.x) * 1000);
    jmd += fmt("- humerus axis unit: (%.3f, %.3f, %.3f)\n", humerus.x, humerus.y, humerus.z);
    ht::writeFile(outDir + "/joint-geometry.md", jmd);

    ht::writeFile(outDir + "/run.log", log);
    say("[done] shoulder abduction diagnosis complete");
    ht::writeFile(outDir + "/run.log", log);
    return 0;
}