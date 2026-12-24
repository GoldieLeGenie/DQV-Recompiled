#include "FramePresenter.hpp"
#include "Profile.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>

namespace pc {
// References point into the presenter's scratch buffers. Reuse their capacity
// across frames, but reset every match before processing another batch.
struct FramePresenter::BatchInterpolator {
    Interpolation& kept;
    const std::vector<GxTriangle>& from;
    const std::vector<GxTriangle>& to;
    std::vector<GxTriangle>& out;
    std::vector<int>& pairs;
    std::vector<char>& used;
    float nearDepth = 0;

    BatchInterpolator(Interpolation& frames, std::size_t batch)
        : kept(frames), from(frames.previous[batch]), to(frames.current[batch]), out(frames.work[batch]),
          pairs(frames.pairs), used(frames.used) {}

    // Every way a triangle moves is linear in alpha: its place at 0 is enough
    // for the GPU to draw any frame up to this one (at 1).
    void interpolate(float alpha) {
        out = to;
        nearDepth = projectionFloor();
        pairs.assign(out.size(), -1);
        used.assign(from.size(), 0);
        matchStationaryTriangles();
        alignMaterialRuns();
        const float limit = matchAlignedTriangles();
        matchNearbyTriangles(limit);
        moveTriangles(alpha, limit);
        stitchSharedCorners();
    }

private:
    static bool sameMaterial(const GxTriangle& x, const GxTriangle& y) {
        return x.material.texture == y.material.texture && x.material.palette == y.material.palette &&
               x.material.polygon == y.material.polygon && x.layer == y.layer;
    }

    static bool crossesNearPlane(const GxTriangle& t) {
        for (unsigned v = 0; v < 3; ++v) {
            if (t.vertices[v].clip[3] <= 0) {
                return true;
            }
        }
        return false;
    }

    static float median(std::vector<float>& values) {
        if (values.empty()) {
            return 0;
        }
        const auto middle = values.begin() + std::ptrdiff_t(values.size() / 2);
        std::nth_element(values.begin(), middle, values.end());
        return *middle;
    }

    float projectionFloor() {
        // Screen position, steadied for corners close to or behind the eye
        // (their projection swings wildly for a small move): depths under a fifth
        // of the scene's typical one count as that.
        auto& depths = kept.moves;
        depths.clear();
        for (const auto& triangle : to) {
            if (triangle.perspective) {
                depths.push_back(std::abs(triangle.vertices[0].clip[3]));
            }
        }
        const float depth = median(depths);
        return std::max(0.5f, depth * 0.2f);
    }

    float ndc(const GxTriangle& t, unsigned v, unsigned axis) const {
        const auto& c = t.vertices[v].clip;
        return c[axis] / std::max(std::abs(c[3]), nearDepth);
    }

    float screenDistance(const GxTriangle& x, const GxTriangle& y) const {
        float sum = 0;
        for (unsigned v = 0; v < 3; ++v) {
            sum += std::abs(ndc(x, v, 0) - ndc(y, v, 0)) + std::abs(ndc(x, v, 1) - ndc(y, v, 1));
        }
        return sum;
    }

    void matchStationaryTriangles() {
        // Triangles that didn't change at all are paired first: the game may
        // send a still mesh in another order, and same-picture neighbours
        // paired by order would be drawn half-way between each other.
        const auto whole = [](const GxTriangle& t) {
            std::uint64_t h = std::uint64_t(t.material.texture) * 0x9e3779b97f4a7c15ull ^ t.material.palette ^
                              (std::uint64_t(t.material.polygon) << 32) ^ t.layer;
            for (const auto& v : t.vertices) {
                for (const float f : v.clip) {
                    h = (h ^ std::bit_cast<std::uint32_t>(f)) * 1099511628211ull;
                }
                h = (h ^ std::bit_cast<std::uint32_t>(v.u)) * 1099511628211ull;
                h = (h ^ std::bit_cast<std::uint32_t>(v.v)) * 1099511628211ull;
            }
            return h;
        };
        auto& still = kept.still;
        still.clear();
        for (std::size_t i = 0; i < from.size(); ++i) {
            if (from[i].perspective) {
                still.emplace(whole(from[i]), int(i));
            }
        }
        for (std::size_t j = 0; j < out.size(); ++j) {
            if (!out[j].perspective) {
                continue;
            }
            const auto found = still.find(whole(out[j]));
            if (found == still.end()) {
                continue;
            }
            pairs[j] = found->second;
            used[std::size_t(found->second)] = 1;
            still.erase(found);
        }
    }

    // When geometry appears or disappears, look ahead for the next run of
    // matching materials before falling back to spatial matching.
    void alignMaterialRuns() {
        auto& left = kept.left;
        auto& right = kept.right;
        left.clear();
        right.clear();
        for (std::size_t i = 0; i < from.size(); ++i) {
            if (from[i].perspective && !used[i]) {
                left.push_back(int(i));
            }
        }
        for (std::size_t j = 0; j < out.size(); ++j) {
            if (out[j].perspective && pairs[j] < 0) {
                right.push_back(int(j));
            }
        }
        const auto key = [&](const GxTriangle& t) {
            return std::uint64_t(t.material.texture) ^ (std::uint64_t(t.material.palette) << 32) ^
                   (std::uint64_t(t.material.polygon) * 0x9e3779b97f4a7c15ull) ^ t.layer;
        };
        const auto run = [&](std::size_t i, std::size_t j) {
            // Three triangles alike from (i, j) on.
            for (std::size_t k = 0; k < 3; ++k) {
                if (i + k >= left.size() || j + k >= right.size()) {
                    return k > 0;
                }
                if (key(from[std::size_t(left[i + k])]) != key(out[std::size_t(right[j + k])])) {
                    return false;
                }
            }
            return true;
        };
        auto& aligned = kept.aligned;
        aligned.clear();
        {
            std::size_t i = 0, j = 0;
            while (i < left.size() && j < right.size()) {
                const auto& f = from[std::size_t(left[i])];
                const auto& t = out[std::size_t(right[j])];
                if (key(f) == key(t)) {
                    aligned.push_back({left[i], right[j], true});
                    ++i;
                    ++j;
                    continue;
                }
                std::size_t skip = 0;
                bool inFrom = false;
                for (std::size_t d = 1; d <= 48 && !skip; ++d) {
                    if (run(i + d, j)) {
                        skip = d;
                        inFrom = true;
                    } else if (run(i, j + d)) {
                        skip = d;
                        inFrom = false;
                    }
                }
                if (skip) {
                    if (inFrom) {
                        i += skip;
                    } else {
                        j += skip;
                    }
                    continue;
                }
                aligned.push_back({left[i], right[j], false});
                ++i;
                ++j;
            }
        }
    }

    float matchAlignedTriangles() {
        const auto& aligned = kept.aligned;
        // How far the scene moved: the median distance of the aligned pairs,
        // the triangles that didn't change counting as still. Without them, a
        // still scene where identical sprites lost one (a monster of a group
        // defeated or blinking) would measure only its order-shifted pairs (each
        // matched with its neighbour) and accept them.
        auto& moves = kept.moves;
        moves.clear();
        for (std::size_t j = 0; j < out.size(); ++j) {
            if (pairs[j] >= 0 && !crossesNearPlane(out[j])) {
                moves.push_back(0);
            }
        }
        for (const auto& a : aligned) {
            if (a.samePicture && !crossesNearPlane(from[std::size_t(a.previous)]) &&
                !crossesNearPlane(out[std::size_t(a.current)])) {
                moves.push_back(screenDistance(from[std::size_t(a.previous)], out[std::size_t(a.current)]));
            }
        }
        const float moved = median(moves);
        // Aligned pairs are kept when they moved like the scene (sprites sharing
        // a picture that changed places in the order are not).
        const float limit = std::max(0.12f, moved * 3 + 0.05f);
        for (const auto& a : aligned) {
            const auto& f = from[std::size_t(a.previous)];
            const auto& t = out[std::size_t(a.current)];
            const bool behind = crossesNearPlane(f) || crossesNearPlane(t);
            if (behind ? !a.samePicture : screenDistance(f, t) > limit) {
                continue;
            }
            pairs[std::size_t(a.current)] = a.previous;
            used[std::size_t(a.previous)] = 1;
        }

        return limit;
    }

    void matchNearbyTriangles(float limit) {
        // The others: through a grid of the unpaired previous triangles' centres.
        constexpr int cells = 24;
        constexpr float span = 4.f;
        auto cellOf = [&](const GxTriangle& t, int& cx, int& cy) {
            const float x = (ndc(t, 0, 0) + ndc(t, 1, 0) + ndc(t, 2, 0)) / 3,
                        y = (ndc(t, 0, 1) + ndc(t, 1, 1) + ndc(t, 2, 1)) / 3;
            cx = std::clamp(int((x + span / 2) / span * cells), 0, cells - 1);
            cy = std::clamp(int((y + span / 2) / span * cells), 0, cells - 1);
        };
        auto& grid = kept.grid;
        grid.assign(cells * cells, {});
        for (std::size_t i = 0; i < from.size(); ++i) {
            if (from[i].perspective && !used[i] && !crossesNearPlane(from[i])) {
                int cx = 0, cy = 0;
                cellOf(from[i], cx, cy);
                grid[std::size_t(cy * cells + cx)].push_back(int(i));
            }
        }
        for (std::size_t j = 0; j < out.size(); ++j) {
            if (!out[j].perspective || pairs[j] >= 0 || crossesNearPlane(out[j])) {
                continue;
            }
            int cx = 0, cy = 0;
            cellOf(out[j], cx, cy);
            int best = -1;
            float bestApart = std::max(0.3f, limit);
            for (int y = std::max(0, cy - 1); y <= std::min(cells - 1, cy + 1); ++y) {
                for (int x = std::max(0, cx - 1); x <= std::min(cells - 1, cx + 1); ++x) {
                    for (const int i : grid[std::size_t(y * cells + x)]) {
                        if (used[std::size_t(i)] || from[std::size_t(i)].layer != out[j].layer) {
                            continue;
                        }
                        // The nearest, the same picture first.
                        const float d = screenDistance(from[std::size_t(i)], out[j]) +
                                        (sameMaterial(from[std::size_t(i)], out[j]) ? 0.f : 0.1f);
                        if (d < bestApart) {
                            bestApart = d;
                            best = i;
                        }
                    }
                }
            }
            if (best >= 0) {
                pairs[j] = best;
                used[std::size_t(best)] = 1;
            }
        }
    }

    void moveTriangles(float alpha, float limit) {
        // The same picture and the same part of it (sprites cut from one sheet
        // change parts as they animate).
        const auto picture = [&](const GxTriangle& previous, const GxTriangle& triangle) {
            bool sameUv = true;
            for (unsigned v = 0; v < 3; ++v) {
                sameUv &= previous.vertices[v].u == triangle.vertices[v].u &&
                          previous.vertices[v].v == triangle.vertices[v].v;
            }
            return sameMaterial(previous, triangle) && sameUv;
        };
        const auto sheet = [](const GxTriangle& t) {
            return std::uint64_t(t.material.texture & 0x3ff0ffffu) |
                   (std::uint64_t(t.material.palette) << 32);
        };
        const bool battle = kept.mode == int(Mode::battle);
        auto& unsteady = kept.unsteady;
        unsteady.clear();
        if (battle) {
            for (std::size_t j = 0; j < out.size(); ++j) {
                if (out[j].perspective && (pairs[j] < 0 || !picture(from[std::size_t(pairs[j])], out[j]))) {
                    unsteady.insert(sheet(out[j]));
                }
            }
        }
        auto& movedTriangles = kept.movedTriangles;
        movedTriangles.assign(out.size(), 0);
        for (std::size_t j = 0; j < out.size(); ++j) {
            if (pairs[j] < 0) {
                continue;
            }
            const auto& previous = from[std::size_t(pairs[j])];
            auto& triangle = out[j];
            // Unless it jumped (another object, a cut). Neighbours must all move
            // alike, or their shared edges would open.
            bool near = true;
            if (!crossesNearPlane(previous) && !crossesNearPlane(triangle)) {
                for (unsigned v = 0; v < 3 && near; ++v) {
                    near = std::abs(ndc(previous, v, 0) - ndc(triangle, v, 0)) < 0.25f + limit &&
                           std::abs(ndc(previous, v, 1) - ndc(triangle, v, 1)) < 0.25f + limit;
                }
            }
            if (!near) {
                continue;
            }
            // The renderer drops triangles reaching past the far plane (as the
            // DS does): one dropped in either frame stays as it is, or a sliver
            // of distant ground would show between the two.
            bool past = false;
            for (unsigned v = 0; v < 3; ++v) {
                past |= triangle.vertices[v].clip[2] > triangle.vertices[v].clip[3];
            }
            if (past && !(triangle.material.polygon & (1u << 12))) {
                continue; // GpuRenderer's own rule
            }
            // Battle monsters are layered parts of one sheet: when any of them
            // changes picture, the whole sprite stays where it is now (moving
            // only some would put the body over the face).
            if (battle && unsteady.count(sheet(triangle))) {
                continue;
            }
            movedTriangles[j] = 1;
            if (picture(previous, triangle)) {
                for (unsigned v = 0; v < 3; ++v) {
                    for (unsigned k = 0; k < 4; ++k) {
                        auto& value = triangle.vertices[v].clip[k];
                        value = previous.vertices[v].clip[k] + (value - previous.vertices[v].clip[k]) * alpha;
                    }
                }
            } else {
                // Another picture (a sprite's next frame): its own shape, only
                // moved, by its first corner's way (shared by a quad's two triangles).
                std::array<float, 4> back;
                for (unsigned k = 0; k < 4; ++k) {
                    back[k] = (triangle.vertices[0].clip[k] - previous.vertices[0].clip[k]) * (1 - alpha);
                }
                for (unsigned v = 0; v < 3; ++v) {
                    for (unsigned k = 0; k < 4; ++k) {
                        triangle.vertices[v].clip[k] -= back[k];
                    }
                }
            }
        }
    }

    void stitchSharedCorners() {
        const auto& movedTriangles = kept.movedTriangles;
        // A corner shared with a moved triangle moves with it, so that meshes
        // stay closed (a triangle left in place would open its edges).
        auto& corners = kept.corners;
        corners.clear();
        const auto cornerKey = [](const std::array<float, 4>& c) {
            std::uint64_t h = 1469598103934665603ull;
            for (const float f : c) {
                h = (h ^ std::bit_cast<std::uint32_t>(f)) * 1099511628211ull;
            }
            return h;
        };
        for (std::size_t j = 0; j < out.size(); ++j) {
            if (movedTriangles[j]) {
                for (unsigned v = 0; v < 3; ++v) {
                    corners.emplace(cornerKey(to[j].vertices[v].clip), out[j].vertices[v].clip);
                }
            }
        }
        if (!corners.empty()) {
            for (std::size_t j = 0; j < out.size(); ++j) {
                if (out[j].perspective && !movedTriangles[j]) {
                    for (unsigned v = 0; v < 3; ++v) {
                        if (const auto found = corners.find(cornerKey(to[j].vertices[v].clip));
                            found != corners.end()) {
                            out[j].vertices[v].clip = found->second;
                        }
                    }
                }
            }
        }
    }
};

void FramePresenter::keepForInterpolation(int mode, const std::vector<GpuBatch>& batches, int width,
                                          int height, unsigned slot) {
    auto& kept = interpolation_;
    const bool same = kept.mode == mode && kept.width == width && kept.height == height &&
                      kept.slot == slot && kept.current.size() == batches.size();
    std::swap(kept.previous, kept.current);
    kept.current.resize(batches.size());
    for (std::size_t b = 0; b < batches.size(); ++b) {
        kept.current[b].assign(batches[b].triangles.begin(), batches[b].triangles.end());
    }
    kept.valid = same && window_.interpolating();
    kept.mode = mode;
    kept.width = width;
    kept.height = height;
    kept.slot = slot;
}

void FramePresenter::startPlaces() {
    ProfileScope timing("interp-match");
    auto& kept = interpolation_;
    kept.work.resize(kept.current.size());
    for (std::size_t b = 0; b < kept.current.size(); ++b) {
        BatchInterpolator(kept, b).interpolate(0);
    }
}

bool FramePresenter::presentBetween(float alpha) {
    auto& kept = interpolation_;
    if (!kept.valid || !presentable_) {
        return false;
    }
    {
        ProfileScope timing("render3D-between");
        window_.gpu().renderBetween(kept.slot, alpha);
    }
    window_.present(layout_, recipes_, std::exchange(recipesFresh_, false));
    return true;
}
} // namespace pc
