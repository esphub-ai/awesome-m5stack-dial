# awesome-m5stack-dial

EspHub projects and firmware examples for **M5Stack Dial** (`m5stack/dial`).

## On EspHub

[EspHub](https://esphub.ai) gives coding agents such as Claude Code, Codex, and Cursor MCP tools to build, wirelessly OTA-flash, roll back, and remotely access ESP32 boards. The projects in this repository are published to the EspHub catalog and can be installed over the air.

- **Board pages:** [M5Stack Dial](https://esphub.ai/boards/m5stack/dial)
- **Project pages:** [Dial Factory Demo](https://esphub.ai/projects/dial-factory-demo)
- **Compare:** [ESP32-S3 boards with display](https://esphub.ai/boards/best/esp32-s3-display)
- **Browse:** [All M5Stack boards](https://esphub.ai/boards/m5stack) · [All ESP32 boards](https://esphub.ai/boards) · [All projects](https://esphub.ai/projects)

## Supported Boards

| Board ID | Model | SoC | Flash | `m5_board_id` |
|---|---|---|---|---|
| `m5stack/dial` | M5Stack Dial | `esp32s3` | 8 MB (Quad) | `12` |

## Projects

| Slug | Name | Boards | EspHub Project ID |
|---|---|---|---|
| `factory-demo` | Dial Factory Demo | `m5stack/dial` | `55e65265-d83e-43ed-a248-a414beff6c22` |
| `okou-planet-patrol` | [Okou Planet Patrol](projects/okou-planet-patrol/README.md) | `m5stack/dial` | `860f6db6-f318-485d-9341-775f6f556c94` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```

## Return to EspHub Bootloader

For an in-app **Return to EspHub Bootloader** action, include `eh_agent.h` and call `eh_enter_bootloader()` after `eh_agent_start()` succeeds. The device restarts on success. If the call returns an error, report it in the application.
