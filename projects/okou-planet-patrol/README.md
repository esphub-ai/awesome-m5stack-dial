# Okou Planet Patrol

A rotary arcade game for the M5Stack Dial. Use the full 240 × 240 round screen to defend an outer shield from a base that launches enemies outward.

## Play

1. Press the front button to start. Turn the dial to move the cannon, then press to fire.
2. Shoot blinking enemies first. An enemy that reaches the rim costs one shield segment. Losing all three ends the round.
3. Between waves, aim at the rotating gold weak point. It turns white when aligned. Hit it three times to win.

## Simulated screens

| Title screen | Incoming wave | Rotating weak point |
| --- | --- | --- |
| ![Title screen](images/cover.png) | ![The cannon aiming at the first enemy wave](images/wave.png) | ![The exposed gold weak point](images/weak-point.png) |

The Linux host preview runs the game's C++ state and shared drawing adapter through a 240 × 240 RGB565 M5GFX sprite. It masks the corners to match the round panel and scales pixels 2× for the PNGs.

```bash
projects/okou-planet-patrol/preview/render.sh /path/to/M5GFX-0.3.0/src
```

## Build

Run from the repository root with the same ESP-IDF environment as CI.

```bash
python3 scripts/build.py --project okou-planet-patrol --out dist
```

Install `dist/okou-planet-patrol/m5stack_dial/app.bin` through EspHub App OTA. IDF's generic `app-flash` can target a Launcher partition on these devices.

The firmware uses the EspHub SDK for Wi-Fi and wireless update support when provisioned. The controls, game loop, and display run locally.

## Licensing

The game and integration code follow the repository's MIT license. The generated title and message bitmaps use Noto Sans CJK SC Bold under the [SIL Open Font License](licenses/Noto-Sans-CJK-OFL.txt).
