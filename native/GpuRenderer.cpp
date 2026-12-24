#include "GpuRenderer.hpp"
#include "GpuShaders.hpp"
#include "DualScreen.hpp"
#include "HdPictures.hpp"
#include "GlLoader.hpp"
#include "GxTextures.hpp"
#include "Profile.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <string>

namespace pc {
namespace {
// Profiling only (DQV_PROFILE=gpu): waits for the GPU, charging its time to `stage`.
void gpuCheckpoint(const char* stage) {
    static const bool enabled = [] {
        const char* v = std::getenv("DQV_PROFILE");
        return v && std::string(v) == "gpu";
    }();
    if (enabled) {
        ProfileScope timing(stage);
        gl::Finish();
    }
}
} // namespace

namespace {
unsigned compile(unsigned type, const char* source) {
    const auto shader = gl::CreateShader(type);
    gl::ShaderSource(shader, 1, &source, nullptr);
    gl::CompileShader(shader);
    int ok = 0;
    gl::GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048]{};
        gl::GetShaderInfoLog(shader, sizeof log, nullptr, log);
        gl::DeleteShader(shader);
        throw std::runtime_error(std::string("Shader compilation failed: ") + log);
    }
    return shader;
}

unsigned link(const char* vertex, const char* fragment) {
    const auto program = gl::CreateProgram(), v = compile(GL_VERTEX_SHADER, vertex),
               f = compile(GL_FRAGMENT_SHADER, fragment);
    gl::AttachShader(program, v);
    gl::AttachShader(program, f);
    gl::LinkProgram(program);
    gl::DeleteShader(v);
    gl::DeleteShader(f);
    int ok = 0;
    gl::GetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048]{};
        gl::GetProgramInfoLog(program, sizeof log, nullptr, log);
        gl::DeleteProgram(program);
        throw std::runtime_error(std::string("Shader link failed: ") + log);
    }
    return program;
}

int uniform(unsigned program, const char* name) {
    return gl::GetUniformLocation(program, name);
}

} // namespace

GpuMatrix gpuIdentity() {
    return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
}

GpuMatrix gpuMultiply(const GpuMatrix& a, const GpuMatrix& b) {
    GpuMatrix r{};
    for (unsigned row = 0; row < 4; ++row) {
        for (unsigned col = 0; col < 4; ++col) {
            for (unsigned k = 0; k < 4; ++k) {
                r[row * 4 + col] += a[row * 4 + k] * b[k * 4 + col];
            }
        }
    }
    return r;
}

GpuMatrix gpuPlacement(float left, float top, float right, float bottom) {
    const float sx = (right - left) / 2, sy = (top - bottom) / 2, cx = (right + left) / 2,
                cy = (top + bottom) / 2;
    return {sx, 0, 0, cx, 0, sy, 0, cy, 0, 0, 1, 0, 0, 0, 0, 1};
}

GpuRenderer::GpuRenderer() {
    program_ = link(shaders::sceneVertex, shaders::sceneFragment);
    fogProgram_ = link(shaders::fullscreenVertex, shaders::fogFragment);
    composeProgram_ = link(shaders::fullscreenVertex, shaders::composeFragment);
    reduceProgram_ = link(shaders::fullscreenVertex, shaders::reduceFragment);
    overlayProgram_ = link(shaders::overlayVertex, shaders::overlayFragment);
    gl::GenVertexArrays(2, vertexArrays_);
    gl::GenVertexArrays(1, &emptyArray_);
    gl::GenBuffers(2, vertexBuffers_);
    for (unsigned slot = 0; slot < 2; ++slot) {
        gl::BindVertexArray(vertexArrays_[slot]);
        gl::BindBuffer(GL_ARRAY_BUFFER, vertexBuffers_[slot]);
        for (unsigned i = 0; i < 8; ++i) {
            gl::EnableVertexAttribArray(i);
            const auto offset = reinterpret_cast<void*>(std::uintptr_t(i * 16));
            if (i == 3) {
                gl::VertexAttribIPointer(i, 4, GL_UNSIGNED_INT, sizeof(GpuVertex), offset);
            } else {
                gl::VertexAttribPointer(i, 4, GL_FLOAT, GL_FALSE, sizeof(GpuVertex), offset);
            }
        }
    }
    gl::BindVertexArray(0);
    gl::GenTextures(4, recipeTextures_);
    for (auto texture : recipeTextures_) {
        gl::BindTexture(GL_TEXTURE_2D, texture);
        gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, GpuLayout::recipeRows, 0, GL_BGRA, GL_UNSIGNED_BYTE,
                       nullptr);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    gl::GenQueries(timingQueries, frameQueries_);
    gl::GenTextures(1, &hdAtlas_);
    gl::BindTexture(GL_TEXTURE_2D, hdAtlas_);
    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, hdCellSize * hdAtlasCells, hdCellSize * hdAtlasCells, 0,
                   GL_BGRA, GL_UNSIGNED_BYTE, nullptr);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl::GenTextures(1, &sideColumns_);
    gl::BindTexture(GL_TEXTURE_2D, sideColumns_);
    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_R32I, 2, 384, 0, GL_RED_INTEGER, GL_INT, nullptr);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

GpuRenderer::~GpuRenderer() {
    for (auto& [key, texture] : textures_) {
        gl::DeleteTextures(1, &texture.name);
    }
    release(scene_[0]);
    release(scene_[1]);
    release(fogged_[0]);
    release(fogged_[1]);
    release(native_);
    release(output_);
    release(world_);
    if (readBuffers_[0]) {
        gl::DeleteBuffers(2, readBuffers_);
    }
    if (queryActive_) {
        gl::EndQuery(GL_TIME_ELAPSED);
    }
    gl::DeleteQueries(timingQueries, frameQueries_);
    gl::DeleteTextures(4, recipeTextures_);
    gl::DeleteTextures(1, &sideColumns_);
    gl::DeleteTextures(1, &hdAtlas_);
    gl::DeleteBuffers(2, vertexBuffers_);
    gl::DeleteVertexArrays(2, vertexArrays_);
    gl::DeleteVertexArrays(1, &emptyArray_);
    for (auto program : {program_, fogProgram_, composeProgram_, reduceProgram_, overlayProgram_}) {
        gl::DeleteProgram(program);
    }
    for (auto& [id, picture] : overlays_) {
        gl::DeleteTextures(1, &picture.name);
    }
}

void GpuRenderer::drawOverlay(unsigned id, std::span<const std::uint32_t> pixels, int width, int height,
                              bool changed, int x, int y, int windowWidth, int windowHeight) {
    auto& picture = overlays_[id];
    if (!picture.name) {
        gl::GenTextures(1, &picture.name);
        gl::BindTexture(GL_TEXTURE_2D, picture.name);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        changed = true;
    }
    gl::ActiveTexture(GL_TEXTURE0);
    gl::BindTexture(GL_TEXTURE_2D, picture.name);
    if (changed || picture.width != width || picture.height != height) {
        gl::PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE,
                       pixels.data());
        picture.width = width;
        picture.height = height;
    }
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl::Viewport(0, 0, windowWidth, windowHeight);
    gl::UseProgram(overlayProgram_);
    gl::BindVertexArray(emptyArray_);
    gl::Uniform1i(uniform(overlayProgram_, "uPicture"), 0);
    const float x0 = 2.f * x / windowWidth - 1, x1 = 2.f * (x + width) / windowWidth - 1,
                y0 = 1 - 2.f * (y + height) / windowHeight, y1 = 1 - 2.f * y / windowHeight;
    gl::Uniform4f(uniform(overlayProgram_, "uRect"), x0, y0, x1, y1);
    gl::Enable(GL_BLEND);
    gl::BlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    gl::DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gl::Disable(GL_BLEND);
}

int GpuRenderer::supersample() const {
    return std::clamp(
        settings.autoQuality ? std::min(settings.supersample, autoSupersample_) : settings.supersample, 1, 4);
}

void GpuRenderer::beginFrameTiming() {
    if (queryActive_ || queriesPending_ == timingQueries) {
        return;
    }
    gl::BeginQuery(GL_TIME_ELAPSED, frameQueries_[queryHead_]);
    queryActive_ = true;
}

void GpuRenderer::endFrameTiming(bool endsFrame) {
    // Each 3D render and each composition is timed on its own: one query over
    // all of a frame would also count the GPU waiting for the CPU between them.
    if (queryActive_) {
        gl::EndQuery(GL_TIME_ELAPSED);
        queryActive_ = false;
        queryEndsFrame_[queryHead_] = endsFrame;
        queryHead_ = (queryHead_ + 1) % timingQueries;
        ++queriesPending_;
    }
    // Results arrive a few frames later; collect those that are ready.
    while (queriesPending_) {
        const auto index = (queryHead_ + timingQueries - queriesPending_) % timingQueries;
        const auto query = frameQueries_[index];
        int available = 0;
        gl::GetQueryObjectiv(query, GL_QUERY_RESULT_AVAILABLE, &available);
        if (!available) {
            break;
        }
        GLuint64 time = 0;
        gl::GetQueryObjectui64v(query, GL_QUERY_RESULT, &time);
        --queriesPending_;
        gpuTime_ += double(time);
        gpuSamples_ += queryEndsFrame_[index] ? 1 : 0;
        if (profiling()) {
            profileAdd("gpu-frame", double(time) / 1000, queryEndsFrame_[index] ? 1 : 0);
        }
    }
    if (gpuSamples_ < 30) {
        return;
    }
    // Over 11 ms of GPU work per frame leaves too little margin for 60 frames
    // per second: lower the supersampling. Raise it again after a long quiet spell.
    const double milliseconds = gpuTime_ / gpuSamples_ / 1e6;
    const int current = supersample();
    gpuTime_ = 0;
    gpuSamples_ = 0;
    if (!settings.autoQuality) {
        return;
    }
    // Lower after two busy half-seconds; raise when the next factor (cost
    // growing with its square) would still leave a wide margin.
    const double next = milliseconds * double((current + 1) * (current + 1)) / double(current * current);
    // Thresholds for 60 frames per second (12 and 7 ms), scaled to the frame rate.
    const double budget = settings.frameMilliseconds / (1000.0 / 60);
    if (milliseconds > 12 * budget && current > 1) {
        quietWindows_ = 0;
        if (++busyWindows_ >= 2) {
            autoSupersample_ = current - 1;
            busyWindows_ = 0;
            std::printf("GPU %.1f ms par image: supersampling x%d\n", milliseconds, autoSupersample_);
        }
    } else if (next < 7 * budget && current < settings.supersample) {
        busyWindows_ = 0;
        if (++quietWindows_ >= 4) {
            autoSupersample_ = current + 1;
            quietWindows_ = 0;
            std::printf("GPU %.1f ms par image: supersampling x%d\n", milliseconds, autoSupersample_);
        }
    } else {
        quietWindows_ = busyWindows_ = 0;
    }
}

void GpuRenderer::keepWorld() {
    const auto& source = fogApplied_[0] ? fogged_[0] : scene_[0];
    if (!source.framebuffer) {
        return;
    }
    resize(world_, source.width, source.height, false, false);
    gl::BindFramebuffer(GL_READ_FRAMEBUFFER, source.framebuffer);
    gl::BindFramebuffer(GL_DRAW_FRAMEBUFFER, world_.framebuffer);
    gl::BlitFramebuffer(0, 0, source.width, source.height, 0, 0, source.width, source.height,
                        GL_COLOR_BUFFER_BIT, GL_NEAREST);
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
}

unsigned GpuRenderer::threeColor(unsigned slot) const {
    return fogApplied_[slot] ? fogged_[slot].color : scene_[slot].color;
}

void GpuRenderer::release(Target& target) {
    if (target.framebuffer) {
        gl::DeleteFramebuffers(1, &target.framebuffer);
    }
    for (auto* texture : {&target.color, &target.attributes, &target.depth}) {
        if (*texture) {
            gl::DeleteTextures(1, texture);
        }
    }
    target = Target{};
}

void GpuRenderer::resize(Target& target, int width, int height, bool attributes, bool depth) {
    if (target.framebuffer && target.width == width && target.height == height) {
        return;
    }
    release(target);
    target.width = width;
    target.height = height;
    auto texture = [&](unsigned& name, int internal, unsigned format, unsigned type, bool linear) {
        gl::GenTextures(1, &name);
        gl::BindTexture(GL_TEXTURE_2D, name);
        gl::TexImage2D(GL_TEXTURE_2D, 0, internal, width, height, 0, format, type, nullptr);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linear ? GL_LINEAR : GL_NEAREST);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    };
    gl::GenFramebuffers(1, &target.framebuffer);
    gl::BindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    texture(target.color, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, true);
    gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.color, 0);
    if (attributes) {
        texture(target.attributes, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, false);
        gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, target.attributes, 0);
    }
    if (depth) {
        texture(target.depth, GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, false);
        gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, target.depth, 0);
    }
    const unsigned buffers[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    gl::DrawBuffers(attributes ? 2 : 1, buffers);
    if (gl::CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        throw std::runtime_error("Incomplete OpenGL framebuffer");
    }
}

void GpuRenderer::render3D(std::span<const GpuBatch> batches, const GxRasterState& state,
                           GxTextures& textures, const GxRenderOptions& options, int width, int height,
                           const GpuFogSplit& fog, unsigned slot, bool draw) {
    // Supersampling stays within a 4096-pixel target (4K windows render at 1x).
    beginFrameTiming();
    int ss = supersample();
    while (ss > 1 && std::max(width, height) * ss > 4096) {
        --ss;
    }
    auto& fogged = fogged_[slot & 1];
    lastSlot_ = slot & 1;
    ++renders_;
    auto& scene = scene_[slot & 1];
    resize(scene, width * ss, height * ss, true, true);
    resize(fogged, width * ss, height * ss, false, false);
    prepareTextures(batches, textures, options);
    upgradeTextures();

    auto& last = last_[slot & 1];
    last.polygons = preparePolygons(batches, textures, options);
    last.submission = orderPolygons(last.polygons, options.manualSort);
    last.state = state;
    last.options = options;
    last.fog = fog;
    ProfileScope drawTiming("r3d-draw");
    if (draw) {
        drawScene(scene, state, options, last.polygons, last.submission, slot & 1, 1, true);
        gpuCheckpoint("gpu-scene");
    } else {
        const auto& vertices = last.submission.vertices;
        gl::BindBuffer(GL_ARRAY_BUFFER, vertexBuffers_[slot & 1]);
        gl::BufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GpuVertex), vertices.data(), GL_STREAM_DRAW);
    }
    releaseUnusedTextures();
    if (draw) {
        applyFog(scene, fogged, state, fog, lastSlot_);
    }
    endFrameTiming(false);
}

void GpuRenderer::renderBetween(unsigned slot, float alpha) {
    beginFrameTiming();
    slot &= 1;
    lastSlot_ = slot;
    const auto& last = last_[slot];
    drawScene(scene_[slot], last.state, last.options, last.polygons, last.submission, slot, alpha, false);
    gpuCheckpoint("gpu-scene");
    applyFog(scene_[slot], fogged_[slot], last.state, last.fog, slot);
    endFrameTiming(false);
}

void GpuRenderer::drawScene(const Target& scene, const GxRasterState& state, const GxRenderOptions& options,
                            const std::vector<Prepared>& polygons, const Submission& submission,
                            unsigned slot, float alpha, bool upload) {
    const auto& order = submission.order;
    const auto& vertices = submission.vertices;
    gl::BindFramebuffer(GL_FRAMEBUFFER, scene.framebuffer);
    gl::Viewport(0, 0, scene.width, scene.height);
    gl::Disable(GL_SCISSOR_TEST);
    gl::Disable(GL_CULL_FACE);
    gl::ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl::DepthMask(GL_TRUE);
    gl::StencilMask(0xff);
    const unsigned clear = state.clearColor, clearAlpha = (clear >> 16) & 31;
    const float ca = clearAlpha / 31.f;
    const float clearColor[4] = {expandColorChannel(clear & 31) / 63.f * ca,
                                 expandColorChannel((clear >> 5) & 31) / 63.f * ca,
                                 expandColorChannel((clear >> 10) & 31) / 63.f * ca, ca};
    const float clearAttributes[4] = {(clear >> 15) & 1 ? 1.f : 0.f, float((clear >> 24) & 63) / 63.f, 0, 1};
    gl::ClearBufferfv(GL_COLOR, 0, clearColor);
    gl::ClearBufferfv(GL_COLOR, 1, clearAttributes);
    gl::ClearBufferfi(GL_DEPTH_STENCIL, 0, float((unsigned(state.clearDepth) << 9) | 511) / 16777215.f, 0);
    if (!vertices.empty()) {
        gl::UseProgram(program_);
        gl::Uniform1i(uniform(program_, "uTexture"), 0);
        gl::Uniform1i(uniform(program_, "uControl"), int(options.displayControl));
        gl::Uniform1f(uniform(program_, "uAlphaReference"), float(options.alphaTest & 31));
        gl::Uniform1i(uniform(program_, "uWBuffer"), options.wBuffer ? 1 : 0);
        float toon[96];
        for (unsigned i = 0; i < 32; ++i) {
            for (unsigned c = 0; c < 3; ++c) {
                toon[i * 3 + c] = expandColorChannel((state.toonTable[i] >> (5 * c)) & 31);
            }
        }
        gl::Uniform3fv(uniform(program_, "uToon"), 32, toon);
        gl::Uniform1f(uniform(program_, "uAlpha"), alpha);
        const int passLocation = uniform(program_, "uPass");
        gl::BindVertexArray(vertexArrays_[slot]);
        if (upload) {
            gl::BindBuffer(GL_ARRAY_BUFFER, vertexBuffers_[slot]);
            gl::BufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GpuVertex), vertices.data(),
                           GL_STREAM_DRAW);
        }
        gl::Enable(GL_DEPTH_TEST);
        gl::Enable(GL_STENCIL_TEST);
        gl::ActiveTexture(GL_TEXTURE0);
        for (unsigned plane = 0; plane < 4; ++plane) {
            gl::Enable(GL_CLIP_DISTANCE0 + plane);
        }
        const bool blending = (options.displayControl & 8) != 0;
        const int filter = settings.smoothTextures ? GL_LINEAR : GL_NEAREST;
        std::size_t start = 0;
        while (start < order.size()) {
            const auto& first = polygons[order[start]];
            const auto attributes = first.attributes, mode = (attributes >> 4) & 3,
                       id = (attributes >> 24) & 63;
            const unsigned kind = mode == 3 ? (id ? 2 : 1) : 0;
            auto same = [&](const Prepared& p) {
                const auto a = p.attributes, m = (a >> 4) & 3, i = (a >> 24) & 63;
                return p.texture == first.texture && p.wrap == first.wrap && p.crisp == first.crisp &&
                       p.translucent == first.translucent && (m == 3 ? (i ? 2u : 1u) : 0u) == kind &&
                       ((a ^ attributes) & ((1u << 14) | (1u << 11))) == 0 &&
                       (!first.translucent && kind == 0 || i == id);
            };
            std::size_t end = start + 1;
            while (end < order.size() && same(polygons[order[end]])) {
                ++end;
            }
            if (first.texture) {
                gl::BindTexture(GL_TEXTURE_2D, first.texture);
                const bool smooth = settings.smoothTextures && !first.crisp;
                // Sampling parameters are only sent when they change for this texture.
                const bool crisp = first.crisp && first.texture != world_.color;
                const unsigned sampling =
                    first.wrap | (smooth ? 16u : 0u) | (filter == GL_LINEAR ? 32u : 0u) | (crisp ? 64u : 0u);
                auto& known = samplingState_[first.texture];
                if (known != sampling + 1) {
                    known = sampling + 1;
                    auto wrap = [&](bool repeat, bool flip) {
                        return repeat ? (flip ? GL_MIRRORED_REPEAT : GL_REPEAT) : GL_CLAMP_TO_EDGE;
                    };
                    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap(first.wrap & 1, first.wrap & 4));
                    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap(first.wrap & 2, first.wrap & 8));
                    // Crisp pictures blend only their texels' edges (the shader keeps
                    // them square): linear filtering, the full-size level.
                    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                                      smooth  ? GL_LINEAR_MIPMAP_LINEAR
                                      : crisp ? GL_LINEAR
                                              : GL_NEAREST);
                    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                                      smooth  ? filter
                                      : crisp ? GL_LINEAR
                                              : GL_NEAREST);
                }
            }
            gl::DepthFunc(GL_LESS);
            gl::ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            if (kind == 1) {
                // Shadow volume mask: flag pixels where the depth test fails.
                gl::Uniform1i(passLocation, 1);
                gl::Disable(GL_BLEND);
                gl::ColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
                gl::DepthMask(GL_FALSE);
                gl::StencilFunc(GL_ALWAYS, 0x80, 0xff);
                gl::StencilMask(0x80);
                gl::StencilOp(GL_KEEP, GL_REPLACE, GL_KEEP);
            } else if (kind == 2) {
                gl::Uniform1i(passLocation, 1);
                if (first.translucent && blending) {
                    gl::Enable(GL_BLEND);
                    gl::BlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
                } else {
                    gl::Disable(GL_BLEND);
                }
                gl::DepthMask((attributes & (1 << 11)) ? GL_TRUE : GL_FALSE);
                gl::StencilFunc(GL_EQUAL, 0x80, 0x80);
                gl::StencilMask(0x80);
                gl::StencilOp(GL_KEEP, GL_KEEP, GL_ZERO);
            } else if (first.translucent) {
                gl::Uniform1i(passLocation, 1);
                if (blending) {
                    gl::Enable(GL_BLEND);
                    gl::BlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
                } else {
                    gl::Disable(GL_BLEND);
                }
                gl::DepthMask((attributes & (1 << 11)) ? GL_TRUE : GL_FALSE);
                gl::StencilFunc(GL_NOTEQUAL, int(0x40 | id), 0x7f);
                gl::StencilMask(0x7f);
                gl::StencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
            } else {
                gl::Uniform1i(passLocation, 0);
                gl::Disable(GL_BLEND);
                gl::DepthMask(GL_TRUE);
                gl::StencilFunc(GL_ALWAYS, 0, 0xff);
                gl::StencilMask(0x7f);
                gl::StencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
            }
            gl::DrawArrays(GL_TRIANGLES, int(start * 3), int((end - start) * 3));
            start = end;
        }
        gl::Disable(GL_BLEND);
        gl::Disable(GL_DEPTH_TEST);
        gl::Disable(GL_STENCIL_TEST);
        for (unsigned plane = 0; plane < 4; ++plane) {
            gl::Disable(GL_CLIP_DISTANCE0 + plane);
        }
        gl::DepthMask(GL_TRUE);
        gl::StencilMask(0xff);
        gl::ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    }
}

void GpuRenderer::applyFog(const Target& scene, const Target& fogged, const GxRasterState& state,
                           const GpuFogSplit& fog, unsigned slot) {
    // Fog uses the stored depth and the per-pixel fog flag. Without fog the
    // scene itself is the result.
    const GxRasterState* fogs[2] = {&state, fog.upper ? fog.upper : &state};
    fogApplied_[slot] = fogs[0]->fogEnabled || fogs[1]->fogEnabled;
    if (!fogApplied_[slot]) {
        return;
    }
    gl::BindFramebuffer(GL_FRAMEBUFFER, fogged.framebuffer);
    gl::Viewport(0, 0, fogged.width, fogged.height);
    gl::UseProgram(fogProgram_);
    gl::BindVertexArray(emptyArray_);
    gl::ActiveTexture(GL_TEXTURE0);
    gl::BindTexture(GL_TEXTURE_2D, scene.color);
    gl::ActiveTexture(GL_TEXTURE1);
    gl::BindTexture(GL_TEXTURE_2D, scene.depth);
    gl::ActiveTexture(GL_TEXTURE2);
    gl::BindTexture(GL_TEXTURE_2D, scene.attributes);
    gl::Uniform1i(uniform(fogProgram_, "uColor"), 0);
    gl::Uniform1i(uniform(fogProgram_, "uDepth"), 1);
    gl::Uniform1i(uniform(fogProgram_, "uAttributes"), 2);
    int enabled[2], alphaOnly[2];
    float colors[8], table[64], offsets[2], steps[2];
    for (unsigned i = 0; i < 2; ++i) {
        const auto& f = *fogs[i];
        const auto c = f.fogColor;
        enabled[i] = f.fogEnabled ? 1 : 0;
        alphaOnly[i] = f.fogAlphaOnly ? 1 : 0;
        colors[i * 4] = expandColorChannel(c & 31) / 63.f;
        colors[i * 4 + 1] = expandColorChannel((c >> 5) & 31) / 63.f;
        colors[i * 4 + 2] = expandColorChannel((c >> 10) & 31) / 63.f;
        colors[i * 4 + 3] = ((c >> 16) & 31) / 31.f;
        for (unsigned n = 0; n < 32; ++n) {
            table[i * 32 + n] = f.fogTable[n] == 127 ? 128.f : float(f.fogTable[n] & 127);
        }
        offsets[i] = float(f.fogOffset);
        steps[i] = float(0x400u >> std::min(15u, f.fogSlope));
    }
    gl::Uniform1iv(uniform(fogProgram_, "uEnabled"), 2, enabled);
    gl::Uniform1iv(uniform(fogProgram_, "uAlphaOnly"), 2, alphaOnly);
    gl::Uniform4fv(uniform(fogProgram_, "uFogColor"), 2, colors);
    gl::Uniform1fv(uniform(fogProgram_, "uFogTable"), 64, table);
    gl::Uniform1fv(uniform(fogProgram_, "uFogOffset"), 2, offsets);
    gl::Uniform1fv(uniform(fogProgram_, "uFogStep"), 2, steps);
    gl::Uniform1f(uniform(fogProgram_, "uSplit"), fog.split * float(fogged.height));
    gl::Uniform1f(uniform(fogProgram_, "uBand"), fog.band * float(fogged.height));
    gl::DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gl::ActiveTexture(GL_TEXTURE0);
    gpuCheckpoint("gpu-fog");
}

void GpuRenderer::readNative(std::vector<std::uint32_t>& pixels, bool immediate,
                             const std::array<float, 4>& source, unsigned key) {
    ProfileScope timing(immediate ? "readNative-sync" : "readNative");
    resize(native_, 256, 192, false, false);
    gl::BindFramebuffer(GL_FRAMEBUFFER, native_.framebuffer);
    gl::Viewport(0, 0, 256, 192);
    gl::UseProgram(reduceProgram_);
    gl::BindVertexArray(emptyArray_);
    const auto& fogged = fogged_[lastSlot_];
    gl::ActiveTexture(GL_TEXTURE0);
    gl::BindTexture(GL_TEXTURE_2D, threeColor(lastSlot_));
    gl::Uniform1i(uniform(reduceProgram_, "uSource"), 0);
    // Source rectangle in target fractions, y from the top (GL rows start at the bottom).
    gl::Uniform2f(uniform(reduceProgram_, "uOrigin"), source[0] * fogged.width,
                  (1 - source[1] - source[3]) * fogged.height);
    gl::Uniform2f(uniform(reduceProgram_, "uScale"), source[2] * fogged.width / 256.f,
                  source[3] * fogged.height / 192.f);
    gl::DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    std::vector<std::uint32_t> raw(256 * 192);
    gl::PixelStorei(GL_PACK_ALIGNMENT, 4);
    key &= 1;
    if (immediate || !readPending_[key]) {
        gl::ReadPixels(0, 0, 256, 192, GL_BGRA, GL_UNSIGNED_BYTE, raw.data());
    }
    if (immediate) {
        readPending_[key] = false;
    } else {
        if (!readBuffers_[0]) {
            gl::GenBuffers(2, readBuffers_);
            for (auto buffer : readBuffers_) {
                gl::BindBuffer(GL_PIXEL_PACK_BUFFER, buffer);
                gl::BufferData(GL_PIXEL_PACK_BUFFER, raw.size() * 4, nullptr, GL_STREAM_READ);
            }
        }
        // Each key (screen) collects what its previous call queued, then queues this frame.
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, readBuffers_[key]);
        if (readPending_[key]) {
            if (const auto* mapped =
                    static_cast<const std::uint32_t*>(gl::MapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY))) {
                std::copy_n(mapped, raw.size(), raw.data());
                gl::UnmapBuffer(GL_PIXEL_PACK_BUFFER);
            }
        }
        gl::ReadPixels(0, 0, 256, 192, GL_BGRA, GL_UNSIGNED_BYTE, nullptr);
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        readPending_[key] = true;
    }
    pixels.resize(raw.size());
    for (unsigned y = 0; y < 192; ++y) {
        for (unsigned x = 0; x < 256; ++x) {
            const auto p = raw[(191 - y) * 256 + x], a = p >> 24;
            auto channel = [&](unsigned shift) {
                return a ? std::min(255u, (((p >> shift) & 255) * 255 + a / 2) / a) : 0u;
            };
            pixels[y * 256 + x] = (a << 24) | (channel(16) << 16) | (channel(8) << 8) | channel(0);
        }
    }
}

void GpuRenderer::present(const GpuLayout& layout, std::span<const std::uint32_t> recipes, int windowWidth,
                          int windowHeight, bool stretch, bool recipesChanged) {
    constexpr std::size_t plane = std::size_t(256) * GpuLayout::recipeRows;
    if (recipes.size() != plane * 4) {
        throw std::runtime_error("Composition recipes have an unexpected size");
    }
    for (unsigned plane = 0; plane < 4 && recipesChanged; ++plane) {
        gl::BindTexture(GL_TEXTURE_2D, recipeTextures_[plane]);
        gl::PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl::TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, GpuLayout::recipeRows, GL_BGRA, GL_UNSIGNED_BYTE,
                          recipes.data() + plane * std::size_t(256) * GpuLayout::recipeRows);
    }
    std::optional<ProfileScope> stage(std::in_place, "present-upload");
    uploadHdPictures();
    if (layout.sides && recipesChanged) {
        // Per row, the column whose 3D effects continue beside the screens: the
        // nearest one showing the 3D layer directly (recipe kind 1), searched
        // from that side for 33 columns, then from the other edge for 32.
        std::array<std::int32_t, 2 * 384> columns;
        auto direct = [&](unsigned y, int x) { return (recipes[y * 256 + x] >> 24) == 1; };
        for (unsigned y = 0; y < 384; ++y) {
            for (unsigned side = 0; side < 2; ++side) {
                int found = -1;
                for (int i = 0; i < 65 && found < 0; ++i) {
                    const int along = i < 33 ? i : 255 - (i - 33), x = side ? 255 - along : along;
                    if (direct(y, x)) {
                        found = x;
                    }
                }
                columns[y * 2 + side] = found;
            }
        }
        gl::BindTexture(GL_TEXTURE_2D, sideColumns_);
        gl::TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 2, 384, GL_RED_INTEGER, GL_INT, columns.data());
    }
    stage.emplace("present-draw");
    beginFrameTiming();
    // A new window size starts again from the highest quality.
    if (output_.width != windowWidth || output_.height != windowHeight) {
        autoSupersample_ = 2;
        gpuTime_ = 0;
        gpuSamples_ = 0;
    }
    // Composed off screen, so a hidden window can still be read back.
    resize(output_, windowWidth, windowHeight, false, false);
    gl::BindFramebuffer(GL_FRAMEBUFFER, output_.framebuffer);
    gl::Viewport(0, 0, windowWidth, windowHeight);
    gl::ClearColor(0, 0, 0, 1);
    gl::Clear(GL_COLOR_BUFFER_BIT);
    int x = 0, y = 0, w = windowWidth, h = windowHeight;
    if (!stretch) {
        const float scale = std::min(windowWidth / layout.canvasWidth, windowHeight / layout.canvasHeight);
        w = int(std::lround(layout.canvasWidth * scale));
        h = int(std::lround(layout.canvasHeight * scale));
        x = (windowWidth - w) / 2;
        y = (windowHeight - h) / 2;
    }
    gl::Viewport(x, y, w, h);
    gl::UseProgram(composeProgram_);
    gl::BindVertexArray(emptyArray_);
    for (unsigned plane = 0; plane < 3; ++plane) {
        gl::ActiveTexture(GL_TEXTURE0 + plane);
        gl::BindTexture(GL_TEXTURE_2D, recipeTextures_[plane]);
        gl::Uniform1i(uniform(composeProgram_, ("uRecipe" + std::to_string(plane)).c_str()), int(plane));
    }
    for (unsigned slot = 0; slot < 2; ++slot) {
        const auto& rect = layout.threeRects[slot];
        const bool used = fogged_[slot].framebuffer && rect[2] > 0 && rect[3] > 0;
        gl::ActiveTexture(GL_TEXTURE3 + slot);
        gl::BindTexture(GL_TEXTURE_2D, fogged_[slot].framebuffer ? threeColor(slot) : 0);
        const auto suffix = std::to_string(slot);
        gl::Uniform1i(uniform(composeProgram_, ("uThree" + suffix).c_str()), int(3 + slot));
        gl::Uniform4f(uniform(composeProgram_, ("uThreeRect" + suffix).c_str()), rect[0], rect[1],
                      used ? rect[2] : 0.f, used ? rect[3] : 0.f);
    }
    gl::ActiveTexture(GL_TEXTURE5);
    gl::BindTexture(GL_TEXTURE_2D, sideColumns_);
    gl::Uniform1i(uniform(composeProgram_, "uSideColumns"), 5);
    gl::ActiveTexture(GL_TEXTURE6);
    gl::BindTexture(GL_TEXTURE_2D, recipeTextures_[3]);
    gl::Uniform1i(uniform(composeProgram_, "uRecipe3"), 6);
    gl::ActiveTexture(GL_TEXTURE7);
    gl::BindTexture(GL_TEXTURE_2D, hdAtlas_);
    gl::Uniform1i(uniform(composeProgram_, "uHdAtlas"), 7);
    gl::Uniform2f(uniform(composeProgram_, "uCanvas"), layout.canvasWidth, layout.canvasHeight);
    gl::Uniform1i(uniform(composeProgram_, "uSides"), layout.sides && fogged_[0].framebuffer ? 1 : 0);
    gl::Uniform1i(uniform(composeProgram_, "uPlaced"), layout.placed ? 1 : 0);
    gl::Uniform1f(uniform(composeProgram_, "uTopScale"), layout.topScale);
    gl::Uniform1i(uniform(composeProgram_, "uBand"), layout.band ? 1 : 0);
    gl::Uniform1f(uniform(composeProgram_, "uInsetAlpha"), layout.insetAlpha);
    gl::Uniform4f(uniform(composeProgram_, "uScreen0"), layout.screens[0][0], layout.screens[0][1],
                  layout.screens[0][2], layout.screens[0][3]);
    gl::Uniform4f(uniform(composeProgram_, "uScreen1"), layout.screens[1][0], layout.screens[1][1],
                  layout.screens[1][2], layout.screens[1][3]);
    gl::Uniform4f(uniform(composeProgram_, "uInset"), layout.inset[0], layout.inset[1],
                  fogged_[1].framebuffer ? layout.inset[2] : 0.f, layout.inset[3]);
    gl::Uniform1i(uniform(composeProgram_, "uBackdrop3D"),
                  layout.backdrop3D && fogged_[0].framebuffer ? 1 : 0);
    gl::Uniform1i(uniform(composeProgram_, "uThreeScreenRow"), layout.threeScreenBottom ? 288 : 96);
    gl::Uniform1f(uniform(composeProgram_, "uScale"), float(w) / layout.canvasWidth);
    gpuCheckpoint("gpu-upload");
    gl::DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gl::ActiveTexture(GL_TEXTURE0);
    gpuCheckpoint("gpu-compose");
    gl::BindFramebuffer(GL_READ_FRAMEBUFFER, output_.framebuffer);
    gl::BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    gl::BlitFramebuffer(0, 0, windowWidth, windowHeight, 0, 0, windowWidth, windowHeight, GL_COLOR_BUFFER_BIT,
                        GL_NEAREST);
    gpuCheckpoint("gpu-blit");
    endFrameTiming(true);
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
}

std::vector<std::uint32_t> GpuRenderer::readPresented(int& width, int& height) {
    width = output_.width;
    height = output_.height;
    std::vector<std::uint32_t> raw(std::size_t(width) * height), pixels(raw.size());
    gl::BindFramebuffer(GL_FRAMEBUFFER, output_.framebuffer);
    gl::PixelStorei(GL_PACK_ALIGNMENT, 4);
    gl::ReadPixels(0, 0, width, height, GL_BGRA, GL_UNSIGNED_BYTE, raw.data());
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    for (int row = 0; row < height; ++row) {
        std::copy_n(raw.data() + std::size_t(height - 1 - row) * width, width,
                    pixels.data() + std::size_t(row) * width);
    }
    return pixels;
}
} // namespace pc
