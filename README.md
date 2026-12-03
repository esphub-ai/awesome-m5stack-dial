# awesome-m5stack-dial

EspHub projects and firmware examples for **M5Stack Dial** (`m5stack/dial`).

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
