// WP9 (host-only): PAHT v3 -> OBJ (+MTL) exporter for the desktop preview.
//
// The Stage1 .paht carries face-corner UVs (base.obj layout, matching the CC0
// skin_bronze.png atlas), but the Stage1 OBJ pipeline intentionally dropped
// them. This exporter bridges .paht to the desktop Three.js preview so the
// same asset can be judged under a mature renderer (PBR + IBL + shadows).
//
// Usage: pae_paeht_obj_export --in <template.paht> --out <body.obj> [--mtl <body.mtl>] [--skin <skin.png relative path>] [--eyes <eyes.bin>] [--eyes-obj <eyes.obj>]
//
// With --eyes the two eyeballs are emitted from the stage1-eyes.bin sidecar.
// With --eyes-obj they go to their OWN obj file with their own "usemtl eye"
// so a GL loader never paints them with the skin atlas; without it they are
// appended to the body under "usemtl eye".

#include "ht_common.h"
#include "ht_template.h"

#include "procedural/human_template/PAEHumanTemplateFormat.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace pae::ht;
namespace ht3 = pae::human_template;

int main(int argc, char** argv) {
    std::string inPath, outPath, mtlPath, skinRel = "skin_bronze.png", eyesBinPath, eyesObjPath;
    for (int i = 1; i + 1 < argc; ++i) {
        const std::string k = argv[i], v = argv[i + 1];
        if (k == "--in") inPath = v;
        else if (k == "--out") outPath = v;
        else if (k == "--mtl") mtlPath = v;
        else if (k == "--skin") skinRel = v;
        else if (k == "--eyes") eyesBinPath = v;
        else if (k == "--eyes-obj") eyesObjPath = v;
    }
    if (inPath.empty() || outPath.empty()) {
        std::fprintf(stderr,
            "usage: pae_paeht_obj_export --in <t.paht> --out <body.obj> [--mtl <m.mtl>] [--skin <skin.png>] [--eyes <eyes.bin>] [--eyes-obj <eyes.obj>]\n");
        return 2;
    }

    std::string bytes, error;
    if (!readFile(inPath, bytes)) {
        std::fprintf(stderr, "[error] cannot read %s\n", inPath.c_str());
        return 1;
    }
    ht3::HumanTemplate t;
    if (!ht3::parseTemplate(bytes, t, error)) {
        std::fprintf(stderr, "[error] parse failed: %s\n", error.c_str());
        return 1;
    }
    if (mtlPath.empty()) {
        const size_t dot = outPath.find_last_of('.');
        mtlPath = (dot == std::string::npos) ? (outPath + ".mtl") : outPath.substr(0, dot) + ".mtl";
    }

    const size_t vc = t.topology.pos.size();
    std::string o = "# PAHT v3 -> OBJ (desktop preview bridge), wp9\n";
    std::string mtlBase = mtlPath;
    const size_t slash = mtlBase.find_last_of("/\\");
    if (slash != std::string::npos) mtlBase = mtlBase.substr(slash + 1);
    o += "mtllib " + mtlBase + "\n\n";
    for (size_t i = 0; i < vc; ++i) {
        o += fmt("v %.6f %.6f %.6f\n", t.topology.pos[i].x, t.topology.pos[i].y, t.topology.pos[i].z);
    }

    // Area-weighted vertex normals over the quad faces (like ht_render's smooth
    // shading) so the desktop preview reads as a solid body, not faceted clay.
    std::vector<ht3::D3> nrm(vc, ht3::D3{0.0, 0.0, 0.0});
    for (const ht3::PolyFace& f : t.topology.faces) {
        if (f.v.size() < 3) continue;
        const ht3::D3& a = t.topology.pos[f.v[0]];
        const ht3::D3& b = t.topology.pos[f.v[1]];
        const ht3::D3& c = t.topology.pos[f.v[2]];
        const double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
        const double vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
        ht3::D3 n{uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
        const double len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        if (len <= 1e-12) continue;
        n.x /= len; n.y /= len; n.z /= len;
        for (const int v : f.v) { nrm[v].x += n.x; nrm[v].y += n.y; nrm[v].z += n.z; }
    }
    for (size_t i = 0; i < vc; ++i) {
        const double len = std::sqrt(nrm[i].x * nrm[i].x + nrm[i].y * nrm[i].y + nrm[i].z * nrm[i].z);
        if (len > 1e-12) { nrm[i].x /= len; nrm[i].y /= len; nrm[i].z /= len; }
        o += fmt("vn %.4f %.4f %.4f\n", nrm[i].x, nrm[i].y, nrm[i].z);
    }

    // vt 0 is a dummy for faces without a face-corner UV (1-based OBJ indices).
    o += "vt 0.0 0.0\n";
    for (size_t i = 0; i < t.topology.uv.size(); ++i) {
        o += fmt("vt %.6f %.6f\n", t.topology.uv[i].u, t.topology.uv[i].v);
    }
    o += "usemtl skin\n";
    size_t fullFaces = 0, withUv = 0;
    for (const ht3::PolyFace& f : t.topology.faces) {
        if (f.v.size() < 3) continue;
        ++fullFaces;
        const bool hasT = static_cast<size_t>(0) < f.vt.size() && f.vt[0] >= 0;
        std::string line;
        if (hasT) {
            ++withUv;
            for (size_t k = 0; k < f.v.size(); ++k) {
                const int vIdx = f.v[k] + 1;
                const int nIdx = f.v[k] + 1;
                const int tIdx = (k < f.vt.size() && f.vt[k] >= 0) ? (f.vt[k] + 1) : 0;
                if (tIdx == 0) {
                    line += " " + std::to_string(vIdx) + "/" + std::to_string(nIdx);
                } else {
                    line += " " + std::to_string(vIdx) + "/" + std::to_string(tIdx) + "/" + std::to_string(nIdx);
                }
            }
        } else {
            for (size_t k = 0; k < f.v.size(); ++k) {
                const int vIdx = f.v[k] + 1;
                const int nIdx = f.v[k] + 1;
                line += " " + std::to_string(vIdx) + "/" + std::to_string(nIdx);
            }
        }
        o += "f" + line + "\n";
    }

    // ---- optional eyeball meshes from the stage1-eyes.bin sidecar ----
    size_t eyeVerts = 0, eyeFaces = 0;
    std::string eyesOut;
    if (!eyesBinPath.empty()) {
        std::string eb;
        if (!readFile(eyesBinPath, eb) || eb.size() < 16) {
            std::fprintf(stderr, "[error] cannot read eyes sidecar %s\n", eyesBinPath.c_str());
            return 1;
        }
        const uint8_t* p = reinterpret_cast<const uint8_t*>(eb.data());
        auto rd32 = [&](uint32_t& v) { std::memcpy(&v, p, 4); p += 4; };
        auto rdf = [&](float& v) { std::memcpy(&v, p, 4); p += 4; };
        uint32_t magic = 0, version = 0, faceCount = 0, uvCount = 0;
        rd32(magic); rd32(version); rd32(faceCount); rd32(uvCount);
        if (magic != 0x45594553 || version != 1) {
            std::fprintf(stderr, "[error] eyes sidecar bad magic\n");
            return 1;
        }
        std::vector<uint32_t> faces(faceCount * 4), uvIdx(faceCount * 4);
        std::vector<float> uv(static_cast<size_t>(uvCount) * 2);
        for (uint32_t& f : faces) rd32(f);
        for (float& u : uv) rdf(u);
        for (uint32_t& f : uvIdx) rd32(f);

        const size_t bodyCount = t.topology.pos.size();
        // In a dedicated eyes obj file the vt/v tables start from 1 (its own
        // vt list); appended-to-body mode keeps the body's UV table base.
        const size_t vtBase = eyesObjPath.empty() ? t.topology.uv.size() : 0;
        const size_t vBase = eyesObjPath.empty() ? t.topology.pos.size() : 0;
        std::string& out = eyesObjPath.empty() ? o : eyesOut;
        if (!eyesObjPath.empty()) {
            eyesOut += "# PAHT v3 -> eyes OBJ (desktop preview bridge), wp9\n";
            eyesOut += "mtllib " + mtlBase + "\n\n";
        } else {
            o += "usemtl eye\n";
        }
        for (size_t i = 0; i < static_cast<size_t>(uvCount); ++i) {
            out += fmt("vt %.6f %.6f\n", uv[i * 2], uv[i * 2 + 1]);
        }
        for (uint32_t fi = 0; fi < faceCount; ++fi) {
            const uint32_t v0 = faces[fi * 4 + 0], v1 = faces[fi * 4 + 1], v2 = faces[fi * 4 + 2];
            const ht3::D3& a = t.auxPositions[v0 - bodyCount];
            const ht3::D3& b = t.auxPositions[v1 - bodyCount];
            const ht3::D3& c2 = t.auxPositions[v2 - bodyCount];
            const double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
            const double vx = c2.x - a.x, vy = c2.y - a.y, vz = c2.z - a.z;
            double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
            const double len = std::sqrt(nx * nx + ny * ny + nz * nz);
            if (len > 1e-12) { nx /= len; ny /= len; nz /= len; } else { nx = ny = nz = 0.0; }
            for (int k = 0; k < 4; ++k) {
                const uint32_t g = faces[fi * 4 + k];
                const ht3::D3& q = t.auxPositions[g - bodyCount];
                out += fmt("v %.6f %.6f %.6f\n", q.x, q.y, q.z);
                out += fmt("vn %.4f %.4f %.4f\n", nx, ny, nz);
                ++eyeVerts;
            }
            out += "f";
            for (int k = 0; k < 4; ++k) {
                const int vIdx = static_cast<int>(vBase + eyeVerts - 4 + k) + 1;
                const int nIdx = vIdx;
                const int tIdx = (uvIdx[fi * 4 + k] < 0) ? 1 : static_cast<int>(vtBase + uvIdx[fi * 4 + k]) + 1;
                out += " " + std::to_string(vIdx) + "/" + std::to_string(tIdx) + "/" + std::to_string(nIdx);

            }
            out += "\n";
            ++eyeFaces;
        }
        std::printf("[eyes] %zu verts / %zu faces appended\n", eyeVerts, eyeFaces);
        if (!eyesObjPath.empty()) {
            if (!writeFile(eyesObjPath, eyesOut)) {
                std::fprintf(stderr, "[error] cannot write %s\n", eyesObjPath.c_str());
                return 1;
            }
            std::printf("[eyes] split file: %s\n", eyesObjPath.c_str());
        }
    }

    if (!writeFile(outPath, o)) {
        std::fprintf(stderr, "[error] cannot write %s\n", outPath.c_str());
        return 1;
    }
    const std::string mtl =
        "# PAHT v3 -> MTL (desktop preview bridge)\n"
        "newmtl skin\n"
        "map_Kd " + skinRel + "\n"
        "newmtl eye\n"
        "Kd 0.92 0.92 0.95\n"
        "Ks 0.65 0.65 0.65\n"
        "Ns 60.0\n\n";
    if (!writeFile(mtlPath, mtl)) {
        std::fprintf(stderr, "[error] cannot write %s\n", mtlPath.c_str());
        return 1;
    }
    std::printf("[export] %s: verts=%zu quads=%zu uv=%zu faces_with_uv=%zu/%zu (mtl: %s, skin: %s)\n",
                outPath.c_str(), vc, t.topology.faces.size(), t.topology.uv.size(),
                withUv, fullFaces, mtlPath.c_str(), skinRel.c_str());
    return 0;
}
