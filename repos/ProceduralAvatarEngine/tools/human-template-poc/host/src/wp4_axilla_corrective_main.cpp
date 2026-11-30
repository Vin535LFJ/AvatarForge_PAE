// PAE-M2-AXILLA-POSE-CORRECTIVE-PROTOTYPE-01 (HOST_IMPLEMENTATION, WP4 whitelist).
// H3: a PAE-owned Host-only axilla pose-space corrective prototype. An independent
// experiment layer applied AFTER LBS (does not modify the LBS baseline, production
// skinning, rig, weights, joints, topology, or DQS). A fixed anatomical influence
// field adds local skin slack driven by upper-arm abduction, aiming to relieve the
// arm/torso boundary stretch. Single amplitude parameter scanned deterministically.
// Before/After measured with the SAME fixed mask / camera; expanded-neighborhood
// check guards against transferring stretch outside the mask. No Android, no DQS.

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
double smoothstep(double x, double e0, double e1) {
    const double t = std::min(1.0, std::max(0.0, (x - e0) / (e1 - e0)));
    return t * t * (3 - 2 * t);
}
D3 faceNormalFrom(const std::vector<D3>& p, const ht::PolyFace& f) {
    D3 n; const size_t k = f.v.size();
    for (size_t i = 0; i < k; ++i) {
        const D3& a = p[static_cast<size_t>(f.v[i])];
        const D3& b = p[static_cast<size_t>(f.v[(i + 1) % k])];
        n.x += (a.y - b.y) * (a.z + b.z); n.y += (a.z - b.z) * (a.x + b.x); n.z += (a.x - b.x) * (a.y + b.y);
    }
    return n.normalized();
}
double faceAreaFrom(const std::vector<D3>& p, const ht::PolyFace& f) {
    D3 c; const size_t k = f.v.size();
    for (size_t i = 1; i + 1 < k; ++i)
        c += (p[static_cast<size_t>(f.v[i])] - p[static_cast<size_t>(f.v[0])]).cross(p[static_cast<size_t>(f.v[i + 1])] - p[static_cast<size_t>(f.v[0])]);
    return 0.5 * c.length();
}
struct MaskMetrics {
    long faces = 0, flipped = 0; double flipRate = 0, edgeMax = 1, edgeP95 = 1, edgeP99 = 1, areaRatio = 1;
};
MaskMetrics evalMask(const ht::PolyMesh& body, const ht::Topology& topo, const std::vector<D3>& rest,
                     const std::vector<D3>& posed, const std::vector<bool>& mask) {
    MaskMetrics m; double restArea = 0, posedArea = 0; std::vector<double> ratios;
    for (size_t f = 0; f < body.faces.size(); ++f) {
        bool any = false; for (int v : body.faces[f].v) if (mask[static_cast<size_t>(v)]) { any = true; break; }
        if (!any) continue;
        ++m.faces;
        if (faceNormalFrom(rest, body.faces[f]).dot(faceNormalFrom(posed, body.faces[f])) < 0) ++m.flipped;
        restArea += faceAreaFrom(rest, body.faces[f]); posedArea += faceAreaFrom(posed, body.faces[f]);
    }
    m.flipRate = m.faces > 0 ? static_cast<double>(m.flipped) / m.faces : 0.0;
    m.areaRatio = restArea > 0 ? posedArea / restArea : 1.0;
    for (const auto& e : topo.edges) {
        if (!mask[static_cast<size_t>(e[0])] || !mask[static_cast<size_t>(e[1])]) continue;
        const double lr = (rest[static_cast<size_t>(e[1])] - rest[static_cast<size_t>(e[0])]).length();
        const double lp = (posed[static_cast<size_t>(e[1])] - posed[static_cast<size_t>(e[0])]).length();
        if (lr > 1e-9) ratios.push_back(lp / lr);
    }
    if (!ratios.empty()) {
        std::sort(ratios.begin(), ratios.end());
        m.edgeMax = ratios.back();
        m.edgeP95 = ratios[static_cast<size_t>(std::min<double>(ratios.size() - 1, ratios.size() * 0.95))];
        m.edgeP99 = ratios[static_cast<size_t>(std::min<double>(ratios.size() - 1, ratios.size() * 0.99))];
    }
    return m;
}
std::vector<bool> radiusMask(const std::vector<D3>& rest, const D3& center, double r) {
    std::vector<bool> m(rest.size(), false); const double r2 = r * r;
    for (size_t v = 0; v < rest.size(); ++v) if ((rest[v] - center).lengthSq() < r2) m[v] = true;
    return m;
}
size_t selfIntPairs(const ht::PolyMesh& body, const std::vector<D3>& pos) {
    pae::MeshData mesh; mesh.vertices.resize(pos.size()); std::vector<D3> accum(pos.size());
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
    const std::string outDir = arg(argc, argv, "--out", "wp4axilla-out");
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

    // FIXED measurement masks (never moved): shoulder_axilla L/R radius 0.075.
    const D3 shL = js0.group["joint-l-shoulder"], shR = js0.group["joint-r-shoulder"];
    const auto measL = radiusMask(ctx.body.pos, shL, 0.075);
    const auto measR = radiusMask(ctx.body.pos, shR, 0.075);
    const auto expL = radiusMask(ctx.body.pos, shL, 0.105);
    const auto expR = radiusMask(ctx.body.pos, shR, 0.105);
    // Corrective influence field: axilla crease center (inferior-medial to shoulder),
    // fixed on rest anatomy. Slack direction medial-inferior (toward torso midline).
    const D3 creaseL = shL + D3(-0.015, -0.050, 0.0), creaseR = shR + D3(0.015, -0.050, 0.0);
    const D3 slackL = D3(-1, -0.35, 0).normalized(), slackR = D3(1, -0.35, 0).normalized();
    const double inflR = 0.065;
    std::vector<double> fallL(ctx.body.pos.size(), 0.0), fallR(ctx.body.pos.size(), 0.0);
    for (size_t v = 0; v < ctx.body.pos.size(); ++v) {
        const double dL = (ctx.body.pos[v] - creaseL).length(), dR = (ctx.body.pos[v] - creaseR).length();
        if (dL < inflR) fallL[v] = 0.5 * (1 + std::cos(3.14159265358979 * dL / inflR));
        if (dR < inflR) fallR[v] = 0.5 * (1 + std::cos(3.14159265358979 * dR / inflR));
    }
    say(fmt("[load] body=%zu measL=%zu measR=%zu", ctx.body.pos.size(),
            static_cast<size_t>(std::count(measL.begin(), measL.end(), true)),
            static_cast<size_t>(std::count(measR.begin(), measR.end(), true))));

    const int W = 360, H = 720;
    ht::Camera front = ht::makeCamera("front", 0, 0, W, H);
    ht::Camera threeq = ht::makeCamera("threeq", 35, 8, W, H);
    { std::vector<ht::Camera> v{front, threeq}; std::vector<const std::vector<D3>*> s{&ctx.body.pos}; ht::fitSharedFrames(v, s); front = v[0]; threeq = v[1]; }

    const std::vector<double> targets = {90, 120, 150, 180};
    const std::vector<double> amps = {0.0, 0.005, 0.010, 0.015, 0.020, 0.025, 0.030};
    std::string csv = "angle,amplitude_mm,axEdgeMax_L,axEdgeP95_L,axEdgeP99_L,axFlip_L,axFlipRate_L,axArea_L,expEdgeMax_L,selfInt,maskOuterMaxDisp_mm,symEdgeMax_R,bindRecovery_m\n";
    std::string md = "# Axilla pose-space corrective prototype (generated)\n\n";
    md += "Fixed measurement mask radius 0.075 (never moved); expanded 0.105; influence crease radius 0.065 cosine falloff; slack medial-inferior; activation smoothstep(60,130). Single amplitude scan. LBS baseline unchanged; corrective is an independent post-LBS layer.\n\n";

    // bind recovery (activation 0 at angle 0)
    const wp4::Pose bind{"bind", {}};
    const auto bindPosed = wp4::skinPositions(ctx.body.pos, w0, wp4::skinMatrices(rig, wp4::poseGlobals(rig, bind)));
    double bindErr = 0; for (size_t v = 0; v < ctx.body.pos.size(); ++v) bindErr = std::max(bindErr, (bindPosed[v] - ctx.body.pos[v]).length());

    for (double theta : targets) {
        const double act = smoothstep(theta, 60, 130);
        const wp4::Pose pose{"abduction", {{"upper_arm.L", 2, theta}, {"upper_arm.R", 2, -theta}}};
        const auto g = wp4::poseGlobals(rig, pose);
        const auto skin = wp4::skinMatrices(rig, g);
        const auto baseline = wp4::skinPositions(ctx.body.pos, w0, skin);
        const auto baseL = evalMask(ctx.body, ctx.topo, ctx.body.pos, baseline, measL);
        const auto baseR = evalMask(ctx.body, ctx.topo, ctx.body.pos, baseline, measR);
        const auto baseExpL = evalMask(ctx.body, ctx.topo, ctx.body.pos, baseline, expL);
        const size_t baseSI = selfIntPairs(ctx.body, baseline);
        md += fmt("## abduction %.0f deg  (baseline axEdgeMax_L=%.2f P99=%.2f flipRate=%.3f selfInt=%zu)\n\n", theta, baseL.edgeMax, baseL.edgeP99, baseL.flipRate, baseSI);
        md += "| amp_mm | axEdgeMax_L | axP95_L | axP99_L | axFlipRate_L | axArea_L | expEdgeMax_L | selfInt | maskOuter_mm | symEdgeMax_R |\n|---|---|---|---|---|---|---|---|---|---|\n";
        double bestAmp = 0, bestEdge = baseL.edgeMax;
        for (double amp : amps) {
            auto corrected = baseline;
            double maskOuter = 0;
            for (size_t v = 0; v < corrected.size(); ++v) {
                const D3 disp = slackL * (amp * act * fallL[v]) + slackR * (amp * act * fallR[v]);
                corrected[v] = baseline[v] + disp;
                if (!measL[v] && !measR[v]) maskOuter = std::max(maskOuter, disp.length());
            }
            const auto cL = evalMask(ctx.body, ctx.topo, ctx.body.pos, corrected, measL);
            const auto cR = evalMask(ctx.body, ctx.topo, ctx.body.pos, corrected, measR);
            const auto cExpL = evalMask(ctx.body, ctx.topo, ctx.body.pos, corrected, expL);
            const size_t cSI = selfIntPairs(ctx.body, corrected);
            csv += fmt("%.0f,%.1f,%.4f,%.4f,%.4f,%ld,%.4f,%.4f,%.4f,%zu,%.4f,%.4f,%.6f\n", theta, amp * 1000,
                       cL.edgeMax, cL.edgeP95, cL.edgeP99, cL.flipped, cL.flipRate, cL.areaRatio, cExpL.edgeMax, cSI, maskOuter * 1000, cR.edgeMax, bindErr);
            md += fmt("| %.1f | %.2f | %.2f | %.2f | %.3f | %.3f | %.2f | %zu | %.3f | %.2f |\n", amp * 1000,
                      cL.edgeMax, cL.edgeP95, cL.edgeP99, cL.flipRate, cL.areaRatio, cExpL.edgeMax, cSI, maskOuter * 1000, cR.edgeMax);
            if (amp > 0 && cL.edgeMax < bestEdge) { bestEdge = cL.edgeMax; bestAmp = amp; }
            say(fmt("[t%.0f amp%.0fmm] axEdgeMax=%.2f P99=%.2f flipRate=%.3f expEdge=%.2f selfInt=%zu maskOuter=%.2fmm",
                    theta, amp * 1000, cL.edgeMax, cL.edgeP99, cL.flipRate, cExpL.edgeMax, cSI, maskOuter * 1000));
            // render baseline (amp 0) and a mid amplitude for visual comparison
            if (theta <= 150 && (amp == 0.0 || amp == 0.015 || amp == 0.025)) {
                const std::string tag = "t" + std::to_string(static_cast<int>(theta)) + "-amp" + std::to_string(static_cast<int>(amp * 1000));
                ht::RenderSurface s{&ctx.body, &corrected, &regions, &w0, &hr};
                ht::writePngFile(outDir + "/images/" + tag + "-front-clay.png", ht::renderSurface(s, front, ht::ShadeMode::Clay, false));
                ht::writePngFile(outDir + "/images/" + tag + "-3q-clay.png", ht::renderSurface(s, threeq, ht::ShadeMode::Clay, false));
                ht::Camera cu = ht::makeCamera("cu", 25, 8, 320, 320);
                ht::fitCameraToBox(cu, shL - D3(0.12, 0.12, 0.12), shL + D3(0.12, 0.12, 0.12));
                ht::writePngFile(outDir + "/images/" + tag + "-axilla-clay.png", ht::renderSurface(s, cu, ht::ShadeMode::Clay, true));
                ht::writePngFile(outDir + "/images/" + tag + "-axilla-wire.png", ht::renderSurface(s, cu, ht::ShadeMode::Wireframe, true));
            }
        }
        md += fmt("\nBest amplitude by axEdgeMax_L: %.1f mm (%.2f -> %.2f, %.1f%% reduction). Acceptance requires >=25%% AND P99 not worse AND flipRate not higher AND selfInt not increased AND expanded no new peak.\n\n",
                  bestAmp * 1000, baseL.edgeMax, bestEdge, baseL.edgeMax > 0 ? (1 - bestEdge / baseL.edgeMax) * 100 : 0);
    }
    ht::writeFile(outDir + "/axilla-corrective.csv", csv);
    ht::writeFile(outDir + "/axilla-summary.md", md);
    ht::writeFile(outDir + "/run.log", log);
    say("[done] axilla corrective prototype complete");
    ht::writeFile(outDir + "/run.log", log);
    return 0;
}