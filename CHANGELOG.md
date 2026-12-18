# Change log

## PDF forensic audit — CI verified; Preview only (2026-12-18)

- Added bounded PDF `startxref`/`/Prev` revision-chain enumeration and numeric `/ByteRange` checks for reachable AcroForm signatures, preserving source-byte offsets and the original input hash.
- Added Persian engine names and explanations. Reports explicitly state that ordinary saves can create revisions and that numeric range checks do not validate `/Contents`, CMS signatures, certificates or trust.
- Synthetic fixtures cover a second incremental revision, an in-bounds range with uncovered bytes, negative `/Prev` and negative `/ByteRange`; they are parser checks, not field validation.
- [CI Run #89](https://github.com/ali-yousefipour/SanadYar/actions/runs/50309713947) passed on `459aaadc0e02c3beae06be1fba47394f8eef26dd`: Core CTest 4/4, Windows CTest 7/7, Release build, packaged CLI/OCR/report checks and native-window lifecycle. The portable ZIP checksum was checked by CI; English OCR read `TEST`, the Unicode-path fixture exercised Persian OCR and the report SHA-256, and the synthetic EXIF report retained source offsets.
- Run #89 artifact `17232512524` has GitHub digest `sha256:b2e9d9432f54b7ebead30093d4ba713233639240cddc295ff20fd19e9a0297e8`. The CI window check starts and closes the GUI; it does not select a file or save a report through the GUI. That interactive check remains incomplete, so this PR remains a Preview and is not a stable release.
- Research review: DocTamper and TruFor model benchmarks do not justify assuming transfer to Iranian scans; recent AIForge-Doc and EviForensics preprints reinforce out-of-distribution evaluation and evidence-grounded explanations. No model or dataset was imported.

## Stage 08 Preview — Persian forensic review workspace (2026-12-18)

- Reworked the native Win32 window into a right-to-left review workspace with a document preview, page selector, technical-finding list, Persian per-finding explanation/limitation, and a distinct selected-region outline.
- Added per-monitor DPI handling, `Ctrl+O`/`Ctrl+S`/`Esc` shortcuts, Persian progress and error text, and a one-page preview buffer to avoid rebuilding the display bitmap on every repaint.
- Reworked HTML reports to explain each image region in Persian while keeping stable engine IDs, raw values, settings, and evidence available for technical review.
- Added Persian presentation checks and a packaged CLI report assertion. Runs #69 through #72 passed the Core (4/4) and Windows (7/7) CTest suites, Release build, packaged CLI/OCR checks, and native-window lifecycle check.
- A local screenshot exposed truncated toolbar/overlay labels at the default window size; the follow-up widens those controls. Interactive synthetic-image selection and report-save verification remain pending.
- Pinned checkout v7.0.1, cache v6.1.0, upload-artifact v7.0.2, and download-artifact v8.0.2 to their full commit SHAs; each selected release declares the Node.js 24 runtime.
- Replaced deprecated C++20 `filesystem::u8path` calls with explicit UTF-8 path construction and made two `uint8_t` synthetic-fixture conversions explicit; run #72 no longer showed those warnings.
- This change does not alter detector algorithms or establish improved field accuracy. The native UI still lacks zoom/pan, side-by-side comparison, and independent Narrator/high-contrast verification.

## Stage 03 Preview — experimental JPEG DCT periodicity (2026-12-18)

- Added `jpeg-dct-histogram-periodicity` v1.0, a bounded raw periodicity statistic over selected quantized AC coefficient histograms read from original JPEG bytes. It is not a double-JPEG classifier or calibrated score.
- Moved the libjpeg error/`longjmp` reader into a C translation unit and spread the 150,000-block sampling cap uniformly over the component grid.
- Added synthetic histogram controls and JPEG coefficient-reader fixtures, including an oversized-dimension guard before coefficient arrays are read.
- Preserved the vcpkg binary cache across dependency-manifest changes by restoring only the same toolchain revision's cache prefix; vcpkg still verifies each package ABI before reuse.
- PR #12 was squash-merged as `b1e30a9db1350a654c4ca5c8c577be502d721694`; main [Run #64](https://github.com/ali-yousefipour/SanadYar/actions/runs/50217166600) passed Core 3/3, Windows CTest 6/6, portable CLI/OCR, and GUI lifecycle.
- Published [`v0.1.0-preview.b1e30a9db1350a654c4ca5c8c577be502d721694`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.b1e30a9db1350a654c4ca5c8c577be502d721694). The ZIP is 23,806,731 bytes with SHA-256 `a1a3a2721ef29dc2a459b7a34b997be9962647f4918e97463f3ca933032fb3ab`; the downloaded file matched GitHub's asset digest and `SHA256SUMS.txt`.
- The released CLI processed a synthetic JPEG under a Persian Unicode path and recorded the DCT engine plus the exact input SHA-256. Synthetic checks do not establish field accuracy; this is a Preview, not a stable release.

## Stage 03 Preview — EXIF byte provenance

- Added zero-based source byte offsets for selected EXIF entries and their values, resolved against the original JPEG bytes and recorded alongside the input SHA-256.
- Added little- and big-endian fixture assertions for absolute offsets of an out-of-line ASCII tag and an inline numeric tag.

## Stage 03 Preview

- PR #7 added DQT extraction and structured `EngineResult` records; merge commit `b4a411e2de4531470480735fb642958791ca7001` passed Run [#46](https://github.com/ali-yousefipour/SanadYar/actions/runs/50192558266).
- Published [`v0.1.0-preview.b4a411e2de4531470480735fb642958791ca7001`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.b4a411e2de4531470480735fb642958791ca7001); portable ZIP is 23,791,413 bytes with SHA-256 `bde9f1f768cc2e0a4f2be6f6bf44a30b131851aee7140e29121fa5e776bab7b0`.
- PR #8 added bounded `jpeg-exif-metadata` v1.0. Merge commit `8dba27cc312db0dcac9ffa83db0e8296728620f2` passed main Run [#49](https://github.com/ali-yousefipour/SanadYar/actions/runs/50197917665), including Core 3/3, Windows 5/5 and release.
- Published [`v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2); portable ZIP is 23,797,969 bytes with SHA-256 `7cce659fe6507f464bc6057cdb065890959c8570fcfc7059a4913291f4877e1d`.
- The downloaded ZIP matched both `SHA256SUMS.txt` and GitHub's asset digest. Running the released CLI on a synthetic EXIF JPEG in a Persian Unicode path reported `jpeg-exif-metadata v1.0`, `Make=Test`, and the input SHA-256.

## 0.1.0 Preview

- Published from main commit `2131405691ab607ae2dcf92de74adbb95d3fb4c4` as `v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4`.
- Includes the Win32 GUI, CLI, runtime DLLs, Persian and English Tesseract data, third-party license files and a SHA-256 manifest.
- This preview does not include the worker changes introduced in Stage 02. It is an engineering preview, not a validated forensic or stable release.

## Stage 02 Preview

- Main commit `16e5f95bd03b0f34a12e1962baba05ec961de4cd` added the worker and initial SIFT/RANSAC copy-move screening. The latest docs-bearing Stage 02 preview is `v0.1.0-preview.54d97689f5c0672655c4f6e0895ad2f1aa55d106`.
