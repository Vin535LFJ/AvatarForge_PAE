#include "procedural/human_template/HumanAppearanceBuilder.h"

#include "procedural/primitives/Primitives.h"
#include "procedural/surfaces/ParametricSurfaces.h"
#include "skeleton/Skeleton.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <vector>

namespace pae::human_template {

namespace {

struct Bbox {
    Vec3 min{1e9f, 1e9f, 1e9f}, max{-1e9f, -1e9f, -1e9f};
    long count = 0;
    void expand(const Vec3& p) {
        min = Vec3(std::min(min.x, p.x), std::min(min.y, p.y), std::min(min.z, p.z));
        max = Vec3(std::max(max.x, p.x), std::max(max.y, p.y), std::max(max.z, p.z));
        ++count;
    }
    Vec3 center() const { return (min + max) * 0.5f; }
    Vec3 extent() const { return max - min; }
};

Bbox regionBbox(const MeshData& body, const std::vector<Region>& regions, Region reg) {
    Bbox b;
    for (size_t i = 0; i < body.vertices.size() && i < regions.size(); ++i)
        if (regions[i] == reg) b.expand(body.vertices[i].position);
    return b;
}

float percentile(std::vector<float> v, float q) {
    if (v.empty()) return 0.0f;
    std::sort(v.begin(), v.end());
    const size_t idx = std::min(v.size() - 1, static_cast<size_t>(v.size() * q));
    return v[idx];
}

float faceSurfaceZ(const MeshData& body, const std::vector<Region>& regions,
                   float x, float y, float rx, float ry, float fallback) {
    float best = -1e9f;
    for (size_t i = 0; i < body.vertices.size() && i < regions.size(); ++i) {
        if (regions[i] != Region::Head) continue;
        const Vec3& p = body.vertices[i].position;
        if (std::fabs(p.x - x) < rx * 0.22f && std::fabs(p.y - y) < ry * 0.22f)
            best = std::max(best, p.z);
    }
    return best > -1e8f ? best : fallback;
}

void appendWeightedMesh(MeshData& dst, const MeshData& piece) {
    const uint32_t base = static_cast<uint32_t>(dst.vertices.size());
    dst.vertices.insert(dst.vertices.end(), piece.vertices.begin(), piece.vertices.end());
    for (uint32_t idx : piece.indices) dst.indices.push_back(base + idx);
}

void appendPiece(MeshData& dst, const MeshData& piece, uint16_t materialId, uint16_t bone) {
    const uint32_t base = static_cast<uint32_t>(dst.vertices.size());
    for (const Vertex& v : piece.vertices) {
        Vertex nv = v;
        nv.joints = U16Vec4(bone, 0, 0, 0);
        nv.weights = Vec4(1, 0, 0, 0);
        nv.color = Vec4(1, 1, 1, static_cast<float>(materialId));
        dst.vertices.push_back(nv);
    }
    for (uint32_t idx : piece.indices) dst.indices.push_back(base + idx);
}

// Add an ellipsoidal facial feature (eye/brow/nose/lip) rigidly bound to the head.
void addEllipsoidFeature(MeshData& dst, const Vec3& radii, const Vec3& center,
                         uint16_t materialId, uint32_t radial, long& counter) {
    MeshData e = generateEllipsoid(radii, radial, radial / 2);
    for (Vertex& v : e.vertices) v.position = v.position + center;
    const long before = static_cast<long>(dst.vertices.size());
    appendPiece(dst, e, materialId, BoneHead);
    counter += static_cast<long>(dst.vertices.size()) - before;
}

bool inSet(Region r, const std::vector<Region>& set) {
    for (Region s : set) if (r == s) return true;
    return false;
}

// Sample the PAHT torso surface into loft sections (exact fit + offset). Each
// height band's radius is a high percentile of the actual vertex extent, so the
// garment follows THIS body instead of a canonical profile that clips or gaps.
std::vector<LoftSection> sampleTorsoLoft(const MeshData& body, const std::vector<Region>& regions,
                                         const std::vector<Region>& set, float yMin, float yMax,
                                         int bands, float offset) {
    std::vector<LoftSection> sections;
    const float step = (yMax - yMin) / bands;
    for (int b = 0; b <= bands; ++b) {
        const float y = yMin + step * b;
        std::vector<float> xs, zs;
        double sx = 0, sz = 0;
        for (size_t i = 0; i < body.vertices.size() && i < regions.size(); ++i) {
            if (!inSet(regions[i], set)) continue;
            const Vec3& p = body.vertices[i].position;
            if (std::fabs(p.y - y) > step * 0.6f) continue;
            xs.push_back(p.x); zs.push_back(p.z);
            sx += p.x; sz += p.z;
        }
        if (xs.size() < 6) continue;
        const float cx = static_cast<float>(sx / xs.size());
        const float cz = static_cast<float>(sz / zs.size());
        std::vector<float> dx, dz;
        for (float x : xs) dx.push_back(std::fabs(x - cx));
        for (float z : zs) dz.push_back(std::fabs(z - cz));
        LoftSection s;
        s.center = Vec3(cx, y, cz);
        s.radiusX = percentile(std::move(dx), 0.92f) + offset;
        s.radiusZ = percentile(std::move(dz), 0.92f) + offset;
        sections.push_back(s);
    }
    return sections;
}

// Closest point on a polyline: returns arc-length s and perpendicular distance.
void projectToPolyline(const Vec3& p, const std::vector<Vec3>& axis,
                       const std::vector<float>& cum, float& sOut, float& distOut) {
    float best = 1e9f;
    for (size_t k = 0; k + 1 < axis.size(); ++k) {
        const Vec3 a = axis[k], b = axis[k + 1];
        const Vec3 ab = b - a;
        const float len2 = ab.dot(ab);
        float t = len2 > 1e-10f ? (p - a).dot(ab) / len2 : 0.0f;
        t = std::max(0.0f, std::min(1.0f, t));
        const Vec3 q = a + ab * t;
        const float d = (p - q).length();
        if (d < best) { best = d; sOut = cum[k] + t * std::sqrt(len2); }
    }
    distOut = best;
}

// Sample a PAHT limb into sweep rings along the joint axis (exact fit + offset).
std::vector<SweepRing> sampleLimbSweep(const MeshData& body, const std::vector<Region>& regions,
                                       const std::vector<Region>& set, const std::vector<Vec3>& axis,
                                       float tMin, float tMax, int rings, float offset, float maxRadius) {
    std::vector<float> cum(axis.size(), 0.0f);
    for (size_t k = 1; k < axis.size(); ++k) cum[k] = cum[k - 1] + (axis[k] - axis[k - 1]).length();
    const float total = cum.back();
    struct Sample { float s, d; };
    std::vector<Sample> samples;
    for (size_t i = 0; i < body.vertices.size() && i < regions.size(); ++i) {
        if (!inSet(regions[i], set)) continue;
        Sample sm;
        projectToPolyline(body.vertices[i].position, axis, cum, sm.s, sm.d);
        samples.push_back(sm);
    }
    std::vector<SweepRing> out;
    const float sMin = total * tMin, sMax = total * tMax;
    const float step = (sMax - sMin) / rings;
    for (int r = 0; r <= rings; ++r) {
        const float s = sMin + step * r;
        std::vector<float> ds;
        for (const Sample& sm : samples)
            if (std::fabs(sm.s - s) < step * 0.6f) ds.push_back(sm.d);
        if (ds.size() < 4) continue;
        // Point on the axis at arc-length s.
        Vec3 pt = axis.back();
        for (size_t k = 0; k + 1 < axis.size(); ++k) {
            if (s <= cum[k + 1] || k + 2 == axis.size()) {
                const float segLen = cum[k + 1] - cum[k];
                const float t = segLen > 1e-6f ? (s - cum[k]) / segLen : 0.0f;
                pt = axis[k] + (axis[k + 1] - axis[k]) * std::max(0.0f, std::min(1.0f, t));
                break;
            }
        }
        SweepRing ring;
        ring.point = pt;
        ring.radius = std::min(percentile(std::move(ds), 0.80f) + offset, maxRadius);
        ring.sectionScale = Vec2(1.0f, 0.92f);
        out.push_back(ring);
    }
    return out;
}

// Uniform spatial grid over the body vertices for fast nearest-vertex weight
// transfer (brute force is ~20 s on device; the grid keeps the build < 1 s).
struct BodyGrid {
    float cell = 0.07f;
    std::unordered_map<long long, std::vector<int>> bins;
    const std::vector<Vertex>* body = nullptr;
    long long key(int x, int y, int z) const {
        return (static_cast<long long>(x) * 73856093) ^
               (static_cast<long long>(y) * 19349663) ^
               (static_cast<long long>(z) * 83492791);
    }
    void build(const std::vector<Vertex>& b) {
        body = &b;
        for (int i = 0; i < static_cast<int>(b.size()); ++i) {
            const Vec3& p = b[i].position;
            bins[key(static_cast<int>(std::floor(p.x / cell)),
                     static_cast<int>(std::floor(p.y / cell)),
                     static_cast<int>(std::floor(p.z / cell)))].push_back(i);
        }
    }
    const Vertex* nearest(const Vec3& p) const {
        const int cx = static_cast<int>(std::floor(p.x / cell));
        const int cy = static_cast<int>(std::floor(p.y / cell));
        const int cz = static_cast<int>(std::floor(p.z / cell));
        float best = 1e9f;
        const Vertex* near = nullptr;
        for (int dx = -2; dx <= 2; ++dx)
            for (int dy = -2; dy <= 2; ++dy)
                for (int dz = -2; dz <= 2; ++dz) {
                    auto it = bins.find(key(cx + dx, cy + dy, cz + dz));
                    if (it == bins.end()) continue;
                    for (int i : it->second) {
                        const float d = ((*body)[i].position - p).length();
                        if (d < best) { best = d; near = &(*body)[i]; }
                    }
                }
        if (near) return near;
        for (const Vertex& b : *body) {  // rare fallback for far hair strands
            const float d = (b.position - p).length();
            if (d < best) { best = d; near = &b; }
        }
        return near;
    }
};

// Transfer skin weights from the nearest PAHT body vertex so the garment deforms
// exactly like the body surface beneath it (no path-weight bleed / fly-off).
void transferWeightsFromBody(MeshData& piece, const BodyGrid& grid, uint16_t materialId) {
    for (Vertex& v : piece.vertices) {
        const Vertex* near = grid.nearest(v.position);
        if (near) { v.joints = near->joints; v.weights = near->weights; }
        else { v.joints = U16Vec4(BoneRoot, 0, 0, 0); v.weights = Vec4(1, 0, 0, 0); }
        v.color = Vec4(1, 1, 1, static_cast<float>(materialId));
    }
}

void addGarment(MeshData& mesh, const BodyGrid& grid, MeshData& piece,
                uint16_t materialId, long& counter) {
    if (piece.vertices.empty() || piece.indices.empty()) return;
    const long before = static_cast<long>(mesh.vertices.size());
    transferWeightsFromBody(piece, grid, materialId);
    appendWeightedMesh(mesh, piece);
    counter += static_cast<long>(mesh.vertices.size()) - before;
}

} // namespace

bool applyAppearance(DynamicHumanMesh& dyn, const HumanTemplate& t,
                     const AppearanceProfile& profile, AppearanceReport& report,
                     std::string& error) {
    report = AppearanceReport{};
    MeshData& mesh = dyn.mesh;
    const size_t vc = mesh.vertices.size();
    if (t.regions.size() < vc) { error = "region labels smaller than mesh"; return false; }
    const BodyJoints& j = dyn.joints;
    // Snapshot the skinned body + spatial grid for nearest-vertex weight transfer.
    const std::vector<Vertex> body = mesh.vertices;
    const std::vector<uint32_t> bodyIndices = mesh.indices;
    BodyGrid grid;
    grid.build(body);

    const Bbox head = regionBbox(mesh, t.regions, Region::Head);
    if (head.count == 0) { error = "no head region"; return false; }
    const Vec3 hc = head.center();
    const float rx = head.extent().x * 0.5f;
    const float ry = head.extent().y * 0.5f;
    const float rz = head.extent().z * 0.5f;

    // ---- face: larger readable eyes (white sclera + dark iris), brows, lips --
    // The stock FaceGenerator eye is ~1.2 cm (half adult size) and its iris fills
    // the sclera height, so it reads as a dark slit. Here the eye is sized to the
    // head and the sclera is taller than the iris so the white clearly shows.
    if (profile.eyes) {
        // Anchor features to the ACTUAL nose tip (front-most central head vertex)
        // rather than head-bbox fractions, which misplace the mouth on the neck.
        Vec3 noseTip(hc.x, hc.y, hc.z + rz);
        float noseBest = -1e9f;
        for (size_t i = 0; i < vc; ++i) {
            if (t.regions[i] != Region::Head) continue;
            const Vec3& p = body[i].position;
            if (std::fabs(p.x - hc.x) > rx * 0.35f) continue;
            if (p.y < hc.y - ry * 0.45f || p.y > hc.y + ry * 0.15f) continue;
            if (p.z > noseBest) { noseBest = p.z; noseTip = p; }
        }
        const float noseY = noseTip.y;
        const float r = rx * 0.130f * profile.eyeSize;   // ~2.5 cm full eye width (adult)
        const float eyeY = noseY + ry * 0.30f;
        const float mouthY = noseY - ry * 0.28f;
        const float eyeX = rx * 0.40f * profile.eyeSpacing;
        for (int side = 0; side < 2; ++side) {
            const float sx = side == 0 ? eyeX : -eyeX;
            const float surf = faceSurfaceZ(mesh, t.regions, hc.x + sx, eyeY, rx, ry, hc.z + rz);
            const Vec3 ec(hc.x + sx, eyeY, surf - r * 0.20f);
            // Almond recessed into the face so the surrounding skin reads as a socket.
            addEllipsoidFeature(mesh, Vec3(r * 1.30f, r * 0.60f, r * 0.16f), ec, 3, 18, report.eyeVertices);
            addEllipsoidFeature(mesh, Vec3(r * 0.42f, r * 0.42f, r * 0.10f),
                                ec + Vec3(0, 0, r * 0.14f), 4, 16, report.eyeVertices);
            // Upper eyelid: skin arc framing the top of the eye so it reads as
            // set into the face rather than a googly sphere stuck on top.
            addEllipsoidFeature(mesh, Vec3(r * 1.38f, r * 0.34f, r * 0.13f),
                                ec + Vec3(0, r * 0.46f, r * 0.22f), 0, 16, report.eyeVertices);
            addEllipsoidFeature(mesh, Vec3(r * 1.20f, r * 0.16f, r * 0.18f),
                                Vec3(hc.x + sx, eyeY + r * 1.55f, surf - rz * 0.01f), 1, 12, report.eyeVertices);
        }
        // The PAHT mesh already models the nose; no extra blob is added.
        // Lips: a wide dark line on the actual mouth height so it reads.
        const float mouthZ = faceSurfaceZ(mesh, t.regions, hc.x, mouthY, rx, ry, hc.z + rz);
        const float mw = rx * 0.42f * profile.eyeSpacing;
        addEllipsoidFeature(mesh, Vec3(mw, mw * 0.16f, mw * 0.12f),
                            Vec3(hc.x, mouthY, mouthZ + mw * 0.04f), 4, 16, report.eyeVertices);
    }

    // ---- hair: shell offset from the PAHT scalp surface (exact fit, no clip) --
    // Derived from the actual head vertices (top + back, above the hairline) so
    // it follows this skull instead of a canonical field that clips the face.
    if (profile.hair) {
        const uint32_t base = static_cast<uint32_t>(mesh.vertices.size());
        std::vector<int> remap(vc, -1);
        for (size_t i = 0; i < vc; ++i) {
            if (t.regions[i] != Region::Head) continue;
            const Vec3& p = body[i].position;
            // Hair covers the whole scalp EXCEPT the front face (protruding +Z
            // below the crown), so it never clips the forehead/eyes/nose.
            const bool faceFront = (p.z > hc.z + rz * 0.40f) && (p.y < hc.y + ry * 0.50f);
            if (faceFront) continue;
            Vertex nv = body[i];
            nv.position = p + body[i].normal * profile.hairThickness;
            nv.color = Vec4(1, 1, 1, 1.0f);
            remap[i] = static_cast<int>(mesh.vertices.size() - base);
            mesh.vertices.push_back(nv);
        }
        for (size_t k = 0; k + 2 < bodyIndices.size(); k += 3) {
            const uint32_t a = bodyIndices[k], b = bodyIndices[k + 1], c = bodyIndices[k + 2];
            if (a >= vc || b >= vc || c >= vc) continue;
            if (remap[a] < 0 || remap[b] < 0 || remap[c] < 0) continue;
            mesh.indices.push_back(base + remap[a]);
            mesh.indices.push_back(base + remap[b]);
            mesh.indices.push_back(base + remap[c]);
        }
        report.hairVertices = static_cast<long>(mesh.vertices.size()) - base;
    }

    // ---- clothing: continuous garments sampled from the PAHT surface -------
    // Rings/sections come from the actual body vertices (high-percentile extent
    // + ease), so the cloth follows this exact mesh with no canonical-profile
    // clipping or region gaps. Weights transfer from the nearest body vertex.
    const float T = std::max(j.neck.y - j.hips.y, 0.1f);
    if (profile.shirt) {
        const std::vector<Region> torso = {Region::Thorax, Region::Abdomen,
                                           Region::ShoulderGirdle, Region::Pelvis};
        const float hemY = j.hips.y - 0.10f * T;        // long hem -> overlaps pants waistband
        auto sections = sampleTorsoLoft(mesh, t.regions, torso, hemY, j.neck.y - 0.008f, 16, 0.028f);
        if (sections.size() >= 2) {
            MeshData shirt = generateSplineLoft(sections, 28u, 4);
            addGarment(mesh, grid, shirt, 2, report.shirtVertices);
        }
        for (int side = 0; side < 2; ++side) {
            const bool left = side == 0;
            const Vec3 sh = left ? j.leftShoulder : j.rightShoulder;
            const Vec3 el = left ? j.leftElbow : j.rightElbow;
            const float armLen = (el - sh).length();
            auto rings = sampleLimbSweep(mesh, t.regions, {Region::UpperArm},
                                         {sh, el}, 0.05f, 0.92f, 6, 0.017f, armLen * 0.35f);
            if (rings.size() >= 2) {
                MeshData sleeve = generateSplineSweep(rings, 20u, 3, false, false, false);
                addGarment(mesh, grid, sleeve, 2, report.shirtVertices);
            }
        }
    }
    if (profile.pants) {
        const std::vector<Region> pelvisSet = {Region::Pelvis, Region::Abdomen};
        auto pelvis = sampleTorsoLoft(mesh, t.regions, pelvisSet,
                                      j.hips.y - 0.16f * T, j.hips.y + 0.22f * T, 7, 0.026f);
        if (pelvis.size() >= 2) {
            MeshData pants = generateSplineLoft(pelvis, 28u, 4);
            addGarment(mesh, grid, pants, 5, report.pantsVertices);
        }
        for (int side = 0; side < 2; ++side) {
            const bool left = side == 0;
            const Vec3 hip = left ? j.leftHip : j.rightHip;
            const Vec3 knee = left ? j.leftKnee : j.rightKnee;
            const Vec3 ankle = left ? j.leftAnkle : j.rightAnkle;
            const float legLen = (knee - hip).length() + (ankle - knee).length();
            auto rings = sampleLimbSweep(mesh, t.regions, {Region::Thigh, Region::LowerLeg},
                                         {hip, knee, ankle}, -0.06f, 1.0f, 9, 0.016f, legLen * 0.16f);
            if (rings.size() >= 2) {
                MeshData leg = generateSplineSweep(rings, 20u, 3, false, false, false);
                addGarment(mesh, grid, leg, 5, report.pantsVertices);
            }
        }
    }

    // ---- recompute bounds + submesh ----------------------------------------
    Aabb bounds;
    for (const Vertex& v : mesh.vertices) bounds.expand(v.position);
    mesh.bounds = bounds;
    mesh.subMeshes.clear();
    SubMesh sub;
    sub.firstIndex = 0;
    sub.indexCount = static_cast<uint32_t>(mesh.indices.size());
    sub.materialId = 0;
    mesh.subMeshes.push_back(sub);
    report.totalVertices = static_cast<long>(mesh.vertices.size());
    return true;
}

} // namespace pae::human_template