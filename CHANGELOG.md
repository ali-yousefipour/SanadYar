# Change log

## Unreleased

- Add `jpeg-quantization-tables` v1.0 to extract DQT values and JPEG component table selectors from original bytes, with bounded parsing and explicit scope/limitations in reports.
- Add a versioned `EngineResult` record and worker protocol v2 serialization/validation for engine status, evidence, optional region/signal, settings, limitations and elapsed time.
- Add synthetic JPEG checks for table extraction and malformed zero-quantization rejection, plus worker round-trip and invalid-result checks. Windows CI is pending.

## 0.1.0 Preview

- Published from main commit `2131405691ab607ae2dcf92de74adbb95d3fb4c4` as `v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4`.
- Includes the Win32 GUI, CLI, runtime DLLs, Persian and English Tesseract data, third-party license files and a SHA-256 manifest.
- This preview does not include the worker changes listed under Unreleased. It is an engineering preview, not a validated forensic or stable release.
