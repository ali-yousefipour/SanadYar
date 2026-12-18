# Change log

## Unreleased

- Add `jpeg-exif-metadata` v1.0 for bounded extraction of selected basic EXIF fields from original JPEG APP1 bytes, with explicit privacy, scope and authenticity limits.
- Add synthetic little-/big-endian EXIF fixtures covering selected tags, timestamps, malformed offsets, GPS omission and worker round-trip.
- Feature commit `b795acea72b860ddf193ee9e8914c8761834a897` passed Core 3/3 and Windows CTest 5/5 in Run [#47](https://github.com/ali-yousefipour/SanadYar/actions/runs/50196811460); the final documentation-bearing PR head still needs its own run.

## Stage 03 Preview

- PR #7 added DQT extraction and structured `EngineResult` records; merge commit `b4a411e2de4531470480735fb642958791ca7001` passed Run [#46](https://github.com/ali-yousefipour/SanadYar/actions/runs/50192558266).
- Published [`v0.1.0-preview.b4a411e2de4531470480735fb642958791ca7001`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.b4a411e2de4531470480735fb642958791ca7001); portable ZIP is 23,791,413 bytes with SHA-256 `bde9f1f768cc2e0a4f2be6f6bf44a30b131851aee7140e29121fa5e776bab7b0`.

## 0.1.0 Preview

- Published from main commit `2131405691ab607ae2dcf92de74adbb95d3fb4c4` as `v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4`.
- Includes the Win32 GUI, CLI, runtime DLLs, Persian and English Tesseract data, third-party license files and a SHA-256 manifest.
- This preview does not include the worker changes listed under Unreleased. It is an engineering preview, not a validated forensic or stable release.

## Stage 02 Preview

- Main commit `16e5f95bd03b0f34a12e1962baba05ec961de4cd` added the worker and initial SIFT/RANSAC copy-move screening. The latest docs-bearing Stage 02 preview is `v0.1.0-preview.54d97689f5c0672655c4f6e0895ad2f1aa55d106`.
