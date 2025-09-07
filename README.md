# KRAT Heiturpottur — Clean Build
Version **v1.9.8** (2025-08-25)

Clean, compile-ready PlatformIO project for ESP32-S3:
- Web UI with Settings tab
- Setpoint dial (− → +) in KRAT blue; ± buttons orange
- APIs: /api/state, /api/setpoint, /api/mode, /api/valve, /api/cfg
- Static file serving with LittleFS + 404 fallback
- PNG logo with SVG fallback

## Flash order
1) Upload **Filesystem Image** (LittleFS)
2) Upload **firmware**
