// SPDX-License-Identifier: MIT
#include <lgfx/v1/LGFX_Sprite.hpp>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "../Display.h"
#include "../Game.h"

namespace {
constexpr int size = 240;
constexpr int scale = 2;

void tick(int count) {
    for (int i = 0; i < count; ++i) gameTick();
}

void frame(lgfx::LGFX_Sprite& display, const std::string& path) {
    gameDraw();
    lgfx::LGFX_Sprite output;
    output.setColorDepth(24);
    if (!output.createSprite(size * scale, size * scale)) std::abort();
    output.fillScreen(0x090f1au);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const int dx = 2 * x + 1 - size;
            const int dy = 2 * y + 1 - size;
            if (dx * dx + dy * dy > size * size) continue;
            const auto rgb = display.readPixelRGB(x, y);
            output.fillRect(x * scale, y * scale, scale, scale,
                            lgfx::color888(rgb.R8(), rgb.G8(), rgb.B8()));
        }
    }
    std::size_t length = 0;
    void* png = output.createPng(&length, 0, 0, output.width(), output.height());
    if (!png) std::abort();
    FILE* file = std::fopen(path.c_str(), "wb");
    if (!file || std::fwrite(png, 1, length, file) != length || std::fclose(file)) {
        std::abort();
    }
    std::free(png);
}
}

int main(int argc, char** argv) {
    const std::string out = argc > 1 ? argv[1] : ".";
    lgfx::LGFX_Sprite display;
    display.setColorDepth(16);
    if (!display.createSprite(size, size)) return 1;
    setGameDisplay(display);

    gameInit(27);
    tick(60);
    frame(display, out + "/cover.png");

    gamePress();
    tick(272);
    gameAim(32);
    frame(display, out + "/wave.png");

    gameInit(27);
    gamePress();
    tick(36);
    gameAim(32);
    gamePress();
    tick(108);
    gameAim(308);
    gamePress();
    tick(108);
    gameAim(114);
    gamePress();
    tick(28);
    frame(display, out + "/weak-point.png");
}
