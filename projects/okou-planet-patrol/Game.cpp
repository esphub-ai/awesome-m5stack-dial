// SPDX-License-Identifier: MIT
#include "Game.h"
#include "Glyphs.h"

#if defined(__wasm__)
extern "C" float gameSin(float radians);
extern "C" float gameCos(float radians);
#else
#include <math.h>
static float gameSin(float radians) { return sinf(radians); }
static float gameCos(float radians) { return cosf(radians); }
#endif

namespace {

constexpr int center = 120;
constexpr float radiansPerDegree = 0.01745329252f;
constexpr float baseRadius = 28.0f;
constexpr float hullRadius = 108.0f;
constexpr float muzzleRadius = hullRadius;
constexpr float weakRadius = 37.0f;
constexpr int maxEnemies = 6;
constexpr unsigned space = 0x0a1222;
constexpr unsigned trace = 0x1e394a;
constexpr unsigned white = 0xf3f8f1;
constexpr unsigned cyan = 0x84ead5;
constexpr unsigned pink = 0xff7897;
constexpr unsigned gold = 0xffd28a;

enum class Phase { Ready, Wave, Exposed, Rest, Won, Lost };

struct Point {
    int x;
    int y;
};

struct Enemy {
    float angle;
    float radius;
    float pace;
    float turn;
    bool active;
};

struct Effect {
    float angle;
    float radius;
    int ticks;
    unsigned color;
};

struct Shot {
    float angle;
    float endRadius;
    int ticks;
    unsigned color;
};

struct Session {
    Phase phase;
    unsigned random;
    unsigned ticks;
    int phaseTicks;
    int shields;
    int core;
    int wave;
    int spawned;
    int waveSize;
    int nextSpawn;
    int exposureTicks;
    int shieldFlash;
    float incomingAngle;
    float roundAim;
    float aim;
    float weakAngle;
    float weakTurn;
    Enemy enemies[maxEnemies];
    Shot shot;
    Effect hit;
};

Session session;

int minInt(int a, int b) { return a < b ? a : b; }

float wrap(float angle) {
    while (angle < 0.0f) angle += 360.0f;
    while (angle >= 360.0f) angle -= 360.0f;
    return angle;
}

float angleDistance(float a, float b) {
    const float delta = a >= b ? a - b : b - a;
    return delta > 180.0f ? 360.0f - delta : delta;
}

unsigned randomBelow(unsigned limit) {
    unsigned value = session.random;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    session.random = value;
    return value % limit;
}

void enter(Phase phase) {
    session.phase = phase;
    session.phaseTicks = 0;
}

void wave() {
    ++session.wave;
    session.spawned = 0;
    session.waveSize = minInt(maxEnemies, session.wave + 2);
    session.nextSpawn = session.wave == 1 ? 36 : 14;
    enter(Phase::Wave);
}

void start() {
    for (Enemy& enemy : session.enemies) enemy.active = false;
    session.shields = 3;
    session.core = 3;
    session.wave = 0;
    session.shieldFlash = 0;
    session.shot.ticks = 0;
    session.hit.ticks = 0;
    session.roundAim = session.aim;
    wave();
}

void spawnEnemy() {
    static constexpr float firstAngles[] = {32.0f, -52.0f, 114.0f};
    const int number = session.spawned++;
    const bool first = session.wave == 1;
    const bool spiral = !first && number % 2 == 1;
    const float heading = first
        ? session.roundAim + firstAngles[number]
        : session.roundAim + 132.0f * number + randomBelow(63);
    const float pace = first ? 0.245f + number * 0.017f
        : 0.245f + 0.023f * minInt(session.wave, 6) + randomBelow(8) * 0.006f;
    const float turn = spiral ? (randomBelow(2) == 0 ? 1.0f : -1.0f) *
            (0.185f + 0.02f * minInt(session.wave, 7)) : 0.0f;

    for (Enemy& enemy : session.enemies) {
        if (!enemy.active) {
            enemy = {wrap(heading), baseRadius, pace, turn, true};
            break;
        }
    }
    session.nextSpawn = first ? 108 : 105 - 5 * minInt(session.wave, 7);
}

void exposeCore() {
    const bool clockwise = randomBelow(2) == 0;
    const float direction = clockwise ? 1.0f : -1.0f;
    session.weakAngle = wrap(session.aim + direction * (34.0f + randomBelow(19)));
    session.weakTurn = direction * (0.247f + 0.022f * minInt(session.wave, 7));
    session.exposureTicks = 355 - 15 * minInt(session.wave, 7);
    enter(Phase::Exposed);
}

void waveTick() {
    if (session.spawned < session.waveSize && --session.nextSpawn <= 0) {
        spawnEnemy();
    }
    bool stillFlying = false;
    for (Enemy& enemy : session.enemies) {
        if (!enemy.active) continue;
        enemy.radius += enemy.pace;
        enemy.angle = wrap(enemy.angle + enemy.turn);
        if (enemy.radius >= hullRadius) {
            enemy.active = false;
            session.incomingAngle = enemy.angle;
            session.shieldFlash = 25;
            if (--session.shields == 0) {
                enter(Phase::Lost);
                return;
            }
        } else {
            stillFlying = true;
        }
    }

    if (session.spawned == session.waveSize && !stillFlying) exposeCore();
}

Enemy* aimedEnemy() {
    Enemy* closest = nullptr;
    for (Enemy& enemy : session.enemies) {
        if (!enemy.active) continue;
        const float arc = angleDistance(session.aim, enemy.angle) * radiansPerDegree;
        if (arc * enemy.radius <= 9.3f &&
            (closest == nullptr || enemy.radius > closest->radius)) {
            closest = &enemy;
        }
    }
    return closest;
}

bool aimingAtWeakPoint() {
    return session.phase == Phase::Exposed &&
           angleDistance(session.aim, session.weakAngle) <= 11.5f;
}

Point polar(float angle, float radius, float tangent = 0.0f) {
    const float radians = angle * radiansPerDegree;
    const float horizontal = gameSin(radians);
    const float vertical = gameCos(radians);
    return {
        static_cast<int>(center + horizontal * radius + vertical * tangent + 0.5f),
        static_cast<int>(center - vertical * radius + horizontal * tangent + 0.5f),
    };
}

void line(Point a, Point b, unsigned color) {
    displayLine(a.x, a.y, b.x, b.y, color);
}

void disc(Point p, int radius, unsigned color) {
    displayDisc(p.x, p.y, radius, color);
}

void ring(Point p, int radius, unsigned color) {
    displayRing(p.x, p.y, radius, color);
}

void triangle(Point a, Point b, Point c, unsigned color) {
    displayTriangle(a.x, a.y, b.x, b.y, c.x, c.y, color);
}

void arc(float radius, float start, float end, unsigned color) {
    Point previous = polar(start, radius);
    for (float angle = start + 4.5f; angle < end; angle += 4.5f) {
        const Point next = polar(angle, radius);
        line(previous, next, color);
        previous = next;
    }
    line(previous, polar(end, radius), color);
}

void spark(Point p, int size, unsigned color) {
    line({p.x - size, p.y}, {p.x + size, p.y}, color);
    line({p.x, p.y - size}, {p.x, p.y + size}, color);
}

void label(const Label& text, int y, unsigned color) {
    const int origin = center - text.width / 2;
    const int stride = (text.width + 7) / 8;
    for (int row = 0; row < text.height; ++row) {
        int spanStart = -1;
        for (int col = 0; col < text.width; ++col) {
            const bool lit = text.bits[row * stride + col / 8] & (0x80 >> (col % 8));
            if (lit && spanStart < 0) spanStart = col;
            if (!lit && spanStart >= 0) {
                line({origin + spanStart, y + row}, {origin + col - 1, y + row}, color);
                spanStart = -1;
            }
        }
        if (spanStart >= 0) {
            line({origin + spanStart, y + row},
                 {origin + text.width - 1, y + row}, color);
        }
    }
}

void sky() {
    constexpr Point starPoints[] = {
        {119, 28}, {105, 46}, {61, 50}, {77, 60}, {163, 60}, {143, 42},
        {189, 68}, {169, 83}, {48, 80}, {88, 86}, {29, 116}, {66, 107},
        {53, 127}, {203, 105}, {186, 120}, {211, 133}, {76, 137}, {157, 141},
        {43, 150}, {199, 153}, {175, 164}, {62, 179}, {88, 187}, {155, 191},
        {134, 212}, {123, 187}, {74, 166}, {181, 187}, {136, 163}, {105, 208},
        {130, 58}, {57, 111}, {171, 121}, {106, 65}, {100, 169}, {146, 73},
        {94, 113}, {152, 127}, {101, 130}, {158, 107},
    };
    displayClear(space);
    disc({center, center}, 86, 0x0e182a);
    disc({center, center}, 57, 0x141d32);
    ring({center, center}, 86, 0x162538);
    ring({center, center}, 57, 0x20283d);
    for (unsigned i = 0; i < sizeof(starPoints) / sizeof(starPoints[0]); ++i) {
        const Point p = starPoints[i];
        const bool brighter = (i + session.ticks / 35) % 7 == 0;
        if (i % 13 == 0) {
            spark(p, 2, brighter ? 0x6f8999 : 0x375168);
        } else {
            line(p, p, brighter ? 0x6f8999 : 0x43566a);
        }
    }
}

void hull() {
    ring({center, center}, 114, 0x1b374a);
    ring({center, center}, 105, 0x162d42);
    for (int i = 0; i < 3; ++i) {
        const float start = 3.0f + i * 120.0f;
        const float end = start + 114.0f;
        const bool up = i < session.shields;
        arc(110.0f, start, end, up ? 0x247d7f : 0x42263c);
        arc(109.0f, start, end, up ? 0x74cabb : 0x613549);
    }
    for (int i = 0; i < 12; ++i) {
        const float angle = 30.0f * i;
        line(polar(angle, i % 3 == 0 ? 99.0f : 102.0f), polar(angle, 104.0f),
             i % 3 == 0 ? 0x5a7f91 : 0x335469);
    }
    if (session.shieldFlash > 0) {
        const float spread = 6.0f + (25 - session.shieldFlash) * 0.9f;
        arc(109.0f, session.incomingAngle - spread, session.incomingAngle + spread, pink);
        arc(111.0f, session.incomingAngle - spread, session.incomingAngle + spread, 0xaf4765);
    }
}

void reactor() {
    const bool exposed = session.phase == Phase::Exposed;
    const bool finished = session.phase == Phase::Won;
    const unsigned outline = exposed ? 0xae7254 : 0x6b587f;
    const unsigned face = exposed ? 0x42273b : 0x32264c;
    const unsigned bezel = exposed ? 0xffbc80 : 0xba92cb;
    const unsigned glint = exposed ? gold : 0xeeb6d3;
    const float shift = static_cast<float>(session.ticks % 720) * 0.5f;

    if (finished) {
        disc({center, center}, 39, 0x193140);
        ring({center, center}, 33, 0x3b6a71);
        ring({center, center}, 24, 0x7ea5a4);
        spark({center, center}, 12, cyan);
        return;
    }

    for (int corner = 0; corner < 8; ++corner) {
        const float angle = 22.5f + 45.0f * corner;
        const Point a = polar(angle, 24.0f);
        const Point b = polar(angle + 45.0f, 24.0f);
        triangle({center, center}, a, b, face);
        line(a, b, outline);
    }
    ring({center, center}, 30, 0x3b304c);
    for (int i = 0; i < 4; ++i) {
        const float angle = shift + i * 90.0f;
        arc(30.0f, angle, angle + 22.0f, bezel);
    }

    for (int eye = -1; eye <= 1; eye += 2) {
        const int x = center + eye * 7;
        line({x - 2, center - 6 + eye * 2}, {x + 2, center - 6 - eye * 2}, glint);
        line({x - 2, center - 5 + eye * 2}, {x + 2, center - 5 - eye * 2}, glint);
    }
    for (int i = 0; i < 3; ++i) {
        const Point p{center - 6 + i * 6, center + 8};
        disc(p, 1, i < session.core ? glint : 0x70536e);
    }
    if (exposed) {
        const Point target = polar(session.weakAngle, weakRadius);
        const bool aligned = aimingAtWeakPoint();
        arc(weakRadius, session.weakAngle - 15.0f, session.weakAngle + 15.0f, 0xe09b60);
        ring(target, aligned ? 7 : 6, aligned ? white : gold);
        disc(target, 3, aligned ? white : gold);
    }
}

void drawEnemies() {
    for (const Enemy& enemy : session.enemies) {
        if (!enemy.active) continue;
        const bool spiral = enemy.turn != 0.0f;
        const bool nearHull = enemy.radius >= 84.0f;
        const bool blink = nearHull && session.ticks / 11 % 2 == 0;
        const unsigned color = blink ? white : spiral ? gold : pink;
        const unsigned dark = spiral ? 0x995b4b : 0x953b62;
        const float a = enemy.angle;
        const float r = enemy.radius;
        const Point nose = polar(a, r + 5.0f);
        const Point left = polar(a, r - 1.0f, -4.5f);
        const Point right = polar(a, r - 1.0f, 4.5f);
        const Point tail = polar(a, r - 5.0f);
        line(polar(a - enemy.turn * 16.0f, r - 12.0f), tail, dark);
        triangle(nose, left, right, color);
        triangle(tail, left, right, dark);
        if (spiral) {
            line(left, polar(a - 4.0f, r - 7.0f), color);
            line(right, polar(a + 4.0f, r - 7.0f), color);
        }
        line(polar(a, r), polar(a, r), space);
    }
}

void aimGuide() {
    const float angle = session.aim;
    const bool aligned = aimingAtWeakPoint() || aimedEnemy() != nullptr;
    const unsigned guide = aligned ? 0x43867e : trace;
    const float end = session.phase == Phase::Exposed ? weakRadius + 6.0f : 34.0f;
    for (float r = muzzleRadius - 11.0f; r > end; r -= 7.0f) {
        line(polar(angle, r), polar(angle, r - 3.0f), guide);
    }
    arc(102.0f, angle - 6.0f, angle + 6.0f, aligned ? white : cyan);
}

void cannon() {
    const float angle = session.aim;
    const Point nose = polar(angle, muzzleRadius);
    const Point left = polar(angle, 114.0f, -5.0f);
    const Point right = polar(angle, 114.0f, 5.0f);
    const Point bezel = polar(angle, 117.0f);
    triangle(nose, left, right, cyan);
    triangle(bezel, left, right, 0x459787);
    line(nose, polar(angle, 113.0f), white);
}

void effects() {
    const Shot& shot = session.shot;
    if (shot.ticks > 0) {
        line(polar(shot.angle, muzzleRadius), polar(shot.angle, shot.endRadius),
             shot.ticks > 4 ? shot.color : 0x4c9088);
    }

    const Effect& hit = session.hit;
    if (hit.ticks > 0) {
        const int size = 3 + (20 - hit.ticks) / 4;
        const Point p = polar(hit.angle, hit.radius);
        spark(p, size, hit.color);
        ring(p, size + 3, hit.ticks > 12 ? white : hit.color);
    }
}

}  // namespace

extern "C" void gameInit(unsigned seed) {
    session.phase = Phase::Ready;
    session.random = seed == 0 ? 0xdf973bed : seed;
    session.ticks = 0;
    session.phaseTicks = 0;
    session.shields = 3;
    session.core = 3;
    session.shieldFlash = 0;
    session.shot.ticks = 0;
    session.hit.ticks = 0;
    for (Enemy& enemy : session.enemies) enemy.active = false;
    session.aim = 0.0f;
}

extern "C" void gameTick() {
    ++session.ticks;
    // The end screen only needs to measure a short restart delay.
    if (session.phaseTicks < 10000) ++session.phaseTicks;
    if (session.shot.ticks > 0) --session.shot.ticks;
    if (session.hit.ticks > 0) --session.hit.ticks;
    if (session.shieldFlash > 0) --session.shieldFlash;

    switch (session.phase) {
        case Phase::Wave:
            waveTick();
            break;
        case Phase::Exposed:
            session.weakAngle = wrap(session.weakAngle + session.weakTurn);
            if (session.phaseTicks >= session.exposureTicks) enter(Phase::Rest);
            break;
        case Phase::Rest:
            if (session.phaseTicks >= 55) wave();
            break;
        case Phase::Ready:
        case Phase::Won:
        case Phase::Lost:
            break;
    }
}

extern "C" void gameTurn(float degrees) {
    session.aim = wrap(session.aim + degrees);
}

extern "C" void gameAim(float degrees) {
    session.aim = wrap(degrees);
}

extern "C" void gamePress() {
    if (session.phase == Phase::Ready ||
        ((session.phase == Phase::Won || session.phase == Phase::Lost) &&
         session.phaseTicks >= 55)) {
        start();
        return;
    }
    if (session.phase == Phase::Won || session.phase == Phase::Lost) return;

    session.shot = {session.aim, baseRadius - 4.0f, 10, cyan};
    if (session.phase == Phase::Wave) {
        Enemy* const enemy = aimedEnemy();
        if (enemy != nullptr) {
            enemy->active = false;
            session.shot.endRadius = enemy->radius;
            session.hit = {enemy->angle, enemy->radius, 20,
                           enemy->turn == 0.0f ? pink : gold};
        }
    } else if (aimingAtWeakPoint()) {
        --session.core;
        session.shot.endRadius = weakRadius;
        session.shot.color = white;
        session.hit = {session.weakAngle, weakRadius, 20, gold};
        enter(session.core == 0 ? Phase::Won : Phase::Rest);
    }
}

extern "C" void gameDraw() {
    sky();
    hull();
    reactor();
    switch (session.phase) {
        case Phase::Ready:
            cannon();
            label(labels::title, 162, white);
            label(labels::startPrompt, 193, cyan);
            break;
        case Phase::Won:
            effects();
            label(labels::wonLabel, 162, white);
            label(labels::againPrompt, 193, cyan);
            break;
        case Phase::Lost:
            effects();
            label(labels::lostLabel, 162, white);
            label(labels::againPrompt, 193, pink);
            break;
        case Phase::Wave:
        case Phase::Exposed:
        case Phase::Rest:
            aimGuide();
            drawEnemies();
            effects();
            cannon();
            break;
    }
}
