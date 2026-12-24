#include "GpuRenderer.hpp"
#include "DualScreen.hpp"
#include "GlLoader.hpp"
#include "HdPictures.hpp"
#include "GxTextures.hpp"
#include "Profile.hpp"
#include <algorithm>
#include <execution>

namespace pc {
namespace {
std::uint64_t hashPixels(const std::vector<std::uint32_t>& pixels) {
    std::uint64_t hash = 1469598103934665603ull;
    for (auto p : pixels) {
        hash ^= p;
        hash *= 1099511628211ull;
    }
    return hash;
}

// Scale2x (EPX): doubles a pixel-art image, continuing its edges instead of blurring them.
// `gentle`: only where the picture meets its transparent background, or between
// colours of close brightness (folds of cloth, hair): the strong contrasts keep
// their pixels, a face's eyes and mouth (1 or 2 pixels, which the full rule bends
// into crescents) among them.
std::uint32_t brightness(std::uint32_t p) {
    return (((p >> 16) & 255) * 77 + ((p >> 8) & 255) * 151 + (p & 255) * 28) >> 8;
}

std::vector<std::uint32_t> scale2x(const std::vector<std::uint32_t>& source, int width, int height,
                                   bool gentle = false) {
    std::vector<std::uint32_t> result(source.size() * 4);
    auto at = [&](int x, int y) {
        return source[std::size_t(std::clamp(y, 0, height - 1)) * width + std::clamp(x, 0, width - 1)];
    };
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const auto p = at(x, y), a = at(x, y - 1), b = at(x + 1, y), c = at(x - 1, y), d = at(x, y + 1);
            auto* out = result.data() + std::size_t(y * 2) * width * 2 + x * 2;
            const auto close = [&](std::uint32_t q) {
                const int difference = int(brightness(q)) - int(brightness(p));
                return difference < 60 && difference > -60;
            };
            const bool edge = !gentle || !(p >> 24), above = edge || !(a >> 24) || close(a),
                       below = edge || !(d >> 24) || close(d);
            out[0] = above && c == a && c != d && a != b ? a : p;
            out[1] = above && a == b && a != c && b != d ? b : p;
            out[width * 2] = below && d == c && d != b && c != a ? c : p;
            out[width * 2 + 1] = below && b == d && b != a && d != c ? d : p;
        }
    }
    return result;
}

void premultiply(std::vector<std::uint32_t>& pixels) {
    for (auto& p : pixels) {
        const auto a = p >> 24;
        auto channel = [&](unsigned shift) { return (((p >> shift) & 255) * a + 127) / 255 << shift; };
        p = (a << 24) | channel(16) | channel(8) | channel(0);
    }
}

// A texture's pixels as uploaded: upscaled (Scale2x passes up to `scale`)
// and premultiplied.
std::vector<std::uint32_t> texturePixels(const Texture& texture, int scale, int& width, int& height,
                                         bool gentle = false) {
    auto pixels = texture.pixels;
    width = texture.width;
    height = texture.height;
    for (int factor = 1; factor < scale && width * height <= 256 * 256; factor *= 2) {
        pixels = scale2x(pixels, width, height, gentle);
        width *= 2;
        height *= 2;
    }
    premultiply(pixels);
    return pixels;
}

} // namespace

void GpuRenderer::uploadHdPictures() {
    for (auto& upload : takeHdUploads()) {
        // Scale2x twice (unless already full size), then premultiplied for filtering.
        auto pixels = upload.pixels.size() == std::size_t(hdCellSize * hdCellSize)
                          ? std::move(upload.pixels)
                          : scale2x(scale2x(upload.pixels, hdSourceSize, hdSourceSize), hdSourceSize * 2,
                                    hdSourceSize * 2);
        premultiply(pixels);
        gl::BindTexture(GL_TEXTURE_2D, hdAtlas_);
        gl::PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl::TexSubImage2D(GL_TEXTURE_2D, 0, (upload.cell % hdAtlasCells) * hdCellSize,
                          (upload.cell / hdAtlasCells) * hdCellSize, hdCellSize, hdCellSize, GL_BGRA,
                          GL_UNSIGNED_BYTE, pixels.data());
    }
}

bool pixelSprite(const GxTriangle& triangle) {
    const auto parameters = triangle.material.texture, format = (parameters >> 26) & 7;
    return triangle.perspective && (unifiedFrame() || wideFieldFrame()) && format != 0 && format != 7 &&
           !((parameters >> 16) & 3) && ((parameters >> 29) & 1);
}

unsigned GpuRenderer::upload(const Texture& texture, std::uint64_t key) {
    const bool asItIs = (key & pixelSpriteKey) != 0, outline = (key & smoothSpriteKey) != 0;
    auto& entry = textures_[key];
    entry.lastUse = renders_;
    // Decoded pixels only change with a new decode (a new version).
    if (entry.name && entry.generation == texture.version) {
        return entry.name;
    }
    entry.generation = texture.version;
    ProfileScope timing("texture-check");
    const auto hash = hashPixels(texture.pixels);
    if (entry.name && entry.hash == hash && entry.width == texture.width && entry.height == texture.height) {
        return entry.name;
    }
    int width = 0, height = 0;
    const auto premultiplied =
        texturePixels(texture, asItIs ? 1 : settings.textureScale, width, height, outline);
    finishUpload(entry, premultiplied, width, height, hash, texture, !asItIs && !outline);
    return entry.name;
}

void GpuRenderer::finishUpload(GpuTexture& entry, const std::vector<std::uint32_t>& premultiplied, int width,
                               int height, std::uint64_t hash, const Texture& texture, bool mipmaps) {
    ProfileScope uploadTiming("texture-upload");
    if (!entry.name) {
        gl::GenTextures(1, &entry.name);
    }
    gl::BindTexture(GL_TEXTURE_2D, entry.name);
    gl::PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE,
                   premultiplied.data());
    // Mipmaps and anisotropic filtering for surfaces seen at grazing angles;
    // a provisional texture (upscaled in a later frame) has its level 0 only.
    gl::TexParameteri(GL_TEXTURE_2D, 0x813d, mipmaps ? 1000 : 0); // GL_TEXTURE_MAX_LEVEL
    if (mipmaps) {
        gl::GenerateMipmap(GL_TEXTURE_2D);
    }
    if (!anisotropyChecked_) {
        gl::TexParameteri(GL_TEXTURE_2D, 0x84fe, 8); // GL_TEXTURE_MAX_ANISOTROPY, where supported
        anisotropy_ = gl::GetError() == GL_NO_ERROR;
        anisotropyChecked_ = true;
        while (gl::GetError() != GL_NO_ERROR) {
        }
    } else if (anisotropy_) {
        gl::TexParameteri(GL_TEXTURE_2D, 0x84fe, 8);
    }
    entry.hash = hash;
    entry.width = texture.width;
    entry.height = texture.height;
    entry.generation = texture.version;
}

void GpuRenderer::dropTextures() {
    for (auto& [key, entry] : textures_) {
        if (entry.name) {
            samplingState_.erase(entry.name);
            gl::DeleteTextures(1, &entry.name);
        }
    }
    textures_.clear();
    upgrades_.clear();
}

void GpuRenderer::prepareTextures(std::span<const GpuBatch> batches, GxTextures& textures,
                                  const GxRenderOptions& options) {
    if (uploadedScale_ != settings.textureScale) {
        dropTextures();
        uploadedScale_ = settings.textureScale;
    }
    // The textures this frame shows for the first time (a new map brings
    // dozens): their upscaling runs in parallel before the uploads.
    if (!(options.displayControl & 1)) {
        return;
    }

    struct Pending {
        std::uint64_t key;
        GpuTexture* entry;
        const Texture* texture;
        std::uint64_t hash;
        std::vector<std::uint32_t> pixels;
        int width = 0, height = 0;
    };

    std::vector<Pending> pending;
    std::uint64_t lastKey = ~0ull;
    for (const auto& batch : batches) {
        for (const auto& triangle : batch.triangles) {
            if (!(triangle.perspective ? batch.perspective : batch.orthographic)) {
                continue;
            }
            if (batch.layer >= 0 && triangle.layer != batch.layer) {
                continue;
            }
            const auto parameters = triangle.material.texture, format = (parameters >> 26) & 7;
            if (!format || (format == 7 && batch.worldScreen >= 0)) {
                continue;
            }
            const std::uint64_t key =
                (std::uint64_t(triangle.material.palette) << 32) | (parameters & 0x3ff0ffffu) |
                (pixelSprite(triangle) ? settings.smoothSprites ? smoothSpriteKey : pixelSpriteKey : 0);
            if (key == lastKey) {
                continue;
            }
            lastKey = key;
            auto& entry = textures_[key];
            const Texture* texture = nullptr;
            try {
                texture = &textures.texture(parameters, triangle.material.palette);
            } catch (const std::exception&) {
                continue;
            }
            if (entry.name && entry.generation == texture->version) {
                continue;
            }
            if (std::any_of(pending.begin(), pending.end(),
                            [&](const Pending& p) { return p.entry == &entry; })) {
                continue;
            }
            const auto hash = hashPixels(texture->pixels);
            if (entry.name && entry.hash == hash && entry.width == texture->width &&
                entry.height == texture->height) {
                entry.generation = texture->version;
                continue;
            }
            pending.push_back({key, &entry, texture, hash});
        }
    }
    // A new map shows dozens of new textures at once: a few are uploaded
    // upscaled, the others as they are, upscaled over the next frames.
    constexpr std::size_t fullPerFrame = 2;
    ProfileScope timing("texture-prepare");
    std::for_each(std::execution::par, pending.begin(), pending.end(), [&](Pending& p) {
        // Characters are small: always uploaded at once (gently upscaled when smoothed).
        const bool outline = (p.key & smoothSpriteKey) != 0;
        const bool full =
            (std::size_t(&p - pending.data()) < fullPerFrame || outline) && !(p.key & pixelSpriteKey);
        p.pixels = texturePixels(*p.texture, full ? settings.textureScale : 1, p.width, p.height, outline);
    });
    for (auto& p : pending) {
        const bool asItIs = (p.key & (pixelSpriteKey | smoothSpriteKey)) != 0;
        const bool provisional =
            !asItIs && std::size_t(&p - pending.data()) >= fullPerFrame && settings.textureScale > 1;
        finishUpload(*p.entry, p.pixels, p.width, p.height, p.hash, *p.texture, !provisional && !asItIs);
        if (provisional) {
            upgrades_.push_back({p.key, *p.texture, p.hash});
        }
    }
}

void GpuRenderer::upgradeTextures() {
    // Textures first uploaded as they are: a few more upscaled each frame.
    constexpr std::size_t perFrame = 4;
    if (upgrades_.empty()) {
        return;
    }
    ProfileScope timing("texture-upgrade");
    const std::size_t count = std::min(perFrame, upgrades_.size());
    std::vector<std::vector<std::uint32_t>> pixels(count);
    std::vector<std::array<int, 2>> sizes(count);
    std::vector<std::size_t> indices(count);
    for (std::size_t i = 0; i < count; ++i) {
        indices[i] = i;
    }
    std::for_each(std::execution::par, indices.begin(), indices.end(), [&](std::size_t i) {
        pixels[i] = texturePixels(upgrades_[i].texture, settings.textureScale, sizes[i][0], sizes[i][1]);
    });
    for (std::size_t i = 0; i < count; ++i) {
        auto& upgrade = upgrades_[i];
        // Unless the texture was replaced or released meanwhile.
        const auto found = textures_.find(upgrade.key);
        if (found != textures_.end() && found->second.hash == upgrade.hash &&
            found->second.generation == upgrade.texture.version) {
            finishUpload(found->second, pixels[i], sizes[i][0], sizes[i][1], upgrade.hash, upgrade.texture,
                         true);
        }
    }
    upgrades_.erase(upgrades_.begin(), upgrades_.begin() + std::ptrdiff_t(count));
}

void GpuRenderer::releaseUnusedTextures() {
    for (auto it = textures_.begin(); it != textures_.end();) {
        // Textures unused for a few seconds are released.
        if (renders_ - it->second.lastUse > 240) {
            samplingState_.erase(it->second.name);
            gl::DeleteTextures(1, &it->second.name);
            it = textures_.erase(it);
        } else {
            ++it;
        }
    }
}
} // namespace pc
