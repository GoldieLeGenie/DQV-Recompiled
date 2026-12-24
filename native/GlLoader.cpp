#include "GlLoader.hpp"
#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>

namespace pc::gl {
#define DQV_GL11_DEFINE(name, symbol) decltype(&::symbol) name = nullptr;
#define DQV_GL_DEFINE(name, type, symbol) type name = nullptr;
DQV_GL11_FUNCTIONS(DQV_GL11_DEFINE)
DQV_GL_FUNCTIONS(DQV_GL_DEFINE)
#undef DQV_GL11_DEFINE
#undef DQV_GL_DEFINE

void load() {
    auto resolve = [](const char* symbol) {
        auto* function = SDL_GL_GetProcAddress(symbol);
        if (!function) {
            throw std::runtime_error(std::string("OpenGL function unavailable: ") + symbol);
        }
        return function;
    };
#define DQV_GL11_LOAD(name, symbol) name = reinterpret_cast<decltype(name)>(resolve(#symbol));
#define DQV_GL_LOAD(name, type, symbol) name = reinterpret_cast<type>(resolve(#symbol));
    DQV_GL11_FUNCTIONS(DQV_GL11_LOAD)
    DQV_GL_FUNCTIONS(DQV_GL_LOAD)
#undef DQV_GL11_LOAD
#undef DQV_GL_LOAD
}
} // namespace pc::gl
