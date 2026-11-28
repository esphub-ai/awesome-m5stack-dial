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

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```
