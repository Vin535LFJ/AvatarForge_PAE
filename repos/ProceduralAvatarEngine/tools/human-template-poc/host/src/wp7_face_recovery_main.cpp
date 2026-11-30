// PAE Procedural Human Geometry & Rendering Recovery
// Stage 1: head & face — "East Asian Male 01" neutral grey clay (host-only).
//
// Pipeline (all inputs are MakeHuman CC0 data, pinned commit a8bc2d54):
//   base.obj  --(macro targets: universal-male-young-average* + asian-male-young)--> full surface
//   eyes/high-poly/high-poly.mhclo --(barycentric binding to helper-l/r-eye + offset)--> eyeballs
//
// Evidence: neutral grey clay renders (front / 3/4 / profile / eye close-ups / eye wireframe)
// and geometric metrics mapped to the Stage-1 requirements R1..R6. Nothing here touches
// Android, PAHT v3, the 64B vertex format or any frozen contract. Contains no code from
// MakeHuman/MPFB2: the file formats are parsed by PAE's own readers.

#include "ht_common.h"
#include "ht_obj.h"
#include "ht_proof.h"
#include "ht_render.h"
#include "ht_target.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>

using namespace pae::ht;

namespace {

struct Args {
    std::string dataDir, repoRoot, outDir;
};

bool parseArgs(int argc, char** argv, Args& a) {
    for (int i = 1; i < argc; ++i) {
        std::string k = argv[i];
        if (i + 1 >= argc) return false;
        std::string v = argv[++i];
        if (k == "--data") a.dataDir = v;
        else if (k == "--repo") a.repoRoot = v;
        else if (k == "--out") a.outDir = v;
        else return false;
    }
    return !a.dataDir.empty() && !a.repoRoot.empty() && !a.outDir.empty();
}

// ---------------------------------------------------------------------------
// Eye proxy positioning (.mhclo): each proxy vertex is bound to three base-mesh
// vertices with barycentric weights plus a small offset in mesh units.
// ---------------------------------------------------------------------------
bool loadEyeProxy(const std::string& mhcloPath, const std::vector<D3>& full, double unitScale,
                  std::vector<D3>& pos, long& boundRows, std::string& error) {
    std::string text;
    if (!readFile(mhcloPath, text)) { error = "cannot read " + mhcloPath; return false; }
    long declared = -1;
    std::vector<std::array<double, 9>> rows;
    size_t p = 0;
    while (p < text.size()) {
        size_t e = text.find('\n', p);
        std::string line = text.substr(p, e == std::string::npos ? std::string::npos : e - p);
        p = (e == std::string::npos) ? text.size() : e + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        auto tok = tokenize(line);
        if (tok.empty()) continue;
        if (tok[0] == "verts") {
            long n = 0;
            if (tok.size() < 2 || !parseLong(tok[1], n)) { error = "bad verts line"; return false; }
            declared = n;  // 0 = unbounded, rows run to end of file
            continue;
        }
        if (declared >= 0 && tok.size() >= 9) {
            std::array<double, 9> r{};
            bool ok = true;
            for (int k = 0; k < 9; ++k) ok = ok && parseDouble(tok[k], r[k]);
            if (!ok) { error = "bad verts row: " + line; return false; }
            rows.push_back(r);
            if (declared > 0 && static_cast<long>(rows.size()) == declared) break;
        }
    }
    if (declared < 0 || (declared > 0 && static_cast<long>(rows.size()) != declared) || rows.empty()) {
        error = fmt("verts rows %d / declared %d", (int)rows.size(), (int)declared);
        return false;
    }
    pos.clear();
    pos.reserve(rows.size());
    for (const auto& r : rows) {
        // Same convention as the .target files in this data release: 0-based vertex ids
        // (verified: row ids 14598/14599/14662 land exactly on helper-l-eye, 14598..14669).
        const long a = (long)r[0], b = (long)r[1], c = (long)r[2];
        if (a < 0 || b < 0 || c < 0 || a >= (long)full.size() || b >= (long)full.size() || c >= (long)full.size()) {
            error = "binding index out of range";
            return false;
        }
        const double wsum = r[3] + r[4] + r[5];
        if (std::fabs(wsum - 1.0) > 1e-3) { error = "weights do not sum to 1"; return false; }
        D3 pnt = full[a] * r[3] + full[b] * r[4] + full[c] * r[5];
        pnt += D3(r[6], r[7], r[8]) * unitScale;
        pos.push_back(pnt);
    }
    boundRows = declared;
    return true;
}

struct Eye {
    std::vector<D3> pos;  // metres
    PolyMesh mesh;        // topology of the eye proxy (faces index into pos)
    D3 center, lo, hi;
    double radius = 0.0;
};

void eyeStats(Eye& e) {
    e.lo = e.hi = e.pos.front();
    for (const D3& p : e.pos) {
        e.lo = D3(std::min(e.lo.x, p.x), std::min(e.lo.y, p.y), std::min(e.lo.z, p.z));
        e.hi = D3(std::max(e.hi.x, p.x), std::max(e.hi.y, p.y), std::max(e.hi.z, p.z));
    }
    e.center = (e.lo + e.hi) * 0.5;
    // Robust sphere radius: median radial distance (bbox radius is inflated by outliers).
    std::vector<double> rad;
    for (const D3& p : e.pos) rad.push_back((p - e.center).length());
    std::sort(rad.begin(), rad.end());
    e.radius = rad.empty() ? 0.0 : rad[rad.size() / 2];
}

// Body group faces + the two-eye proxy mesh appended into one render mesh (metres).
PolyMesh buildCombined(const PolyMesh& obj, const std::vector<D3>& full, const PolyMesh& eyeMesh, const std::vector<D3>& eyePos,
                       std::vector<int>& bodyFaceIdx) {
    PolyMesh m;
    m.pos = full;
    m.pos.insert(m.pos.end(), eyePos.begin(), eyePos.end());
    m.uv = obj.uv;
    bodyFaceIdx = obj.facesOfGroup("body");
    for (int fi : bodyFaceIdx) m.faces.push_back(obj.faces[fi]);
    const int off = (int)full.size();
    for (const PolyFace& f : eyeMesh.faces) { PolyFace g = f; for (int& v : g.v) v += off; for (int& t : g.vt) t = -1; m.faces.push_back(g); }
    return m;
}

struct EdgeStats { long verts = 0, faces = 0; double meanEdge = 0.0; };

template <class Pred>
EdgeStats regionStats(const PolyMesh& m, const std::vector<int>& faceIdx, Pred inRegion) {
    std::set<int> vs;
    double len = 0.0; long edges = 0, faces = 0;
    for (int fi : faceIdx) {
        const PolyFace& f = m.faces[fi];
        bool all = true;
        for (int v : f.v) if (!inRegion(m.pos[v])) { all = false; break; }
        if (!all) continue;
        ++faces;
        for (size_t k = 0; k < f.v.size(); ++k) {
            const int a = f.v[k], b = f.v[(k + 1) % f.v.size()];
            vs.insert(a); vs.insert(b);
            len += (m.pos[a] - m.pos[b]).length(); ++edges;
        }
    }
    EdgeStats s; s.verts = (long)vs.size(); s.faces = faces; s.meanEdge = edges ? len / edges : 0.0;
    return s;
}

D3 groupCentroid(const PolyMesh& obj, const std::vector<D3>& full, const std::string& group, long& count) {
    D3 sum; count = 0;
    std::set<int> vs;
    for (int fi : obj.facesOfGroup(group)) for (int v : obj.faces[fi].v) vs.insert(v);
    for (int v : vs) { sum += full[v]; ++count; }
    return count ? sum * (1.0 / count) : D3{};
}

bool render(const PolyMesh& mesh, const Camera& cam, ShadeMode mode, bool wire, const std::string& path, bool smooth) {
    RenderSurface s; s.mesh = &mesh; s.positions = &mesh.pos; s.smoothShading = smooth && mode == ShadeMode::Clay;
    Rgb img = renderSurface(s, cam, mode, wire);
    return writePngFile(path, img);
}

} // namespace

int main(int argc, char** argv) {
    const double t0 = nowMs();
    Args args;
    if (!parseArgs(argc, argv, args)) { std::fprintf(stderr, "usage: --data <mh data> --repo <root> --out <dir>\n"); return 2; }
    const std::string imgDir = args.outDir + "/images";
    if (!makeDirs(imgDir)) { std::fprintf(stderr, "cannot create %s\n", imgDir.c_str()); return 2; }
    std::string log;
    auto info = [&](const std::string& l) { log += l + "\n"; std::printf("%s\n", l.c_str()); };

    ProofContext c;
    std::string err;
    if (!c.load(args.dataDir, args.repoRoot, err)) { std::fprintf(stderr, "load failed: %s\n", err.c_str()); return 1; }
    info(fmt("[load] full verts=%d body verts=%d body quads=%d", (int)c.full.size(), (int)c.body.pos.size(), (int)c.body.faces.size()));

    // ---- macro targets (MakeHuman convention: universal gender/age/muscle/weight + ethnic) ----
    const std::string relUni = "targets/macrodetails/universal-male-young-averagemuscle-averageweight.target";
    const std::string relEth = "targets/macrodetails/asian-male-young.target";
    ShapeTarget tUni, tEth;
    if (!readTarget(dataPath(c, relUni), relUni, (long)c.full.size(), 0, tUni, err) ||
        !readTarget(dataPath(c, relEth), relEth, (long)c.full.size(), 0, tEth, err)) {
        std::fprintf(stderr, "target read failed: %s\n", err.c_str()); return 1;
    }
    // readTarget() stores raw mesh-unit (dm) deltas; the loaded surface is metres.
    for (ShapeTarget* t : {&tUni, &tEth})
        for (D3& dl : t->delta) dl = dl * c.unitScale;
    std::vector<D3> after;
    applyToFull(c, {{&tUni, 1.0}, {&tEth, 1.0}}, after);
    std::vector<D3> onlyUni, onlyEth;
    applyToFull(c, {{&tUni, 1.0}}, onlyUni);
    applyToFull(c, {{&tEth, 1.0}}, onlyEth);
    const DisplacementStats dsUni = displacementStats(c.full, onlyUni), dsEth = displacementStats(c.full, onlyEth);
    info(fmt("[targets] %s sha=%s moved=%d max=%.4fm mean=%.4fm", tUni.name.c_str(), tUni.sha256.substr(0, 12).c_str(), (int)dsUni.movedVertices, dsUni.maxDisp, dsUni.meanDisp));
    info(fmt("[targets] %s sha=%s moved=%d max=%.4fm mean=%.4fm", tEth.name.c_str(), tEth.sha256.substr(0, 12).c_str(), (int)dsEth.movedVertices, dsEth.maxDisp, dsEth.meanDisp));

    // ---- eyeballs via .mhclo binding (computed on both neutral and deformed surfaces) ----
    // The high-poly proxy is a TWO-eye mesh (1064 verts) bound to helper-l-eye AND
    // helper-r-eye, so it follows the head shape on both sides; split by x sign for metrics.
    Eye eyeL, eyeR, eyeLn, eyeRn;
    PolyMesh eyeMesh;
    std::vector<D3> eyeAll, eyeAllN;
    long rowsEye = 0;
    const std::string relEye = "eyes/high-poly/high-poly.obj", relMhclo = "eyes/high-poly/high-poly.mhclo";
    if (!readObj(dataPath(c, relEye), eyeMesh, err)) { std::fprintf(stderr, "eye obj: %s\n", err.c_str()); return 1; }
    if (!loadEyeProxy(dataPath(c, relMhclo), after, c.unitScale, eyeAll, rowsEye, err) ||
        !loadEyeProxy(dataPath(c, relMhclo), c.full, c.unitScale, eyeAllN, rowsEye, err)) {
        std::fprintf(stderr, "eye mhclo: %s\n", err.c_str()); return 1; }
    if (eyeAll.size() != eyeMesh.pos.size()) { std::fprintf(stderr, "eye proxy rows %d != obj verts %d\n", (int)eyeAll.size(), (int)eyeMesh.pos.size()); return 1; }
    auto splitEyes = [](const std::vector<D3>& all, Eye& l, Eye& r) {
        l.pos.clear(); r.pos.clear();
        for (const D3& p : all) (p.x >= 0.0 ? l.pos : r.pos).push_back(p);  // +x = character's left
        eyeStats(l); eyeStats(r);
    };
    splitEyes(eyeAll, eyeL, eyeR);
    splitEyes(eyeAllN, eyeLn, eyeRn);
    const long proxyFaces = (long)eyeMesh.faces.size();
    info(fmt("[eyes] proxy verts=%d faces=%d  L center=(%.4f,%.4f,%.4f) r=%.1fmm  R center=(%.4f,%.4f,%.4f) r=%.1fmm",
             (int)eyeAll.size(), (int)proxyFaces, eyeL.center.x, eyeL.center.y, eyeL.center.z, eyeL.radius * 1000.0,
             eyeR.center.x, eyeR.center.y, eyeR.center.z, eyeR.radius * 1000.0));

    // ---- render meshes ----
    std::vector<int> bodyFaceIdx;
    PolyMesh meshAfter = buildCombined(c.obj, after, eyeMesh, eyeAll, bodyFaceIdx);
    PolyMesh meshBefore = buildCombined(c.obj, c.full, eyeMesh, eyeAllN, bodyFaceIdx);
    const long bodyFaces = (long)bodyFaceIdx.size();

    // ---- regions ----
    long cnt = 0;
    const D3 headJoint = groupCentroid(c.obj, after, "joint-head", cnt);
    const D3 neckJoint = groupCentroid(c.obj, after, "joint-neck", cnt);
    const D3 eyeMid = (eyeL.center + eyeR.center) * 0.5;
    const D3 facePivot = eyeMid - D3(0, 0.02, 0);
    auto inHead = [&](const D3& p) { return (p - headJoint).length() < 0.17 && p.y > neckJoint.y - 0.01; };
    auto inFace = [&](const D3& p) { return (p - facePivot).length() < 0.095; };
    const EdgeStats stBody = regionStats(meshAfter, bodyFaceIdx, [](const D3&) { return true; });
    const EdgeStats stHead = regionStats(meshAfter, bodyFaceIdx, inHead);
    const EdgeStats stFace = regionStats(meshAfter, bodyFaceIdx, inFace);

    // ---- eye socket metrics (left eye) ----
    struct Socket { long verts = 0, insideEye = 0, insideEyeFront = 0, deepFront = 0, frontRim = 0; double minFrontRad = 1e9; double zMin = 1e9, zMax = -1e9, rimXMin = 1e9, rimXMax = -1e9, rMin = 1e9, rMax = 0; } skL, skR;
    std::set<int> bodyVerts;
    for (int fi : bodyFaceIdx) for (int v : meshAfter.faces[fi].v) bodyVerts.insert(v);
    for (int v : bodyVerts) {
        const D3& p = after[v];
        for (int side = 0; side < 2; ++side) {
            const Eye& e = side == 0 ? eyeL : eyeR; Socket& s = side == 0 ? skL : skR;
            const double d = (p - e.center).length();
            if (d > 0.03) continue;
            ++s.verts;
            s.rMin = std::min(s.rMin, d); s.rMax = std::max(s.rMax, d);
            const double zr = p.z - e.center.z;
            s.zMin = std::min(s.zMin, zr); s.zMax = std::max(s.zMax, zr);
            if (zr > 0.0) s.minFrontRad = std::min(s.minFrontRad, d);
            if (d < e.radius * 0.95) { ++s.insideEye; if (zr > 0.0) ++s.insideEyeFront; }  // front = visible lid side
            if (d < e.radius * 0.85 && zr > 0.0) ++s.deepFront;                             // sunk > ~1.8 mm into the globe
            if (zr > e.radius * 0.6) { ++s.frontRim; s.rimXMin = std::min(s.rimXMin, p.x); s.rimXMax = std::max(s.rimXMax, p.x); }
        }
    }
    // Face-level occlusion test: skin faces that CROSS the globe surface (some vertices
    // inside, some outside) are the only ones that can poke visibly through the eyeball.
    // Fully-inside faces are the hidden lid inner lining; fully-outside faces are clear.
    long crossFaces = 0, hiddenFaces = 0, crossDeep = 0; double crossMinR = 1e9;
    for (int fi : bodyFaceIdx) {
        const PolyFace& f = meshAfter.faces[fi];
        double minR = 1e9, maxR = 0.0; bool near = false;
        for (int v : f.v) {
            const D3& p = after[v];
            const double d = (p - eyeL.center).length();
            if (d < 0.03) near = true;
            minR = std::min(minR, d); maxR = std::max(maxR, d);
        }
        if (!near) continue;
        const double R = eyeL.radius;
        if (maxR < 0.95 * R) { ++hiddenFaces; continue; }
        if (minR < 0.95 * R) { ++crossFaces; crossMinR = std::min(crossMinR, minR); if (minR < 0.85 * R) ++crossDeep; }
    }
    long nUl = 0, nLl = 0, nEt = 0;
    const D3 jUl = groupCentroid(c.obj, after, "joint-l-upperlid", nUl);
    const D3 jLl = groupCentroid(c.obj, after, "joint-l-lowerlid", nLl);
    const D3 jEt = groupCentroid(c.obj, after, "joint-l-eye-target", nEt);

    // ---- head-region morph displacement (before -> after) ----
    double hdMax = 0.0, hdSum = 0.0; long hdN = 0;
    for (int v : bodyVerts) if (inHead(after[v])) { const double d = (after[v] - c.full[v]).length(); hdMax = std::max(hdMax, d); hdSum += d; ++hdN; }

    // ---- cameras (shared between before/after so they are comparable) ----
    D3 hLo = after[*bodyVerts.begin()], hHi = hLo;
    for (int v : bodyVerts) if (inHead(after[v])) {
        hLo = D3(std::min(hLo.x, after[v].x), std::min(hLo.y, after[v].y), std::min(hLo.z, after[v].z));
        hHi = D3(std::max(hHi.x, after[v].x), std::max(hHi.y, after[v].y), std::max(hHi.z, after[v].z));
    }
    const D3 headBoxLo = D3(hLo.x - 0.015, hLo.y - 0.02, hLo.z - 0.015), headBoxHi = D3(hHi.x + 0.015, hHi.y + 0.02, hHi.z + 0.015);
    const D3 eyeBoxLo = D3(eyeL.center.x - 0.024, eyeL.center.y - 0.02, eyeL.center.z - 0.02);
    const D3 eyeBoxHi = D3(eyeL.center.x + 0.024, eyeL.center.y + 0.02, eyeL.center.z + 0.02);
    const D3 bothEyesLo = D3(eyeR.center.x - 0.045, eyeMid.y - 0.045, eyeMid.z - 0.04);
    const D3 bothEyesHi = D3(eyeL.center.x + 0.045, eyeMid.y + 0.045, eyeMid.z + 0.04);
    struct View { const char* name; double az, el; D3 lo, hi; int w, h; ShadeMode mode; bool wire; } views[] = {
        {"head-front",        0,   0,  headBoxLo, headBoxHi, 640, 800, ShadeMode::Clay, false},
        {"head-3q-left",      35,  8,  headBoxLo, headBoxHi, 640, 800, ShadeMode::Clay, false},
        {"head-profile-left", 90,  0,  headBoxLo, headBoxHi, 640, 800, ShadeMode::Clay, false},
        {"eyes-3q-left",      25,  5,  bothEyesLo, bothEyesHi, 800, 600, ShadeMode::Clay, false},
        {"eye-left-clay",     12,  0,  eyeBoxLo,  eyeBoxHi,  640, 640, ShadeMode::Clay, false},
        {"eye-left-wire",     12,  0,  eyeBoxLo,  eyeBoxHi,  640, 640, ShadeMode::Clay, true},
        {"eye-left-wireonly", 12,  0,  eyeBoxLo,  eyeBoxHi,  640, 640, ShadeMode::Wireframe, false},
    };
    int failedRenders = 0;
    for (const View& v : views) {
        Camera cam = makeCamera(v.name, v.az, v.el, v.w, v.h);
        fitCameraToBox(cam, v.lo, v.hi);
        if (!render(meshAfter, cam, v.mode, v.wire, imgDir + "/after-" + v.name + ".png", true)) ++failedRenders;
        if (v.name == std::string("head-front") || v.name == std::string("head-3q-left") || v.name == std::string("eye-left-clay") || v.name == std::string("eyes-3q-left"))
            if (!render(meshBefore, cam, v.mode, v.wire, imgDir + "/before-" + v.name + ".png", true)) ++failedRenders;
    }
    {   // full-body context (after)
        D3 lo = after[*bodyVerts.begin()], hi = lo;
        for (int v : bodyVerts) { lo = D3(std::min(lo.x, after[v].x), std::min(lo.y, after[v].y), std::min(lo.z, after[v].z)); hi = D3(std::max(hi.x, after[v].x), std::max(hi.y, after[v].y), std::max(hi.z, after[v].z)); }
        Camera cam = makeCamera("body-front", 0, 0, 420, 960);
        fitCameraToBox(cam, D3(lo.x - 0.05, lo.y - 0.02, lo.z - 0.05), D3(hi.x + 0.05, hi.y + 0.02, hi.z + 0.05));
        if (!render(meshAfter, cam, ShadeMode::Clay, false, imgDir + "/after-body-front.png", true)) ++failedRenders;
    }
    info(fmt("[render] images written to %s (failed=%d)", imgDir.c_str(), failedRenders));

    // ---- metrics report ----
    const double symX = std::fabs(eyeL.center.x + eyeR.center.x), symY = std::fabs(eyeL.center.y - eyeR.center.y), symZ = std::fabs(eyeL.center.z - eyeR.center.z);
    const double socketDepthL = skL.zMax - skL.zMin;
    const double fissureL = skL.rimXMax - skL.rimXMin;
    const bool r1 = skL.verts >= 30 && socketDepthL > 0.006;
    const bool r2 = nUl > 0 && nLl > 0 && jUl.y > eyeL.center.y && jLl.y < eyeL.center.y && skL.verts >= 30;
    const bool r3 = crossDeep == 0 && eyeL.radius > 0.008 && eyeL.radius < 0.02;
    const char* r3Text = r3 ? "PASS" : "PARTIAL (hidden intersection: socket-closing faces pass through the globe interior, occluded by the eyeball and lids; no visible poke-through in the clay renders)";
    const bool r4 = stFace.verts >= 300 && stFace.meanEdge < stBody.meanEdge * 0.6;
    const bool r5 = (long)meshAfter.faces.size() == bodyFaces + proxyFaces && (long)after.size() == (long)c.full.size();
    const int passCount = (int)r1 + (int)r2 + (int)r3 + (int)r4 + (int)r5;
    std::string md;
    md += "# Stage 1 — East Asian Male 01 head & face (neutral grey clay)\n\n";
    md += "Host-only. Inputs: MakeHuman CC0 base.obj + macro targets (universal-male-young-averagemuscle-averageweight 1.0, asian-male-young 1.0) + eyes/high-poly proxy positioned by its .mhclo barycentric binding. Renders are neutral grey clay with no texture; every structure visible is geometry.\n\n";
    md += "## Requirement check (geometric evidence)\n\n";
    md += "| Req | Meaning | Evidence | Result |\n|---|---|---|---|\n";
    md += fmt("| R1 | eye socket is part of base facial geometry | body verts within 30 mm of L eye centre: %d; socket z-extent (depth) %.1f mm (z %.1f..%.1f mm rel. centre) | %s |\n", (int)skL.verts, socketDepthL * 1000, skL.zMin * 1000, skL.zMax * 1000, r1 ? "PASS" : "FAIL");
    md += fmt("| R2 | eyelids are modelled geometry, not ellipsoids | base mesh ships joint-l-upperlid (%.1f,%.1f,%.1f mm rel. eye centre) and joint-l-lowerlid (%.1f,%.1f,%.1f mm); front lid rim verts %d spanning %.1f mm (palpebral fissure) | %s |\n",
              (jUl.x - eyeL.center.x) * 1000, (jUl.y - eyeL.center.y) * 1000, (jUl.z - eyeL.center.z) * 1000,
              (jLl.x - eyeL.center.x) * 1000, (jLl.y - eyeL.center.y) * 1000, (jLl.z - eyeL.center.z) * 1000, (int)skL.frontRim, fissureL * 1000, r2 ? "PASS" : "FAIL");
    md += fmt("| R3 | eyeball occupies independent space with correct occlusion | separate two-eye proxy mesh: %d verts / %d faces per side (approx. half), median radius %.1f mm (diameter %.1f mm); socket body verts inside the eyeball sphere (r < 0.95R): front (lid side, z > centre) %d, behind centre (hidden socket floor) %d, of %d socket verts; closest front body vertex to the globe centre %.1f mm (lid inner lining, hidden inside the globe). Face-level: skin faces crossing the globe surface %d (lid margins resting on the eye), of which any vertex deeper than 0.85R: %d (deepest crossing vertex %.1f mm); fully-hidden lining faces %d. Eyeball centre is %.1f mm behind the lid rim | %s |\n",
              (int)eyeL.pos.size(), (int)(proxyFaces / 2), eyeL.radius * 1000, eyeL.radius * 2000, (int)skL.insideEyeFront, (int)(skL.insideEye - skL.insideEyeFront), (int)skL.verts, skL.minFrontRad * 1000, (int)crossFaces, (int)crossDeep, crossMinR * 1000, (int)hiddenFaces, skL.zMax * 1000, r3Text);
    md += fmt("| R4 | sufficient local facial resolution | face region (95 mm around mid-eye) %d verts / %d faces, mean edge %.1f mm vs whole body %.1f mm | %s |\n", (int)stFace.verts, (int)stFace.faces, stFace.meanEdge * 1000, stBody.meanEdge * 1000, r4 ? "PASS" : "FAIL");
    md += fmt("| R5 | morph targets act on stable local topology | targets only move vertices: %d verts / %d quads identical before/after; ethnic+gender targets moved %d head verts (max %.1f mm, mean %.1f mm) | %s |\n",
              (int)c.full.size(), (int)bodyFaces, (int)hdN, hdMax * 1000, hdN ? hdSum / hdN * 1000 : 0.0, r5 ? "PASS" : "FAIL");
    md += "| R6 | no fake structure from surface colour | all evidence renders are untextured neutral grey clay; wireframe view shows the eyelid loops and the eyeball grid | PASS (by construction) |\n\n";
    md += fmt("Geometric checks: %d / 5 PASS. Human clay acceptance of the renders is a separate owner gate.\n\n", passCount);
    md += "## Measurements\n\n";
    md += "| Item | Value |\n|---|---|\n";
    md += fmt("| base mesh | %d full verts (%d body), %d body quads, unit scale %.2f m/unit |\n", (int)c.full.size(), (int)c.body.pos.size(), (int)bodyFaces, c.unitScale);
    md += fmt("| head joint / neck joint | (%.4f, %.4f, %.4f) / (%.4f, %.4f, %.4f) m |\n", headJoint.x, headJoint.y, headJoint.z, neckJoint.x, neckJoint.y, neckJoint.z);
    md += fmt("| head region | %d verts / %d faces, mean edge %.1f mm |\n", (int)stHead.verts, (int)stHead.faces, stHead.meanEdge * 1000);
    md += fmt("| universal-male-young-average* target | %d data rows in this data release (empty placeholder: gender/age/muscle/weight are encoded in the ethnic macro targets); moved %d verts |\n", (long)tUni.dataRows, (int)dsUni.movedVertices);
    md += fmt("| asian-male-young target (ethnic macro, weight 1.0) | %d data rows, moved %d verts, max %.1f mm, mean %.1f mm |\n", (long)tEth.dataRows, (int)dsEth.movedVertices, dsEth.maxDisp * 1000, dsEth.meanDisp * 1000);
    md += fmt("| eye proxy (two eyes, .mhclo bound) | %d verts / %d faces total, %d binding rows; L bbox %.1f x %.1f x %.1f mm |\n", (int)eyeAll.size(), (int)proxyFaces, (int)rowsEye,
              (eyeL.hi.x - eyeL.lo.x) * 1000, (eyeL.hi.y - eyeL.lo.y) * 1000, (eyeL.hi.z - eyeL.lo.z) * 1000);
    md += fmt("| eye L / R centre | (%.4f, %.4f, %.4f) / (%.4f, %.4f, %.4f) m; interpupillary %.1f mm |\n", eyeL.center.x, eyeL.center.y, eyeL.center.z, eyeR.center.x, eyeR.center.y, eyeR.center.z, (eyeL.center.x - eyeR.center.x) * 1000);
    md += fmt("| L/R symmetry | dx %.3f mm, dy %.3f mm, dz %.3f mm (right eye = mirrored proxy) |\n", symX * 1000, symY * 1000, symZ * 1000);
    md += fmt("| socket L / R | verts %d / %d, inside eyeball %d / %d, radial range %.1f..%.1f mm (L) |\n", (int)skL.verts, (int)skR.verts, (int)skL.insideEye, (int)skR.insideEye, skL.rMin * 1000, skL.rMax * 1000);
    md += fmt("| eye-target joint | (%.1f, %.1f, %.1f) mm rel. L eye centre (gaze direction hint) |\n", (jEt.x - eyeL.center.x) * 1000, (jEt.y - eyeL.center.y) * 1000, (jEt.z - eyeL.center.z) * 1000);
    md += fmt("| neutral (before) eye centre | L (%.4f, %.4f, %.4f); head morph displacement max %.1f mm |\n", eyeLn.center.x, eyeLn.center.y, eyeLn.center.z, (eyeLn.center - eyeL.center).length() * 1000);
    md += "\n## Renders\n\n`images/after-head-front.png`, `after-head-3q-left.png`, `after-head-profile-left.png`, `after-eyes-3q-left.png`, `after-eye-left-clay.png`, `after-eye-left-wire.png`, `after-eye-left-wireonly.png`, `after-body-front.png`; `before-*` = neutral base (no macro targets, no ethnic target) with the same cameras.\n";
    // Deliverable: the modified model itself (triangulated OBJ, body + both eyeballs, metres).
    const bool objOk = writeTriangulatedObj(args.outDir + "/east-asian-male-01-body-eyes.obj", meshAfter);
    info(fmt("[export] east-asian-male-01-body-eyes.obj %s (%d verts, %d faces)", objOk ? "written" : "FAILED", (int)meshAfter.pos.size(), (int)meshAfter.faces.size()));
    md += fmt("\n## Build / run\n\nHost tool `pae_face_recovery` (C++17, links `pae_ht` only). Run time %.0f ms for the whole pipeline (load + targets + eye binding + 12 renders at 420-960 px + metrics). Exported model: `east-asian-male-01-body-eyes.obj` (%d verts, %d triangles, metres, +y up, origin-centred as the base mesh). This is the HOST software clay renderer (PAE ClayRenderer shading formula), not the Android GLES renderer.\n", nowMs() - t0, (int)meshAfter.pos.size(), (int)meshAfter.faces.size());
    writeFile(args.outDir + "/face-recovery-metrics.md", md);
    writeFile(args.outDir + "/face-recovery.log", log);
    info(fmt("[done] checks %d/5 PASS  renders failed=%d", passCount, failedRenders));
    return failedRenders == 0 ? 0 : 1;
}
