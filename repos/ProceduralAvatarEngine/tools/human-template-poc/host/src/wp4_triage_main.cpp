// M2-DEFORMATION-QUALITY-TRIAGE-02 (RESEARCH_ONLY, WP4 host whitelist).
// Whole-body 22-pose region-level defect attribution. For every pose x every
// joint region: flip rate, self-intersection (localized), edge stretch, area
// ratio, local weight purity. Then classify each region's dominant factor
// (binding / geometric interference / LBS volume loss / joint placement) and
// emit verifiable fix hypotheses + a DQS-vs-M6 ordering recommendation.
// Host-only; no Android, no DQS implementation, no production code change.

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

double regionWeightPurity(const ht::PolyMesh& body, const std::vector<ht::Region>& regions,
                          const wp4::RigV2& rig, const ht::SkinWeights& sw, ht::Region reg,
                          const std::vector<std::string>& allowed, char side) {
    double pure = 0.0, total = 0.0;
    for (size_t v = 0; v < body.pos.size() && v < static_cast<size_t>(sw.vertexCount); ++v) {
        if (regions[v] != reg) continue;
        if (side != 0) { const char vs = body.pos[v].x > 0.02 ? 'L' : (body.pos[v].x < -0.02 ? 'R' : 0); if (vs != side) continue; }
        for (int k = 0; k < sw.count[v]; ++k) {
            const int b = sw.bone[v][static_cast<size_t>(k)];
            if (b < 0 || static_cast<size_t>(b) >= rig.bones.size()) continue;
            const double w = sw.w[v][static_cast<size_t>(k)];
            total += w;
            const std::string& id = rig.bones[static_cast<size_t>(b)].name;
            for (const std::string& pre : allowed) if (id.rfind(pre, 0) == 0) { pure += w; break; }
        }
    }
    return total > 0 ? pure / total : 1.0;
}

std::vector<std::array<uint32_t, 2>> selfIntSamples(const ht::PolyMesh& body, const std::vector<D3>& pos,
                                                    std::vector<int>& triToFace, size_t& totalPairs) {
    pae::MeshData mesh;
    mesh.vertices.resize(pos.size());
    std::vector<D3> accum(pos.size());
    triToFace.clear();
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

ht::Region regionOf(const std::string& jrName) {
    if (jrName.rfind("fingers", 0) == 0 || jrName.rfind("wrist", 0) == 0) return ht::Region::Hand;
    if (jrName.rfind("elbow", 0) == 0) return ht::Region::Forearm;
    if (jrName.rfind("shoulder", 0) == 0) return ht::Region::ShoulderGirdle;
    if (jrName.rfind("hip", 0) == 0) return ht::Region::Thigh;
    if (jrName.rfind("knee", 0) == 0) return ht::Region::LowerLeg;
    if (jrName.rfind("toes", 0) == 0) return ht::Region::Foot;
    return ht::Region::Unknown;
}
} // namespace

int main(int argc, char** argv) {
    const std::string dataDir = arg(argc, argv, "--data", "");
    const std::string repoRoot = arg(argc, argv, "--repo", "");
    const std::string outDir = arg(argc, argv, "--out", "wp4triage-out");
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
    const auto jregions = wp4::jointRegions(rig0, js0);
    wp4::WeightOptions opt;
    const ht::SkinWeights w0 = wp4::generateWeights(ctx.body, ctx.topo, rig0, wp4::WeightMethod::Region, opt);
    const auto wd = wp4::diagnoseWeights(ctx.body, ctx.topo, rig0, w0);
    say(fmt("[load] body=%zu rig=%zu regions=%zu unbound=%ld crossSideMass=%.4f",
            ctx.body.pos.size(), rig0.bones.size(), jregions.size(), wd.unbound, wd.crossSideMass));

    const std::map<ht::Region, std::vector<std::string>> allowed = {
        {ht::Region::Hand, {"finger.", "hand.", "metacarpal."}},
        {ht::Region::Forearm, {"forearm.", "hand.", "upper_arm."}},
        {ht::Region::UpperArm, {"upper_arm.", "shoulder."}},
        {ht::Region::ShoulderGirdle, {"shoulder.", "clavicle.", "upper_arm.", "spine."}},
        {ht::Region::Thigh, {"thigh.", "pelvis.", "shin."}},
        {ht::Region::LowerLeg, {"shin.", "thigh.", "foot."}},
        {ht::Region::Foot, {"toe.", "foot.", "shin."}},
    };

    // precompute masks + purity (pose-independent)
    struct RegData { wp4::JointRegion jr; std::vector<bool> mask; double purity; ht::Region reg; };
    std::vector<RegData> regs;
    for (const auto& jr : jregions) {
        RegData rd; rd.jr = jr; rd.reg = regionOf(jr.name);
        rd.mask = wp4::regionMask(ctx.body, ctx.body.pos, regions0, jr);
        const char side = jr.name.back();
        auto it = allowed.find(rd.reg);
        rd.purity = (it != allowed.end()) ? regionWeightPurity(ctx.body, regions0, rig0, w0, rd.reg, it->second,
                        (side == 'L' || side == 'R') ? side : 0) : 1.0;
        regs.push_back(std::move(rd));
    }

    const int W = 360, H = 720;
    ht::Camera front = ht::makeCamera("front", 0, 0, W, H); fitOne(front, ctx.body.pos);

    const auto suite = wp4::poseSuite();
    std::string csv = "pose,region,vertices,faces,flipped,flipRate,edgeP99,edgeMax,areaRatio,minNormalDot,selfIntPairs,weightPurity\n";
    std::string gcsv = "pose,globalFlipped,edgeP99,edgeMax,volumeRatio,minNormalDot,selfIntPairs\n";

    struct Agg { long worstFlips = 0; std::string worstFlipPose; double worstFlipRate = 0;
                 double maxEdge = 1; std::string maxEdgePose; double minArea = 1; std::string minAreaPose;
                 long maxSelfInt = 0; std::string maxSelfIntPose; double purity = 1; };
    std::map<std::string, Agg> agg;
    std::map<std::string, std::pair<std::vector<D3>, D3>> worstRender; // region -> (posed, focus)

    for (const auto& pose : suite) {
        const auto g = wp4::poseGlobals(rig0, pose);
        const auto posed = wp4::skinPositions(ctx.body.pos, w0, wp4::skinMatrices(rig0, g));
        const auto dq = ht::compareSurfaces(ctx.body, posed, ctx.topo);
        const auto q = wp3::evaluateQuality(ctx.body, posed, ctx.topo, &ctx.body.pos);
        std::vector<int> triToFace; size_t totalPairs = 0;
        const auto samples = selfIntSamples(ctx.body, posed, triToFace, totalPairs);
        gcsv += fmt("%s,%ld,%.4f,%.4f,%.4f,%.4f,%zu\n", pose.name.c_str(), dq.flippedFaces, dq.edgeRatioP99,
                    dq.maxEdgeRatio, dq.volumeRatio, dq.minNormalDot, q.selfIntersectingPairs);
        // per-region self-int involvement from samples
        std::map<std::string, long> regSelfInt;
        for (const auto& pr : samples) {
            const int fa = pr[0] < triToFace.size() ? triToFace[pr[0]] : -1;
            const int fb = pr[1] < triToFace.size() ? triToFace[pr[1]] : -1;
            for (const auto& rd : regs) {
                bool hit = false;
                for (int face : {fa, fb}) {
                    if (face < 0 || static_cast<size_t>(face) >= ctx.body.faces.size()) continue;
                    for (int v : ctx.body.faces[static_cast<size_t>(face)].v)
                        if (rd.mask[static_cast<size_t>(v)]) { hit = true; break; }
                    if (hit) break;
                }
                if (hit) regSelfInt[rd.jr.name]++;
            }
        }
        for (const auto& rd : regs) {
            const auto rm = wp4::evaluateRegion(ctx.body, ctx.topo, ctx.body.pos, posed, rd.mask, rd.jr.name);
            const double flipRate = rm.faces > 0 ? static_cast<double>(rm.flippedFaces) / rm.faces : 0.0;
            const long si = regSelfInt[rd.jr.name];
            csv += fmt("%s,%s,%ld,%ld,%ld,%.4f,%.4f,%.4f,%.4f,%.4f,%ld,%.4f\n", pose.name.c_str(), rd.jr.name.c_str(),
                       rm.vertices, rm.faces, rm.flippedFaces, flipRate, rm.edgeRatioP99, rm.edgeRatioMax, rm.areaRatio,
                       rm.minNormalDot, si, rd.purity);
            auto& a = agg[rd.jr.name]; a.purity = rd.purity;
            if (flipRate > a.worstFlipRate) { a.worstFlipRate = flipRate; a.worstFlips = rm.flippedFaces; a.worstFlipPose = pose.name;
                worstRender[rd.jr.name] = {posed, rd.jr.center}; }
            if (rm.edgeRatioMax > a.maxEdge) { a.maxEdge = rm.edgeRatioMax; a.maxEdgePose = pose.name; }
            if (rm.areaRatio < a.minArea) { a.minArea = rm.areaRatio; a.minAreaPose = pose.name; }
            if (si > a.maxSelfInt) { a.maxSelfInt = si; a.maxSelfIntPose = pose.name; }
        }
        say(fmt("[pose] %-24s flips=%ld selfInt=%zu vol=%.3f", pose.name.c_str(), dq.flippedFaces, q.selfIntersectingPairs, dq.volumeRatio));
    }
    ht::writeFile(outDir + "/triage.csv", csv);
    ht::writeFile(outDir + "/global.csv", gcsv);

    // ---- region triage summary + attribution + hypotheses ------------------
    std::string md = "# M2 deformation-quality triage (22 poses x regions, generated)\n\n";
    md += fmt("Base: body=%zu, rig=Full92 (%zu bones), Region weights. Global weight diag: unbound=%ld, crossSideMass=%.4f, farBound=%ld.\n\n",
              ctx.body.pos.size(), rig0.bones.size(), wd.unbound, wd.crossSideMass, wd.farBoundVertices);
    md += "Attribution thresholds: purity<0.90 => binding; selfInt>0 & purity>=0.90 => geometric interference; areaRatio<0.85 & selfInt==0 => LBS volume loss (DQS candidate); edgeMax>2 => joint placement / LBS stretch.\n\n";
    md += "| region | purity | worstFlipRate (pose) | maxEdge (pose) | minArea (pose) | maxSelfInt (pose) | dominant factor | fix hypothesis |\n";
    md += "|---|---|---|---|---|---|---|---|\n";
    long dqsRegions = 0, geoRegions = 0;
    for (const auto& rd : regs) {
        const auto& a = agg[rd.jr.name];
        std::string factor, hypo;
        const bool binding = a.purity < 0.90;
        const bool geo = a.maxSelfInt > 0 && !binding;
        const bool vol = a.minArea < 0.85 && a.maxSelfInt == 0;
        const bool stretch = a.maxEdge > 2.0;
        if (binding) { factor = "BINDING"; hypo = "region-constrained weight cleanup / FingerId; verify purity rises"; }
        else if (geo && rd.reg == ht::Region::Hand) { factor = "GEOMETRY (finger)"; hypo = "M6 inter-finger separation + joint limits (not subdivision)"; ++geoRegions; }
        else if (geo) { factor = "GEOMETRY (interference)"; hypo = "structured topology / collision-aware pose limits; verify selfInt drops"; ++geoRegions; }
        else if (vol) { factor = "LBS VOLUME LOSS"; hypo = "DQS/corrective eval (elbow/knee twist); verify areaRatio recovers"; ++dqsRegions; }
        else if (stretch) { factor = "JOINT/LBS STRETCH"; hypo = "joint-center placement + weight gradient; verify edgeMax drops"; }
        else if (a.worstFlipRate > 0.02) { factor = "LBS FOLD"; hypo = "corrective / pose-space deformation; verify flipRate drops"; }
        else { factor = "OK"; hypo = "no significant defect in tested poses"; }
        md += fmt("| %s | %.3f | %.3f (%s) | %.2f (%s) | %.3f (%s) | %ld (%s) | %s | %s |\n",
                  rd.jr.name.c_str(), a.purity, a.worstFlipRate, a.worstFlipPose.c_str(), a.maxEdge, a.maxEdgePose.c_str(),
                  a.minArea, a.minAreaPose.c_str(), a.maxSelfInt, a.maxSelfIntPose.c_str(), factor.c_str(), hypo.c_str());
        // render worst-flip pose closeup for this region
        auto wr = worstRender.find(rd.jr.name);
        if (wr != worstRender.end() && a.worstFlipRate > 0.02) {
            ht::RenderSurface s{&ctx.body, &wr->second.first, &regions0, &w0, &hr0};
            ht::writePngFile(outDir + "/images/" + rd.jr.name + "-worst-clay.png", ht::renderSurface(s, front, ht::ShadeMode::Clay, false));
            D3 focus = wr->second.second;
            if (rd.jr.labelMask >= 0) { // finger/toe: focus on hand/foot joint
                focus = rd.jr.side == 'L' ? js0.group["joint-l-hand"] : js0.group["joint-r-hand"];
                if (rd.reg == ht::Region::Foot) focus = rd.jr.side == 'L' ? js0.group["joint-l-foot"] : js0.group["joint-r-foot"];
            }
            ht::Camera cu = ht::makeCamera("cu", 25, 8, 320, 320);
            ht::fitCameraToBox(cu, focus - D3(0.10, 0.10, 0.10), focus + D3(0.10, 0.10, 0.10));
            ht::writePngFile(outDir + "/images/" + rd.jr.name + "-worst-closeup.png", ht::renderSurface(s, cu, ht::ShadeMode::Clay, true));
        }
    }
    md += fmt("\n## DQS-vs-M6 ordering signal\n\n- LBS-volume-loss regions (DQS candidates): %ld\n- geometric-interference regions (M6/topology): %ld\n", dqsRegions, geoRegions);
    md += "- Recommendation: run M2-DEFORMATION-QUALITY-TRIAGE-02 attribution first (this file); address finger geometry (M6) and elbow/knee volume (DQS) as SEPARATE experiments, ordered by which factor dominates the worst poses. Do not change skinning algorithm and hand topology in the same round.\n";
    ht::writeFile(outDir + "/region-triage.md", md);
    ht::writeFile(outDir + "/run.log", log);
    say("[done] M2 triage complete");
    ht::writeFile(outDir + "/run.log", log);
    return 0;
}