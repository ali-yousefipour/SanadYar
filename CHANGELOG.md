# Change log

## Unreleased on `feat/stage02-hardening-20261218`

- Add a Windows worker process for GUI and CLI analysis, bounded framed IPC, progress forwarding, cancellation by Job Object termination, and hard Job Object memory, CPU and time limits. Windows build and integration verification are pending for this change.
- Add protocol round-trip and malformed-frame tests, plus a Windows integration check for the worker and cancellation.
- Add the worker executable to the portable package requirement.
- Add an initial SIFT/mutual-match/affine-RANSAC copy-move engine with source/target regions and synthetic transformed-copy, unrelated-noise and repeated-pattern tests. Windows CI and localization checks are pending.

## 0.1.0 Preview

- Published from main commit `2131405691ab607ae2dcf92de74adbb95d3fb4c4` as `v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4`.
- Includes the Win32 GUI, CLI, runtime DLLs, Persian and English Tesseract data, third-party license files and a SHA-256 manifest.
- This preview does not include the worker changes listed under Unreleased. It is an engineering preview, not a validated forensic or stable release.
