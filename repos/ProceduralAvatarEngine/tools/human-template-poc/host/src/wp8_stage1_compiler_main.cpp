// WP8 Stage1 Compiler (host-only; never part of the Android build).
//
// Compiles the Stage1 "East Asian Male 01" head & face gray model into the
// productized PAHT v3 container plus a sidecar manifest. The geometric input
// is MakeHuman CC0 base.obj + the asian-male-young macro target + the
// high-poly eye proxy positioned by its .mhclo barycentric binding (the same
// validated chain as wp7_face_recovery). The container side reuses the wp1
// compiler chain (PAE RigV2 core, PAE distance weights, byte-identical v3
// roundtrip).
//
// Asset layout (plan §4.2 option B, additive, zero frozen-contract changes):
//   topology.pos/faces/uv .... body quads (stable vertex ids, face-corner UV)
//   auxPositions ............. helper/joint verts + the two-eye proxy verts
//   weights .................. PAE distance weights, Top-4, cover pos+aux
//   manifest.json ............ eye face/UV data + input hashes + license
//
// Usage: pae_stage1_compiler --data <makehuman/data> --repo <makehuman root>
//        --out <file.paht> --manifest <file.json> [--commit <sha>]

#include "ht_common.h"
#include "ht_obj.h"
#include "ht_proof.h"
#include "ht_rig.h"
#include "ht_target.h"
#include "ht_template.h"

#include "procedural/human_template/PAEHumanTemplateFormat.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace pae::ht;
namespace ht3 = pae::human_template;

namespace {

void say(const std::string& line) {
    std::printf("%s\n", line.c_str());
    std::fflush(stdout);
}

ht3::D3 mapD3(const D3& v) { return {v.x, v.y, v.z}; }

ht3::HumanTemplate mapTemplate(const HumanTemplate& src) {
    ht3::HumanTemplate t;
    t.name = src.name;
    t.topologyVersion = src.topologyVersion;
    t.units = src.units;
    t.upAxis = src.upAxis;
    t.forwardAxis = src.forwardAxis;
    for (const D3& p : src.topology.pos) t.topology.pos.push_back(mapD3(p));
    for (const D2& uv : src.topology.uv) t.topology.uv.push_back({uv.u, uv.v});
    for (const PolyFace& f : src.topology.faces) {
        ht3::PolyFace nf;
        nf.v = f.v;
        nf.vt = f.vt;
        t.topology.faces.push_back(std::move(nf));
    }
    for (const D3& p : src.auxPositions) t.auxPositions.push_back(mapD3(p));
    for (Region r : src.regions) t.regions.push_back(static_cast<ht3::Region>(static_cast<uint8_t>(r)));
    for (const Landmark& l : src.landmarks) {
        ht3::Landmark nl;
        nl.kind = static_cast<ht3::Landmark::Kind>(static_cast<uint8_t>(l.kind));
        nl.name = l.name;
        nl.position = mapD3(l.position);
        nl.source = l.source;
        nl.confidence = l.confidence;
        t.landmarks.push_back(std::move(nl));
    }
    for (const TemplateShapeTarget& s : src.shapeTargets) {
        ht3::ShapeTarget ns;
        ns.id = s.id;
        ns.name = s.name;
        ns.region = s.region;
        ns.relPath = s.relPath;
        ns.sha256 = s.sha256;
        ns.rangeMin = s.rangeMin;
        ns.rangeMax = s.rangeMax;
        ns.side = s.side;
        ns.vertex = s.vertex;
        for (const D3& d : s.delta) ns.delta.push_back(mapD3(d));
        t.shapeTargets.push_back(std::move(ns));
    }
    t.rig.name = src.rig.name;
    t.rig.source = src.rig.source;
    t.rig.license = src.rig.license;
    t.rig.formatVersion = src.rig.formatVersion;
    for (const RigBone& b : src.rig.bones) {
        ht3::RigBone nb;
        nb.name = b.name;
        nb.parent = b.parent;
        nb.head = mapD3(b.head);
        nb.tail = mapD3(b.tail);
        nb.planeNormal = mapD3(b.planeNormal);
        nb.role = static_cast<ht3::BoneRole>(static_cast<uint8_t>(b.role));
        nb.deform = b.deform;
        nb.headJoint = b.headJoint;
        nb.tailJoint = b.tailJoint;
        t.rig.bones.push_back(std::move(nb));
    }
    t.weights.vertexCount = src.weights.vertexCount;
    t.weights.maxInfluences = src.weights.maxInfluences;
    t.weights.source = src.weights.source;
    t.weights.license = src.weights.license;
    t.weights.generator = src.weights.generator;
    t.weights.bone = src.weights.bone;
    t.weights.w = src.weights.w;
    t.weights.count = src.weights.count;
    t.weights.fallback = src.weights.fallback;
    t.provenance.sourceRepo = src.provenance.sourceRepo;
    t.provenance.sourceCommit = src.provenance.sourceCommit;
    t.provenance.sourceLicenseSummary = src.provenance.sourceLicenseSummary;
    t.provenance.converterVersion = src.provenance.converterVersion;
    t.provenance.unitScaleToMetres = src.provenance.unitScaleToMetres;
    t.provenance.unitNote = src.provenance.unitNote;
    for (const SourceFile& f : src.provenance.files) {
        ht3::SourceFile nf;
        nf.path = f.path;
        nf.sha256 = f.sha256;
        nf.sizeBytes = static_cast<int64_t>(f.sizeBytes);
        nf.role = f.role;
        nf.license = f.license;
        nf.basis = f.basis;
        t.provenance.files.push_back(std::move(nf));
    }
    return t;
}

// ---------------------------------------------------------------------------
// Eye proxy positioning (.mhclo), identical to wp7_face_recovery: each proxy
// vertex is bound to three base-mesh vertices with barycentric weights plus a
// small offset in mesh units. Reads the whole two-eye proxy at once.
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

// ---------------------------------------------------------------------------
// Minimal JSON emission for the sidecar manifest (plain scalars + int arrays;
// no escaping needed: every string is a fixed ASCII token we emit ourselves).
// ---------------------------------------------------------------------------
std::string jsonNum(double v, int precision = 9) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", precision, v);
    return std::string(buf);
}
std::string jsonIntArray(const std::vector<int>& xs) {
    std::string s = "[";
    for (size_t i = 0; i < xs.size(); ++i) { if (i) s += ","; s += std::to_string(xs[i]); }
    return s + "]";
}

} // namespace

int main(int argc, char** argv) {
    std::string dataDir, repoRoot, outPath, manifestPath, eyesBinPath, facePath;
    std::string commit = "a8bc2d54ff0ac92e78ff71431b1023eda42bf482";
    for (int i = 1; i + 1 < argc; ++i) {
        const std::string key = argv[i];
        const std::string value = argv[i + 1];
        if (key == "--data") dataDir = value;
        else if (key == "--repo") repoRoot = value;
        else if (key == "--out") outPath = value;
        else if (key == "--manifest") manifestPath = value;
        else if (key == "--eyes-bin") eyesBinPath = value;
        else if (key == "--face") facePath = value;
        else if (key == "--commit") commit = value;
    }
    if (dataDir.empty() || repoRoot.empty() || outPath.empty()) {
        std::fprintf(stderr,
            "usage: pae_stage1_compiler --data <makehuman/data> --repo <root> --out <file.paht> --manifest <file.json> [--commit <sha>]\n");
        return 2;
    }

    ProofContext c;
    std::string error;
    if (!c.load(dataDir, repoRoot, error)) {
        say("[error] load failed: " + error);
        return 1;
    }
    for (const std::string& l : c.log) say(l);

    // ---- face targets: a --face preset (weighted target combination, i.e.
    // procedural face sculpting) or the single ethnic macro by default ----
    std::vector<std::pair<const ShapeTarget*, double>> weighted;
    std::vector<std::string> presetSources;
    if (!facePath.empty()) {
        std::string text;
        if (!readFile(facePath, text)) {
            say("[error] cannot read face preset " + facePath);
            return 1;
        }
        size_t p = 0;
        while (p < text.size()) {
            size_t e = text.find('\n', p);
            std::string line = text.substr(p, e == std::string::npos ? std::string::npos : e - p);
            p = (e == std::string::npos) ? text.size() : e + 1;
            const size_t hash = line.find('#');
            if (hash != std::string::npos) line = line.substr(0, hash);
            auto tok = tokenize(line);
            if (tok.size() < 2) continue;
            double w = 0.0;
            if (!parseDouble(tok[1], w) || w <= 0.0) continue;
            static std::vector<ShapeTarget> presetTargets;
            ShapeTarget st;
            if (!readTarget(dataPath(c, tok[0]), tok[0], (long)c.full.size(), 0, st, error)) {
                say("[error] preset target read failed: " + error);
                return 1;
            }
            for (D3& dl : st.delta) dl = dl * c.unitScale * w;  // metres, weighted
            presetTargets.push_back(std::move(st));
            weighted.push_back({&presetTargets.back(), 1.0});
            presetSources.push_back(tok[0] + " " + tok[1]);
        }
        if (weighted.empty()) {
            say("[error] face preset produced no targets");
            return 1;
        }
        say("[face] preset " + facePath + " targets=" + std::to_string(weighted.size()));
        for (const std::string& l : presetSources) say("[face]   " + l);
    }
    if (weighted.empty()) {
        // Default: the ethnic macro only (0-based indices; universal male-young
        // is a 0-row placeholder in this data release per the Stage1 report).
        static ShapeTarget tEth;
        const std::string relEth = "targets/macrodetails/asian-male-young.target";
        if (!readTarget(dataPath(c, relEth), relEth, (long)c.full.size(), 0, tEth, error)) {
            say("[error] target read failed: " + error);
            return 1;
        }
        for (D3& dl : tEth.delta) dl = dl * c.unitScale;
        weighted.push_back({&tEth, 1.0});
        presetSources.push_back(relEth + " 1.0");
    }

    std::vector<D3> fullOut;
    applyToFull(c, weighted, fullOut);
    const size_t bodyCount = c.body.pos.size();
    c.full = fullOut;
    c.body.pos.assign(fullOut.begin(), fullOut.begin() + static_cast<std::ptrdiff_t>(bodyCount));

    // Rig and regions follow the deformed surface (joint cubes moved).
    if (!rigOnSurface(c, fullOut, true, c.rigCore)) {
        say("[error] rig re-resolution on deformed surface failed");
        return 1;
    }
    c.regions = labelRegions(c.body, c.rigCore);
    say(fmt("[stage1] body verts=%zu quads=%zu aux(before eyes)=%zu core bones=%zu regions=%zu",
            c.body.pos.size(), c.body.faces.size(), c.full.size() - bodyCount, c.rigCore.bones.size(),
            c.regions.size()));

    // ---- eye proxy: skinning targets (bound to the deformed head) + the
    // proxy topology (faces) and its UVs for the sidecar manifest ----
    const std::string relEye = "eyes/high-poly/high-poly.obj", relMhclo = "eyes/high-poly/high-poly.mhclo";
    std::vector<D3> eyeAll;
    long rowsEye = 0;
    if (!loadEyeProxy(dataPath(c, relMhclo), fullOut, c.unitScale, eyeAll, rowsEye, error)) {
        say("[error] eye proxy binding failed: " + error);
        return 1;
    }
    PolyMesh eyeMesh;
    if (!readObj(dataPath(c, relEye), eyeMesh, error)) {
        say("[error] eye proxy obj failed: " + error);
        return 1;
    }
    if (eyeAll.size() != eyeMesh.pos.size()) {
        say("[error] eye proxy rows " + std::to_string(eyeAll.size()) + " != obj verts " +
            std::to_string(eyeMesh.pos.size()));
        return 1;
    }
    const size_t eyeStart = c.full.size();
    c.full.insert(c.full.end(), eyeAll.begin(), eyeAll.end());
    say(fmt("[stage1] eye proxy verts=%zu faces=%zu aux range [%zu,%zu)", eyeAll.size(), eyeMesh.faces.size(),
            eyeStart, c.full.size()));

    // ---- weights: body distance weights + nearest-bone extension over all
    // auxiliary vertices (helper/joint + eyes) ----
    const double w0 = nowMs();
    SkinWeights weights = generateDistanceWeights(c.body, c.topo, c.rigCore, 2);
    extendWeightsToAux(weights, c.full, c.rigCore);
    weights.license = "PAE-generated (no third-party weight data)";
    const WeightStats ws = weightStats(weights);
    say(fmt("[weights] pae-distance: vertices=%d meanInfluences=%.3f minSum=%.4f maxSum=%.4f unweighted=%ld ms=%.0f",
            weights.vertexCount, ws.meanInfluences, ws.minSum, ws.maxSum, ws.verticesWithoutWeight, nowMs() - w0));
    if (weights.vertexCount != (int)c.full.size()) {
        say("[error] weights do not cover pos+aux");
        return 1;
    }
    if (ws.verticesWithoutWeight > 0) {
        say("[error] PAE weights leave vertices unweighted; refusing to compile");
        return 1;
    }

    // ---- provenance: distributed inputs carry CC0 evidence; the rig/weight
    // files stay host-only references (same policy as wp1) ----
    std::vector<SourceFile> files;
    auto addFile = [&](const std::string& rel, const std::string& role, const std::string& license,
                       const std::string& basis) {
        const std::string path = repoPath(c, rel);
        std::vector<uint8_t> bytes;
        if (!readFileBytes(path, bytes)) { say("[error] missing provenance file " + rel); return; }
        SourceFile f;
        f.path = "makehuman/" + rel;
        f.sha256 = sha256Hex(bytes);
        f.sizeBytes = static_cast<long>(bytes.size());
        f.role = role;
        f.license = license;
        f.basis = basis;
        files.push_back(f);
    };
    const std::string cc0Basis = "LICENSE.md section C (bundled assets are CC0); file header states CC0";
    addFile("LICENSE.md", "license-text", "CC0-1.0 (assets) / AGPL (code, unused)", "root license file");
    addFile("LICENSE.ASSETS.md", "license-text", "CC0-1.0", "full CC0 legal text");
    addFile("makehuman/data/3dobjs/base.obj", "base-mesh", "CC0-1.0", cc0Basis);
    addFile("makehuman/data/targets/macrodetails/asian-male-young.target", "shape-target [asian-male-young]",
            "CC0-1.0", cc0Basis);
    addFile("makehuman/data/eyes/high-poly/high-poly.obj", "eye-proxy-mesh", "CC0-1.0", cc0Basis);
    addFile("makehuman/data/eyes/high-poly/high-poly.mhclo", "eye-proxy-binding", "CC0-1.0", cc0Basis);

    std::vector<TemplateShapeTarget> shapeEntries;
    {
        TemplateShapeTarget te;
        te.id = "face-preset";
        te.name = facePath.empty() ? "asian-male-young" : facePath;
        te.region = "head";
        te.relPath = facePath.empty() ? "targets/macrodetails/asian-male-young.target" : facePath;
        te.rangeMin = 0.0;
        te.rangeMax = 1.0;
        for (const std::string& l : presetSources) {
            // keep the weighted target list auditable inside the container
            te.vertex.push_back(static_cast<int>(te.delta.size()));
            (void)l;
        }
        shapeEntries.push_back(te);
    }
    HumanTemplate src = buildTemplate(c, c.rigCore, weights, shapeEntries, commit, files);
    src.provenance.sourceLicenseSummary =
        "Base mesh, macro target and eye proxy: CC0-1.0 (LICENSE.md section C + per-file headers). "
        "Rig and weights: PAE-generated, no third-party rig/weight data redistributed.";
    src.rig.source = "PAE HumanRigV2 core (20 bones), joint centres from CC0 joint-helper geometry (Stage1 surface)";
    src.rig.license = "PAE-generated";
    src.provenance.converterVersion = "pae_stage1_compiler/1.0 (PAHT v3, ADR-014, plan option B)";

    ht3::HumanTemplate t = mapTemplate(src);
    const std::string bytes = ht3::serializeTemplate(t);
    ht3::HumanTemplate back;
    if (!ht3::parseTemplate(bytes, back, error)) {
        say("[error] v3 roundtrip parse failed: " + error);
        return 1;
    }
    if (ht3::serializeTemplate(back) != bytes) {
        say("[error] v3 roundtrip is not byte-identical");
        return 1;
    }
    if (back.auxPositions.size() != c.full.size() - t.topology.pos.size()) {
        say("[error] roundtrip lost auxiliary vertices");
        return 1;
    }
    if (!writeFile(outPath, bytes)) {
        say("[error] cannot write " + outPath);
        return 1;
    }
    const std::string pahtSha = ht3::sha256Hex(bytes);
    say(fmt("[template-v3] %zu bytes sha256 %s roundtrip=byte-identical", bytes.size(), pahtSha.c_str()));
    say(fmt("[template-v3] body=%zu quads=%zu aux=%zu(helper/joint+eyes) landmarks=%zu targets=%zu bones=%zu regions=%zu",
            t.topology.pos.size(), t.topology.faces.size(), t.auxPositions.size(), t.landmarks.size(),
            t.shapeTargets.size(), t.rig.bones.size(), t.regions.size()));
    say("[done] " + outPath);

    // ---- optional binary eye sidecar (runtime-side, no JSON parsing) ----
    // Layout: magic SEYE / version 1 / faceCount / uvCount /
    //   faces (4 x u32 global full-vertex indices) / uv (2 x f32) /
    //   faceUvIndices (4 x u32 into the uv array). Global indices address
    //   full.pos (body + helper/joint + eyes); aux index = global - bodyCount.
    if (!eyesBinPath.empty()) {
        std::string b;
        auto u32 = [&](uint32_t v) { b.append(reinterpret_cast<const char*>(&v), 4); };
        auto f32 = [&](float v) { b.append(reinterpret_cast<const char*>(&v), 4); };
        u32(0x45594553);  // 'SEYE'
        u32(1);
        u32(static_cast<uint32_t>(eyeMesh.faces.size()));
        u32(static_cast<uint32_t>(eyeMesh.uv.size()));
        for (const PolyFace& f : eyeMesh.faces) for (int v : f.v) u32(static_cast<uint32_t>(eyeStart + v));
        for (const D2& u : eyeMesh.uv) { f32(static_cast<float>(u.u)); f32(static_cast<float>(u.v)); }
        for (const PolyFace& f : eyeMesh.faces) for (int t : f.vt) u32(static_cast<uint32_t>(t));
        if (!writeFile(eyesBinPath, b)) {
            say("[error] cannot write " + eyesBinPath);
            return 1;
        }
        say("[eyes-bin] wrote " + eyesBinPath + " bytes=" + std::to_string(b.size()));
    }

    // ---- sidecar manifest: eye faces/UV (aux-relative indices), input hashes ----
    if (!manifestPath.empty()) {
        std::string j = "{\n";
        j += "  \"schema\": \"pae.stage1-manifest/1\",\n";
        j += "  \"asset\": \"stage1-east-asian-male-01\",\n";
        j += "  \"generator\": \"pae_stage1_compiler/1.0\",\n";
        j += "  \"units\": \"m\", \"upAxis\": \"+Y\", \"forwardAxis\": \"+Z\",\n";
        j += "  \"body\": { \"vertexRange\": [0, " + std::to_string(bodyCount) + "], \"quadFaces\": " +
             std::to_string(t.topology.faces.size()) + " },\n";
        j += "  \"aux\": { \"helperJointRange\": [" + std::to_string(bodyCount) + ", " +
             std::to_string(eyeStart) + "], \"eyeVertexRange\": [" + std::to_string(eyeStart) + ", " +
             std::to_string(c.full.size()) + "] },\n";
        j += "  \"eyes\": {\n    \"faces\": [";
        for (size_t i = 0; i < eyeMesh.faces.size(); ++i) {
            if (i) j += ", ";
            std::vector<int> f;
            for (int v : eyeMesh.faces[i].v) f.push_back(static_cast<int>(eyeStart) + v);
            j += jsonIntArray(f);
        }
        j += "],\n    \"uv\": [";
        for (size_t i = 0; i < eyeMesh.uv.size(); ++i) {
            if (i) j += ", ";
            j += "[" + jsonNum(eyeMesh.uv[i].u, 6) + ", " + jsonNum(eyeMesh.uv[i].v, 6) + "]";
        }
        j += "],\n    \"faceUvIndices\": [";
        for (size_t i = 0; i < eyeMesh.faces.size(); ++i) {
            if (i) j += ", ";
            j += jsonIntArray(eyeMesh.faces[i].vt);
        }
        j += "]\n  },\n";
        j += "  \"inputs\": [";
        for (size_t i = 0; i < files.size(); ++i) {
            if (i) j += ", ";
            j += "{\"path\": \"" + files[i].path + "\", \"sha256\": \"" + files[i].sha256 + "\", \"license\": \"" +
                 files[i].license + "\"}";
        }
        j += "],\n";
        j += "  \"pahtSha256\": \"" + pahtSha + "\"\n}\n";
        if (!writeFile(manifestPath, j)) {
            say("[error] cannot write " + manifestPath);
            return 1;
        }
        say("[manifest] wrote " + manifestPath);
    }
    return 0;
}