# MatBox — Cardputer ADV

Build target: M5Stack Cardputer ADV (ESP32-S3, 8 MB flash).

GitHub Actions workflow: `.github/workflows/matbox-build.yml`.

The workflow compiles the sketch, creates a merged 8 MB image, and uploads the BIN artifact.


Build source patch: type declarations are in MatBoxTypes.h; loop closure fixed.
