// M2-AXILLA-SLACK-TOPOLOGY-01 (H4, HOST_IMPLEMENTATION, WP4 host whitelist).
// Structured axilla slack topology experiment: uniform 1-level 4-way subdivision
// (manifold, no T-junctions) + LOCAL rest-position slack in the axilla (inward
// normal fold providing extra material that unfolds during abduction). Distinct
// from H3 (smooth post-LBS displacement field) and M6 (uniform subdivision WITHOUT
// slack). Weights regenerated on the subdivided mesh. Fixed measurement mask
// (radius 0.075, never moved); Before/After vs original-mesh LBS baseline.
// Host-only; no Android, no DQS, no production template / PAHT v3 change.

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
// Uniform 1-level subdivision: quads -> 4 quads (edge midpoints + face center),
// tris -> 4 tris (edge midpoints). Shared edge midpoints cached -> manifold.
ht::PolyMesh subdivide(const ht::PolyMesh& in) {
    ht::PolyMesh out; out.pos = in.pos;
    std::map<std::pair<int, int>, int> midCache;
    auto mid = [&](int a, int b) -> int {
        const auto key = std::make_pair(std::min(a, b), std::max(a, b));
        auto it = midCache.find(key);
        if (it != midCache.end()) return it->second;
        const int idx = static_cast<int>(out.pos.size());
        out.pos.push_back((in.pos[static_cast<size_t>(a)] + in.pos[static_cast<size_t>(b)]) * 0.5);
        midCache[key] = idx; return idx;
    };
    auto addFace = [&](std::vector<int> v) { ht::PolyFace f; f.v = std::move(v); f.vt.assign(f.v.size(), -1); out.faces.push_back(std::move(f)); };
    for (const auto& f : in.faces) {
        const auto& v = f.v;
        if (v.size() == 4) {
            const int m01 = mid(v[0], v[1]), m12 = mid(v[1], v[2]), m23 = mid(v[2], v[3]), m30 = mid(v[3], v[0]);
            const int c = static_cast<int>(out.pos.size());
            out.pos.push_back((in.pos[v[0]] + in.pos[v[1]] + in.pos[v[2]] + in.pos[v[3]]) * 0.25);
            addFace({v[0], m01, c, m30}); addFace({m01, v[1], m12, c});
            addFace({c, m12, v[2], m23}); addFace({m30, c, m23, v[3]});
        } else if (v.size() == 3) {
            const int m01 = mid(v[0], v[1]), m12 = mid(v[1], v[2]), m20 = mid(v[2], v[0]);
            addFace({v[0], m01, m20}); addFace({m01, v[1], m12});
            addFace({m20, m12, v[2]}); addFace({m01, m12, m20});
        } else {
            addFace(v);
        }
    }
    return out;
}
std::vector<D3> vertexNormals(const ht::PolyMesh& m) {
    std::vector<D3> n(m.pos.size());
    for (const auto& f : m.faces) {
        const D3 fn = ht::faceNormal(m, static_cast<int>(&f - &m.faces[0]));
        for (int v : f.v) n[static_cast<size_t>(v)] += fn;
    }
    for (auto& v : n) v = v.normalized();
    return n;
}
std::vector<bool> radiusMask(const std::vector<D3>& rest, const D3& c, double r) {
    std::vector<bool> m(rest.size(), false); const double r2 = r * r;
    for (size_t v = 0; v < rest.size(); ++v) if ((rest[v] - c).lengthSq() < r2) m[v] = true;
    return m;
}
struct MM { long faces = 0, flipped = 0; double flipRate = 0, edgeMax = 1, edgeP99 = 1, areaRatio = 1; };
MM evalMask(const ht::PolyMesh& body, const ht::Topology& topo, const std::vector<D3>& rest,
            const std::vector<D3>& posed, const std::vector<bool>& mask) {
    MM m; double ra = 0, pa = 0; std::vector<double> ratios;
    for (size_t f = 0; f < body.faces.size(); ++f) {
        bool any = false; for (int v : body.faces[f].v) if (mask[static_cast<size_t>(v)]) { any = true; break; }
        if (!any) continue;
        ++m.faces;
        const D3 nr = ht::faceNormal(body, static_cast<int>(f));
        D3 np; const auto& vv = body.faces[f].v; const size_t k = vv.size();
        for (size_t i = 0; i < k; ++i) { const D3& a = posed[vv[i]]; const D3& b = posed[vv[(i + 1) % k]];
            np.x += (a.y - b.y) * (a.z + b.z); np.y += (a.z - b.z) * (a.x + b.x); np.z += (a.x - b.x) * (a.y + b.y); }
        if (nr.dot(np.normalized()) < 0) ++m.flipped;
        ra += ht::faceArea(body, static_cast<int>(f));
        D3 c; for (size_t i = 1; i + 1 < k; ++i) c += (posed[vv[i]] - posed[vv[0]]).cross(posed[vv[i + 1]] - posed[vv[0]]);
        pa += 0.5 * c.length();
    }
    m.flipRate = m.faces > 0 ? static_cast<double>(m.flipped) / m.faces : 0;
    m.areaRatio = ra > 0 ? pa / ra : 1;
    for (const auto& e : topo.edges) {
        if (!mask[static_cast<size_t>(e[0])] || !mask[static_cast<size_t>(e[1])]) continue;
        const double lr = (rest[static_cast<size_t>(e[1])] - rest[static_cast<size_t>(e[0])]).length();
        const double lp = (posed[static_cast<size_t>(e[1])] - posed[static_cast<size_t>(e[0])]).length();
        if (lr > 1e-9) ratios.push_back(lp / lr);
    }
    if (!ratios.empty()) { std::sort(ratios.begin(), ratios.end()); m.edgeMax = ratios.back();
        m.edgeP99 = ratios[static_cast<size_t>(std::min<double>(ratios.size() - 1, ratios.size() * 0.99))]; }
    return m;
}
size_t selfIntPairs(const ht::PolyMesh& body, const std::vector<D3>& pos) {
    pae::MeshData mesh; mesh.vertices.resize(pos.size()); std::vector<D3> accum(pos.size());
    auto tri = [&](int a, int b, int c) {
        const D3 fn = (pos[static_cast<size_t>(b)] - pos[static_cast<size_t>(a)]).cross(pos[static_cast<size_t>(c)] - pos[static_cast<size_t>(a)]);
        accum[static_cast<size_t>(a)] += fn; accum[static_cast<size_t>(b)] += fn; accum[static_cast<size_t>(c)] += fn;
        mesh.indices.push_back(static_cast<uint32_t>(a)); mesh.indices.push_back(static_cast<uint32_t>(b)); mesh.indices.push_back(static_cast<uint32_t>(c));
    };
    for (size_t f = 0; f < body.faces.size(); ++f) { const auto& v = body.faces[f].v;
        if (v.size() == 4) { tri(v[0], v[1], v[2]); tri(v[0], v[2], v[3]); }
        else for (size_t k = 1; k + 1 < v.size(); ++k) tri(v[0], v[k], v[k + 1]); }
    pae::Aabb bounds;
    for (size_t i = 0; i < mesh.vertices.size(); ++i) {
        mesh.vertices[i].position = pae::Vec3(static_cast<float>(pos[i].x), static_cast<float>(pos[i].y), static_cast<float>(pos[i].z));
        const D3 n = accum[i].normalized(); mesh.vertices[i].normal = pae::Vec3(static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z));
        bounds.expand(mesh.vertices[i].position);
    }
    mesh.bounds = bounds;
    return pae::canonical::detectSelfIntersections(mesh, 256).intersectingPairs;
}
} // namespace

int main(int argc, char** argv) {
    const std::string dataDir = arg(argc, argv, "--data", "");
    const std::string repoRoot = arg(argc, argv, "--repo", "");
    const std::string outDir = arg(argc, argv, "--out", "wp4axtopo-out");
    if (dataDir.empty() || repoRoot.empty()) { std::printf("usage: --data --repo --out\n"); return 2; }
    ht::makeDirs(outDir); ht::makeDirs(outDir + "/images");
    std::string log;
    auto say = [&](const std::string& s) { log += s + "\n"; std::printf("%s\n", s.c_str()); };

    ht::ProofContext ctx; std::string err;
    if (!ctx.load(dataDir, repoRoot, err)) { std::printf("load failed: %s\n", err.c_str()); return 1; }
    const int rootV = wp4::resolveRootAnchor(ctx.obj, ctx.full);
    wp4::JointSet js0; wp4::resolveJoints(ctx.obj, ctx.full, rootV, js0);
    wp4::RigV2 rig; wp4::buildRig(js0, wp4::Profile::Full92, rig, err, false);
    const ht::Rig hr = rig.asHtRig();
    wp4::WeightOptions opt;
    const D3 shL = js0.group["joint-l-shoulder"], shR = js0.group["joint-r-shoulder"];

    // original baseline weights + mask
    const ht::SkinWeights wOrig = wp4::generateWeights(ctx.body, ctx.topo, rig, wp4::WeightMethod::Region, opt);
    const auto measOrigL = radiusMask(ctx.body.pos, shL, 0.075);

    // subdivided mesh + weights (generated once on no-slack subdivided geometry;
    // small mm slack perturbs rest negligibly -> weights reused, documented approx)
    ht::PolyMesh sub = subdivide(ctx.body);
    ht::Topology subTopo; ht::buildTopology(sub, subTopo);
    const auto regionsSub = ht::labelRegions(sub, hr);
    const ht::SkinWeights wSub = wp4::generateWeights(sub, subTopo, rig, wp4::WeightMethod::Region, opt);
    const auto normals = vertexNormals(sub);
    const auto measSubL = radiusMask(sub.pos, shL, 0.075);
    // slack influence (crease, cosine falloff)
    const D3 creaseL = shL + D3(-0.015, -0.050, 0), creaseR = shR + D3(0.015, -0.050, 0);
    const double inflR = 0.065;
    std::vector<double> fall(sub.pos.size(), 0);
    for (size_t v = 0; v < sub.pos.size(); ++v) {
        const double d = std::min((sub.pos[v] - creaseL).length(), (sub.pos[v] - creaseR).length());
        if (d < inflR) fall[v] = 0.5 * (1 + std::cos(3.14159265358979 * d / inflR));
    }
    say(fmt("[load] orig=%zu sub=%zu subFaces=%zu measSubL=%zu", ctx.body.pos.size(), sub.pos.size(), sub.faces.size(),
            static_cast<size_t>(std::count(measSubL.begin(), measSubL.end(), true))));

    const int W = 360, H = 720;
    ht::Camera front = ht::makeCamera("front", 0, 0, W, H);
    { std::vector<ht::Camera> v{front}; std::vector<const std::vector<D3>*> s{&ctx.body.pos}; ht::fitSharedFrames(v, s); front = v[0]; }

    const std::vector<double> targets = {90, 120, 150};
    const std::vector<double> slacks = {0.0, 0.002, 0.005, 0.008, 0.012};
    std::string csv = "angle,variant,slack_mm,axEdgeMax_L,axEdgeP99_L,axFlipRate_L,axArea_L,selfInt,verts\n";
    std::string md = "# H4 axilla slack topology (generated)\n\n";
    md += "Uniform 1-level subdivision + local inward-normal rest slack (crease falloff). Fixed measurement mask radius 0.075. slack=0 = pure subdivision control. Weights regenerated on subdivided mesh (reused across small slack, documented approx).\n\n";

    for (double theta : targets) {
        const wp4::Pose pose{"abduction", {{"upper_arm.L", 2, theta}, {"upper_arm.R", 2, -theta}}};
        const auto g = wp4::poseGlobals(rig, pose);
        const auto skin = wp4::skinMatrices(rig, g);
        // original baseline
        const auto posedOrig = wp4::skinPositions(ctx.body.pos, wOrig, skin);
        const auto bL = evalMask(ctx.body, ctx.topo, ctx.body.pos, posedOrig, measOrigL);
        const size_t bSI = selfIntPairs(ctx.body, posedOrig);
        csv += fmt("%.0f,baseline,0,%.4f,%.4f,%.4f,%.4f,%zu,%zu\n", theta, bL.edgeMax, bL.edgeP99, bL.flipRate, bL.areaRatio, bSI, ctx.body.pos.size());
        md += fmt("## abduction %.0f deg  baseline edgeMax=%.2f P99=%.2f flipRate=%.3f selfInt=%zu\n\n", theta, bL.edgeMax, bL.edgeP99, bL.flipRate, bSI);
        md += "| variant | slack_mm | axEdgeMax_L | axP99_L | flipRate_L | area_L | selfInt |\n|---|---|---|---|---|---|---|\n";
        md += fmt("| baseline | 0 | %.2f | %.2f | %.3f | %.3f | %zu |\n", bL.edgeMax, bL.edgeP99, bL.flipRate, bL.areaRatio, bSI);
        for (double slack : slacks) {
            auto rest = sub.pos;
            for (size_t v = 0; v < rest.size(); ++v) if (fall[v] > 0) rest[v] = rest[v] - normals[v] * (slack * fall[v]);
            const auto posed = wp4::skinPositions(rest, wSub, skin);
            const auto mL = evalMask(sub, subTopo, rest, posed, measSubL);
            const size_t si = selfIntPairs(sub, posed);
            const std::string var = slack == 0 ? "subdiv-only" : "subdiv+slack";
            csv += fmt("%.0f,%s,%.1f,%.4f,%.4f,%.4f,%.4f,%zu,%zu\n", theta, var.c_str(), slack * 1000, mL.edgeMax, mL.edgeP99, mL.flipRate, mL.areaRatio, si, sub.pos.size());
            md += fmt("| %s | %.1f | %.2f | %.2f | %.3f | %.3f | %zu |\n", var.c_str(), slack * 1000, mL.edgeMax, mL.edgeP99, mL.flipRate, mL.areaRatio, si);
            say(fmt("[t%.0f %s %.0fmm] edgeMax=%.2f P99=%.2f flipRate=%.3f selfInt=%zu", theta, var.c_str(), slack * 1000, mL.edgeMax, mL.edgeP99, mL.flipRate, si));
            if (theta == 150 && (slack == 0.0 || slack == 0.008)) {
                ht::RenderSurface s{&sub, &posed, &regionsSub, &wSub, &hr};
                const std::string tag = "t150-" + var + std::to_string(static_cast<int>(slack * 1000));
                ht::writePngFile(outDir + "/images/" + tag + "-front-clay.png", ht::renderSurface(s, front, ht::ShadeMode::Clay, false));
                ht::Camera cu = ht::makeCamera("cu", 25, 8, 320, 320);
                ht::fitCameraToBox(cu, shL - D3(0.12, 0.12, 0.12), shL + D3(0.12, 0.12, 0.12));
                ht::writePngFile(outDir + "/images/" + tag + "-axilla-clay.png", ht::renderSurface(s, cu, ht::ShadeMode::Clay, true));
                ht::writePngFile(outDir + "/images/" + tag + "-axilla-wire.png", ht::renderSurface(s, cu, ht::ShadeMode::Wireframe, true));
            }
        }
        md += "\n";
    }
    ht::writeFile(outDir + "/axilla-topology.csv", csv);
    ht::writeFile(outDir + "/axilla-topology-summary.md", md);
    ht::writeFile(outDir + "/run.log", log);
    say("[done] H4 axilla slack topology complete");
    ht::writeFile(outDir + "/run.log", log);
    return 0;
}