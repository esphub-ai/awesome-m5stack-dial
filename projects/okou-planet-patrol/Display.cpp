// SPDX-License-Identifier: MIT
#include "Display.h"
#include "Game.h"

namespace {
lgfx::LGFXBase* canvas;
}

void setGameDisplay(lgfx::LGFXBase& display) { canvas = &display; }

void displayClear(unsigned color) { canvas->fillScreen(color); }

void displayLine(int x0, int y0, int x1, int y1, unsigned color) {
    if (y0 == y1 && x0 <= x1) {
        canvas->drawFastHLine(x0, y0, x1 - x0 + 1, color);
    } else {
        canvas->drawLine(x0, y0, x1, y1, color);
    }
}

void displayDisc(int x, int y, int radius, unsigned color) {
    canvas->fillCircle(x, y, radius, color);
}

void displayRing(int x, int y, int radius, unsigned color) {
    canvas->drawCircle(x, y, radius, color);
}

void displayTriangle(int x0, int y0, int x1, int y1, int x2, int y2, unsigned color) {
    canvas->fillTriangle(x0, y0, x1, y1, x2, y2, color);
}
