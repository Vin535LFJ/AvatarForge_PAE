// M2-SHOULDER-H1H2-VERIFY-01 (RESEARCH_ONLY, WP4 host whitelist).
// Verifies H1 (scapular/clavicle motion sharing) and H2 (glenohumeral pose limit
// with scapular compensation) against the baseline pure-upper_arm abduction.
// This modifies the TEST POSE input only (which bones rotate, by how much); the
// production rig / weights / skinning are unchanged. Same target arm elevation,
// different motion distribution -> Before/After axilla edgeMax / self-int.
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
// local axis of bone whose world direction best matches abdAxis; returns (axis, sign)
std::pair<int, double> bestAxis(const wp4::RigV2& rig, int bone, const D3& abdAxis) {
    const D3 ax = rig.ax[static_cast<size_t>(bone)], ay = rig.ay[static_cast<size_t>(bone)], az = rig.az[static_cast<size_t>(bone)];
    const double d0 = ax.dot(abdAxis), d1 = ay.dot(abdAxis), d2 = az.dot(abdAxis);
    int k = 0; double best = std::fabs(d0), dv = d0;
    if (std::fabs(d1) > best) { k = 1; best = std::fabs(d1); dv = d1; }
    if (std::fabs(d2) > best) { k = 2; best = std::fabs(d2); dv = d2; }
    return {k, dv >= 0 ? 1.0 : -1.0};
}
size_t selfIntPairs(const ht::PolyMesh& body, const std::vector<D3>& pos) {
    pae::MeshData mesh; mesh.vertices.resize(pos.size());
    std::vector<D3> accum(pos.size());
    auto tri = [&](int a, int b, int c) {
        const D3 fn = (pos[static_cast<size_t>(b)] - pos[static_cast<size_t>(a)]).cross(pos[static_cast<size_t>(c)] - pos[static_cast<size_t>(a)]);
        accum[static_cast<size_t>(a)] += fn; accum[static_cast<size_t>(b)] += fn; accum[static_cast<size_t>(c)] += fn;
        mesh.indices.push_back(static_cast<uint32_t>(a)); mesh.indices.push_back(static_cast<uint32_t>(b)); mesh.indices.push_back(static_cast<uint32_t>(c));
    };
    for (size_t f = 0; f < body.faces.size(); ++f) {
        const auto& v = body.faces[f].v;
        if (v.size() == 4) { tri(v[0], v[1], v[2]); tri(v[0], v[2], v[3]); }
        else for (size_t k = 1; k + 1 < v.size(); ++k) tri(v[0], v[k], v[k + 1]);
    }
    pae::Aabb bounds;
    for (size_t i = 0; i < mesh.vertices.size(); ++i) {
        mesh.vertices[i].position = pae::Vec3(static_cast<float>(pos[i].x), static_cast<float>(pos[i].y), static_cast<float>(pos[i].z));
        const D3 n = accum[i].normalized();
        mesh.vertices[i].normal = pae::Vec3(static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z));
        bounds.expand(mesh.vertices[i].position);
    }
    mesh.bounds = bounds;
    return pae::canonical::detectSelfIntersections(mesh, 256).intersectingPairs;
}
} // namespace

int main(int argc, char** argv) {
    const std::string dataDir = arg(argc, argv, "--data", "");
    const std::string repoRoot = arg(argc, argv, "--repo", "");
    const std::string outDir = arg(argc, argv, "--out", "wp4h1h2-out");
    if (dataDir.empty() || repoRoot.empty()) { std::printf("usage: --data --repo --out\n"); return 2; }
    ht::makeDirs(outDir); ht::makeDirs(outDir + "/images");
    std::string log;
    auto say = [&](const std::string& s) { log += s + "\n"; std::printf("%s\n", s.c_str()); };

    ht::ProofContext ctx; std::string err;
    if (!ctx.load(dataDir, repoRoot, err)) { std::printf("load failed: %s\n", err.c_str()); return 1; }
    const int rootV = wp4::resolveRootAnchor(ctx.obj, ctx.full);
    wp4::JointSet js0; wp4::resolveJoints(ctx.obj, ctx.full, rootV, js0);
    wp4::RigV2 rig; wp4::buildRig(js0, wp4::Profile::Full92, rig, err, /*anatomicalShoulder=*/false);
    const ht::Rig hr = rig.asHtRig();
    const std::vector<ht::Region> regions = ht::labelRegions(ctx.body, hr);
    wp4::WeightOptions opt;
    const ht::SkinWeights w0 = wp4::generateWeights(ctx.body, ctx.topo, rig, wp4::WeightMethod::Region, opt);
    const auto jregions = wp4::jointRegions(rig, js0);
    std::vector<bool> axMask;
    for (const auto& jr : jregions) if (jr.name == "shoulder_axilla.L") axMask = wp4::regionMask(ctx.body, ctx.body.pos, regions, jr);

    const int uaL = rig.find("upper_arm.L"), uaR = rig.find("upper_arm.R");
    const int clL = rig.find("clavicle.L"), clR = rig.find("clavicle.R");
    const int shL = rig.find("shoulder.L"), shR = rig.find("shoulder.R");
    const D3 abdL = rig.az[static_cast<size_t>(uaL)], abdR = rig.az[static_cast<size_t>(uaR)];
    const auto clAxL = bestAxis(rig, clL, abdL), clAxR = bestAxis(rig, clR, abdR);
    const auto shAxL = bestAxis(rig, shL, abdL), shAxR = bestAxis(rig, shR, abdR);
    say(fmt("[axes] clavicle.L axis=%d sign=%.0f shoulder.L axis=%d sign=%.0f", clAxL.first, clAxL.second, shAxL.first, shAxL.second));

    const int W = 360, H = 720;
    ht::Camera front = ht::makeCamera("front", 0, 0, W, H); fitOne(front, ctx.body.pos);
    const D3 shFocus = js0.group["joint-l-shoulder"];
    const int wristV = -1; (void)wristV;

    struct Config { std::string name; double clavFrac; double scapFrac; double limit; };
    const std::vector<Config> configs = {
        {"before", 0.0, 0.0, 0.0},
        {"H1_clav10_scap20", 0.10, 0.20, 0.0},
        {"H1_scap30", 0.0, 0.30, 0.0},
        {"H1_scap50", 0.0, 0.50, 0.0},
        {"H2_limit120", 0.0, 0.0, 120.0},
    };
    const std::vector<double> targets = {90, 120, 150, 180};

    std::string csv = "target,config,uaAngle,clavAngle,scapAngle,axillaFlips,axillaFaces,flipRate,edgeMax,edgeP99,areaRatio,selfIntPairs,wristY_L\n";
    std::string md = "# H1/H2 shoulder motion-sharing verification (generated)\n\n";
    md += "Baseline = pure upper_arm abduction. H1 = clavicle/scapula share fraction of elevation. H2 = glenohumeral capped at 120 deg, scapula compensates beyond. Same target elevation; test-pose input only (production rig unchanged).\n\n";

    for (double theta : targets) {
        md += fmt("## target abduction %.0f deg\n\n", theta);
        md += "| config | upper_arm | clavicle | scapula | axFlips | flipRate | edgeMax | edgeP99 | areaRatio | selfInt | wristY_L |\n|---|---|---|---|---|---|---|---|---|---|---|\n";
        for (const auto& cfg : configs) {
            double ua = theta, clav = 0, scap = 0;
            if (cfg.limit > 0) { ua = std::min(theta, cfg.limit); scap = std::max(0.0, theta - cfg.limit); }
            else { clav = cfg.clavFrac * theta; scap = cfg.scapFrac * theta; ua = theta - clav - scap; }
            wp4::Pose pose{cfg.name, {}};
            pose.rotations.push_back({"upper_arm.L", 2, ua});
            pose.rotations.push_back({"upper_arm.R", 2, -ua});
            if (clav != 0) {
                pose.rotations.push_back({"clavicle.L", clAxL.first, clAxL.second * clav});
                pose.rotations.push_back({"clavicle.R", clAxR.first, clAxR.second * (-clav)});
            }
            if (scap != 0) {
                pose.rotations.push_back({"shoulder.L", shAxL.first, shAxL.second * scap});
                pose.rotations.push_back({"shoulder.R", shAxR.first, shAxR.second * (-scap)});
            }
            const auto g = wp4::poseGlobals(rig, pose);
            const auto skin = wp4::skinMatrices(rig, g);
            const auto posed = wp4::skinPositions(ctx.body.pos, w0, skin);
            const auto rm = wp4::evaluateRegion(ctx.body, ctx.topo, ctx.body.pos, posed, axMask, "shoulder_axilla.L");
            const double flipRate = rm.faces > 0 ? static_cast<double>(rm.flippedFaces) / rm.faces : 0.0;
            const size_t si = selfIntPairs(ctx.body, posed);
            // wrist height: posed position of joint-l-hand centroid vertex proxy = skin applied to rest joint
            const D3 wristRest = js0.group["joint-l-hand"];
            const D3 wristPosed = skin[static_cast<size_t>(uaL)].apply(wristRest);
            csv += fmt("%.0f,%s,%.1f,%.1f,%.1f,%ld,%ld,%.4f,%.4f,%.4f,%.4f,%zu,%.4f\n", theta, cfg.name.c_str(), ua, clav, scap,
                       rm.flippedFaces, rm.faces, flipRate, rm.edgeRatioMax, rm.edgeRatioP99, rm.areaRatio, si, wristPosed.y);
            md += fmt("| %s | %.1f | %.1f | %.1f | %ld | %.3f | %.2f | %.2f | %.3f | %zu | %.3f |\n",
                      cfg.name.c_str(), ua, clav, scap, rm.flippedFaces, flipRate, rm.edgeRatioMax, rm.edgeRatioP99, rm.areaRatio, si, wristPosed.y);
            if (theta == 150 || theta == 180) {
                ht::RenderSurface s{&ctx.body, &posed, &regions, &w0, &hr};
                ht::writePngFile(outDir + "/images/t" + std::to_string(static_cast<int>(theta)) + "-" + cfg.name + "-clay.png", ht::renderSurface(s, front, ht::ShadeMode::Clay, false));
                ht::Camera cu = ht::makeCamera("cu", 25, 8, 320, 320);
                ht::fitCameraToBox(cu, shFocus - D3(0.12, 0.12, 0.12), shFocus + D3(0.12, 0.12, 0.12));
                ht::writePngFile(outDir + "/images/t" + std::to_string(static_cast<int>(theta)) + "-" + cfg.name + "-axilla.png", ht::renderSurface(s, cu, ht::ShadeMode::Clay, true));
            }
            say(fmt("[t%.0f] %-18s ua=%.0f edgeMax=%.2f selfInt=%zu wristY=%.3f", theta, cfg.name.c_str(), ua, rm.edgeRatioMax, si, wristPosed.y));
        }
        md += "\n";
    }
    ht::writeFile(outDir + "/h1h2.csv", csv);
    ht::writeFile(outDir + "/h1h2-summary.md", md);
    ht::writeFile(outDir + "/run.log", log);
    say("[done] H1/H2 verification complete");
    ht::writeFile(outDir + "/run.log", log);
    return 0;
}