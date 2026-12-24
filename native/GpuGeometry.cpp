#include "GpuRenderer.hpp"
#include "DualScreen.hpp"
#include "GxTextures.hpp"
#include "Profile.hpp"
#include <algorithm>
#include <cmath>

namespace pc {
namespace {
std::array<float, 4> apply(const GpuMatrix& m, const std::array<float, 4>& v) {
    std::array<float, 4> r{};
    for (unsigned row = 0; row < 4; ++row) {
        r[row] = m[row * 4] * v[0] + m[row * 4 + 1] * v[1] + m[row * 4 + 2] * v[2] + m[row * 4 + 3] * v[3];
    }
    return r;
}

const GpuMatrix* selectPlacement(const GxTriangle& triangle, const GpuPlacement& placement,
                                 const GpuMatrix& viewportMatrix, const GxRenderOptions& options) {
    const GpuMatrix* target = &placement.world;
    if (!triangle.perspective) {
        float left = 1e9f, right = -1e9f;
        for (const auto& v : triangle.vertices) {
            const auto p = apply(viewportMatrix, v.clip);
            if (p[3] != 0) {
                left = std::min(left, p[0] / p[3]);
                right = std::max(right, p[0] / p[3]);
            }
        }
        // Only plain full-width quads (fades, flashes) widen; textured ones are pictures.
        bool plain = !((triangle.material.texture >> 26) & 7) || !(options.displayControl & 1);
        if (!plain) {
            // A texture stretched from a texel or two is a flat colour too.
            float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f;
            for (const auto& v : triangle.vertices) {
                u0 = std::min(u0, v.u);
                u1 = std::max(u1, v.u);
                v0 = std::min(v0, v.v);
                v1 = std::max(v1, v.v);
            }
            plain = u1 - u0 <= 2 && v1 - v0 <= 2;
        }
        target = plain && left <= -0.999f && right >= 0.999f ? &placement.screenWide : &placement.screen;
    }
    return target;
}

std::array<GxVertex, 3> spriteVertices(const GxTriangle& triangle, bool keepInside, bool translucent) {
    // Pictures cut from a sheet (a monster's parts, characters): drawn at
    // a higher resolution, parts meeting on a DS pixel edge can leave a
    // hairline between them. Opaque ones grow by half a DS pixel all
    // around, their texture carried on (the margin repeats their edge
    // texels), so neighbouring parts overlap instead.

    // Battle sprites land on the DS pixel grid, as on the console.
    std::array<GxVertex, 3> snapped = triangle.vertices;
    if (keepInside && triangle.perspective && wideBattleFrame()) {
        for (auto& v : snapped) {
            if (v.clip[3] > 0) {
                float x = v.clip[0] / v.clip[3], y = v.clip[1] / v.clip[3];
                snapBattlePoint(x, y);
                v.clip[0] = x * v.clip[3];
                v.clip[1] = y * v.clip[3];
            }
        }
    }
    auto grown = snapped;
    if (!keepInside || translucent) {
        return grown;
    }
    const auto& t = snapped;
    bool front = true;
    for (unsigned i = 0; i < 3 && front; ++i) {
        front = t[i].clip[3] > 0;
    }
    if (!front) {
        return grown;
    }
    // DS screen pixels (texture coordinates taken as affine over half a pixel);
    // the wide battle scene spans the whole canvas, as wide as it is.
    const bool wideScene = triangle.perspective && wideBattleFrame();
    const float unitX = wideScene ? dualScreen().canvasWidth * 0.5f : 128.f, unitY = wideScene ? 192.f : 96.f;
    float x[3], y[3];
    for (unsigned i = 0; i < 3; ++i) {
        x[i] = t[i].clip[0] / t[i].clip[3] * unitX;
        y[i] = t[i].clip[1] / t[i].clip[3] * unitY;
    }
    const float ex1 = x[1] - x[0], ey1 = y[1] - y[0], ex2 = x[2] - x[0], ey2 = y[2] - y[0];
    const float det = ex1 * ey2 - ex2 * ey1;
    if (!(std::abs(det) > 0.5f)) {
        return grown;
    }
    // Texture coordinates follow the screen (affine on a card).
    const float du1 = t[1].u - t[0].u, dv1 = t[1].v - t[0].v, du2 = t[2].u - t[0].u, dv2 = t[2].v - t[0].v;
    const float dudx = (du1 * ey2 - du2 * ey1) / det, dudy = (du2 * ex1 - du1 * ex2) / det;
    const float dvdx = (dv1 * ey2 - dv2 * ey1) / det, dvdy = (dv2 * ex1 - dv1 * ex2) / det;
    const float side = det > 0 ? 1.f : -1.f;
    // Half a DS pixel, more for an enlarged sprite (battle zoom):
    // the overlap covers a good half of one of its texels (more
    // would cover the neighbouring parts' outlines).
    const float texelsPerPixel = std::sqrt(std::abs(dudx * dvdy - dudy * dvdx));
    const float grow = std::clamp(0.6f / std::max(texelsPerPixel, 1e-3f), 0.5f, 3.f);
    // A card (every corner on its picture's rectangle) grows as
    // a whole, in its texture: the two triangles of a part keep
    // a straight common outline. Grown corner by corner, the
    // acute corner at its diagonal pulled that outline inwards
    // and left a hairline between two parts (a bullfinch's legs).
    float u0 = t[0].u, u1 = t[0].u, v0 = t[0].v, v1 = t[0].v;
    for (unsigned i = 1; i < 3; ++i) {
        u0 = std::min(u0, t[i].u);
        u1 = std::max(u1, t[i].u);
        v0 = std::min(v0, t[i].v);
        v1 = std::max(v1, t[i].v);
    }
    constexpr float corner = 0.05f;
    bool card = u1 - u0 > corner && v1 - v0 > corner;
    for (unsigned i = 0; i < 3 && card; ++i) {
        card = (std::abs(t[i].u - u0) < corner || std::abs(t[i].u - u1) < corner) &&
               (std::abs(t[i].v - v0) < corner || std::abs(t[i].v - v1) < corner);
    }
    const float jacobian = dudx * dvdy - dudy * dvdx;
    if (card && std::abs(jacobian) > 1e-6f) {
        const float texels = std::max(0.6f, 0.5f * texelsPerPixel);
        for (unsigned i = 0; i < 3; ++i) {
            const float du = std::abs(t[i].u - u0) < corner ? -texels : texels,
                        dv = std::abs(t[i].v - v0) < corner ? -texels : texels;
            const float ox = (dvdy * du - dudy * dv) / jacobian, oy = (dudx * dv - dvdx * du) / jacobian;
            grown[i].clip[0] += ox / unitX * t[i].clip[3];
            grown[i].clip[1] += oy / unitY * t[i].clip[3];
            grown[i].u += du;
            grown[i].v += dv;
        }
    } else {
        for (unsigned i = 0; i < 3; ++i) {
            // Each corner moves out along both its edges' normals.
            const unsigned a = (i + 2) % 3, b = (i + 1) % 3;
            auto normal = [&](unsigned from, unsigned to, float& nx, float& ny) {
                const float dx = x[to] - x[from], dy = y[to] - y[from], length = std::sqrt(dx * dx + dy * dy);
                nx = side * dy / length;
                ny = -side * dx / length;
            };
            float n1x, n1y, n2x, n2y;
            normal(a, i, n1x, n1y);
            normal(i, b, n2x, n2y);
            const float dot = std::max(n1x * n2x + n1y * n2y, -0.5f);
            const float ox = grow * (n1x + n2x) / (1 + dot), oy = grow * (n1y + n2y) / (1 + dot);
            grown[i].clip[0] += ox / unitX * t[i].clip[3];
            grown[i].clip[1] += oy / unitY * t[i].clip[3];
            grown[i].u += dudx * ox + dudy * oy;
            grown[i].v += dvdx * ox + dvdy * oy;
        }
    }

    return grown;
}
} // namespace

std::vector<GpuRenderer::Prepared> GpuRenderer::preparePolygons(std::span<const GpuBatch> batches,
                                                                GxTextures& textures,
                                                                const GxRenderOptions& options) {
    std::vector<Prepared> polygons;
    ProfileScope timing("r3d-prepare");
    std::size_t total = 0;
    for (const auto& batch : batches) {
        total += batch.triangles.size();
    }
    polygons.reserve(total);
    std::uint32_t cachedViewport = 0;
    const GpuMatrix* cachedTarget = nullptr;
    GpuMatrix cachedMatrix{};
    std::uint64_t cachedTexture = ~0ull;
    unsigned cachedName = 0;
    float cachedSize[2] = {1, 1};
    for (const auto& batch : batches) {
        const bool moving = batch.from.size() == batch.triangles.size();
        for (std::size_t index = 0; index < batch.triangles.size(); ++index) {
            const auto& triangle = batch.triangles[index];
            if (!(triangle.perspective ? batch.perspective : batch.orthographic)) {
                continue;
            }
            if (batch.layer >= 0 && triangle.layer != batch.layer) {
                continue;
            }
            const auto& placement = batch.placement;
            const auto attributes = triangle.material.polygon, alpha = (attributes >> 16) & 31;
            if (!(attributes & 0xc0) || !alpha) {
                continue;
            }
            bool outsideFar = false;
            for (const auto& v : triangle.vertices) {
                outsideFar |= v.clip[2] > v.clip[3];
            }
            if (outsideFar && !(attributes & (1 << 12))) {
                continue;
            }
            const auto viewport = triangle.viewport;
            const float vx = float(viewport & 255), vy = float((viewport >> 8) & 255);
            const float vw = float(((viewport >> 16) & 255) + 1) - vx, vh = float((viewport >> 24) + 1) - vy;
            if (vw <= 0 || vh <= 0) {
                continue;
            }
            const GpuMatrix viewportMatrix{vw / 256, 0,        0, vx / 128 + vw / 256 - 1,
                                           0,        vh / 192, 0, vy / 96 + vh / 192 - 1,
                                           0,        0,        1, 0,
                                           0,        0,        0, 1};
            const auto* target = selectPlacement(triangle, placement, viewportMatrix, options);
            // Consecutive triangles mostly share their viewport and placement.
            if (viewport != cachedViewport || target != cachedTarget) {
                cachedMatrix = gpuMultiply(*target, viewportMatrix);
                cachedViewport = viewport;
                cachedTarget = target;
            }
            const auto& matrix = cachedMatrix;
            Prepared polygon;
            polygon.attributes = attributes;
            const auto parameters = triangle.material.texture, format = (parameters >> 26) & 7,
                       mode = (attributes >> 4) & 3;
            const bool textured = format && (options.displayControl & 1);
            float size[2] = {1, 1};
            // A screen effect's captured picture: the kept world picture instead,
            // its rows from the top (render targets store rows bottom-up).
            const bool fromWorld = textured && batch.worldScreen >= 0 && world_.color && format == 7 &&
                                   ((parameters >> 20) & 7) == 5 && ((parameters >> 23) & 7) == 5;
            float worldRow = 0;
            if (fromWorld) {
                polygon.texture = world_.color;
                size[0] = 256;
                size[1] = -384;
                worldRow = 192.f * float(batch.worldScreen) - 384;
                polygon.wrap = 0;
                polygon.crisp = true;
            } else if (textured) {
                const bool sprite = pixelSprite(triangle);
                const std::uint64_t key =
                    (std::uint64_t(triangle.material.palette) << 32) | (parameters & 0x3ff0ffffu) |
                    (sprite ? settings.smoothSprites ? smoothSpriteKey : pixelSpriteKey : 0);
                if (key != cachedTexture) {
                    const auto& decoded = textures.texture(parameters, triangle.material.palette);
                    cachedName = upload(decoded, key);
                    cachedSize[0] = float(decoded.width);
                    cachedSize[1] = float(decoded.height);
                    cachedTexture = key;
                }
                polygon.texture = cachedName;
                size[0] = cachedSize[0];
                size[1] = cachedSize[1];
                polygon.wrap = (parameters >> 16) & 15;
                polygon.crisp = !triangle.perspective || (sprite && !settings.smoothSprites);
            }
            polygon.translucent = (alpha < 31) || (textured && !(mode & 1) && (format == 1 || format == 6));
            bool visible = true, allFront = true;
            float screen[3][2]{};
            polygon.minY = 1e9f;
            polygon.maxY = -1e9f;
            // The texels the triangle covers: a texture that doesn't repeat is
            // sampled only inside them (parts of a sprite sheet).
            float rect[4] = {1e9f, 1e9f, -1e9f, -1e9f};
            for (const auto& v : triangle.vertices) {
                rect[0] = std::min(rect[0], v.u);
                rect[1] = std::min(rect[1], v.v + worldRow);
                rect[2] = std::max(rect[2], v.u);
                rect[3] = std::max(rect[3], v.v + worldRow);
            }
            const bool keepInside = textured && !fromWorld && !(((parameters >> 16) & 3));
            const auto grown = spriteVertices(triangle, keepInside, polygon.translucent);
            const auto grownFrom =
                moving ? spriteVertices(batch.from[index], keepInside, polygon.translucent) : grown;
            for (unsigned i = 0; i < 3; ++i) {
                const auto& v = grown[i];
                const auto p = apply(matrix, v.clip);
                auto& out = polygon.vertices[i];
                std::copy(p.begin(), p.end(), out.position);
                const auto& f = grownFrom[i];
                if (moving) {
                    const auto from = apply(matrix, f.clip);
                    std::copy(from.begin(), from.end(), out.fromPosition);
                } else {
                    std::copy(p.begin(), p.end(), out.fromPosition);
                }
                for (unsigned c = 0; c < 3; ++c) {
                    out.color[c] = expandColorChannel((v.color >> (5 * c)) & 31) / 63.f;
                }
                out.color[3] = 1;
                out.texture[0] = v.u;
                out.texture[1] = v.v + worldRow;
                out.texture[2] = size[0];
                out.texture[3] = size[1];
                out.params[0] = attributes;
                out.params[1] = parameters;
                // Overlays placed on one screen of a larger target stop at that
                // screen's edges, as the hardware clips them; in wide battles the
                // nearly invisible ones (alpha 1: the light around a target, which
                // only keeps the dimming overlay of its polygon ID away) follow the
                // monsters beside that screen.
                if (target == &placement.screen && !(wideBattleFrame() && alpha <= 1)) {
                    const float w = v.clip[3];
                    out.clip[0] = w + v.clip[0];
                    out.clip[1] = w - v.clip[0];
                    out.clip[2] = w + v.clip[1];
                    out.clip[3] = w - v.clip[1];
                    const float fw = f.clip[3];
                    out.fromClip[0] = fw + f.clip[0];
                    out.fromClip[1] = fw - f.clip[0];
                    out.fromClip[2] = fw + f.clip[1];
                    out.fromClip[3] = fw - f.clip[1];
                } else {
                    out.clip[0] = out.clip[1] = out.clip[2] = out.clip[3] = 1;
                    std::copy(out.clip, out.clip + 4, out.fromClip);
                }
                out.params[2] = (textured ? 1u : 0u) | (polygon.translucent ? 0u : 2u) |
                                (keepInside ? 4u : 0u) | (textured && polygon.crisp && !fromWorld ? 8u : 0u);
                out.params[3] = 0;
                std::copy(rect, rect + 4, out.rect);
                if (p[3] <= 0) {
                    allFront = false;
                } else {
                    screen[i][0] = p[0] / p[3];
                    screen[i][1] = -p[1] / p[3];
                }
                const float y = p[3] > 0 ? -p[1] / p[3] : 0;
                polygon.minY = std::min(polygon.minY, y);
                polygon.maxY = std::max(polygon.maxY, y);
            }
            if (allFront) {
                // Orientation in a y-down screen, as the hardware tests it.
                const float area = (screen[1][0] - screen[0][0]) * (screen[2][1] - screen[0][1]) -
                                   (screen[1][1] - screen[0][1]) * (screen[2][0] - screen[0][0]);
                if (area == 0) {
                    visible = false;
                } else if (area < 0 ? !(attributes & 0x80) : !(attributes & 0x40)) {
                    visible = false;
                }
            }
            if (visible) {
                polygons.push_back(polygon);
            }
        }
    }
    return polygons;
}

GpuRenderer::Submission GpuRenderer::orderPolygons(const std::vector<Prepared>& polygons, bool manualSort) {
    ProfileScope timing("r3d-sort");
    // Opaque polygons first in submission order, then translucent ones by
    // their screen extent (unless the game sorts them itself).
    Submission submission;
    auto& order = submission.order;
    order.reserve(polygons.size());
    for (std::uint32_t i = 0; i < polygons.size(); ++i) {
        if (!polygons[i].translucent) {
            order.push_back(i);
        }
    }
    const auto opaque = order.size();
    for (std::uint32_t i = 0; i < polygons.size(); ++i) {
        if (polygons[i].translucent) {
            order.push_back(i);
        }
    }
    if (!manualSort) {
        std::stable_sort(order.begin() + std::ptrdiff_t(opaque), order.end(),
                         [&](std::uint32_t i, std::uint32_t j) {
                             const auto& a = polygons[i];
                             const auto& b = polygons[j];
                             return a.maxY != b.maxY ? a.maxY < b.maxY : a.minY < b.minY;
                         });
    }
    auto& vertices = submission.vertices;
    vertices.reserve(polygons.size() * 3);
    for (const auto i : order) {
        vertices.insert(vertices.end(), polygons[i].vertices.begin(), polygons[i].vertices.end());
    }

    return submission;
}
} // namespace pc
