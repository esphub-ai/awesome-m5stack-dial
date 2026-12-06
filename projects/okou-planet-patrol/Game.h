// SPDX-License-Identifier: MIT
#pragma once

// One fixed 10 ms step. The caller owns the clock, input and display.
extern "C" {
void gameInit(unsigned seed);
void gameTick();
void gameTurn(float degrees);
void gameAim(float degrees);
void gamePress();
void gameDraw();

void displayClear(unsigned color);
void displayLine(int x0, int y0, int x1, int y1, unsigned color);
void displayDisc(int x, int y, int radius, unsigned color);
void displayRing(int x, int y, int radius, unsigned color);
void displayTriangle(int x0, int y0, int x1, int y1, int x2, int y2, unsigned color);
}
