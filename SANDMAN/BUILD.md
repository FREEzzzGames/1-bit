# SANDMAN build

The GitHub Actions workflow reconstructs the v4 source archive from the four base64 segments, runs the native physics test, compiles for M5Stack Cardputer ADV (ESP32-S3, 8 MB), and publishes the firmware binaries as a workflow artifact.

Workflow: `.github/workflows/sandman-build.yml`.
