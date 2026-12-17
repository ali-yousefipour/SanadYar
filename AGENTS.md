# Engineering rules
- Preserve original bytes and report provenance; never present indicators as proof or scores as calibrated probabilities.
- Keep processing offline and bounded; do not commit real identity documents, OCR outputs, or model training data.
- Run core and Windows integration tests, validate packaged CLI/OCR and inspect the native GUI before declaring a stable release.
- Update README limitations when adding or modifying engines; distinguish detector availability, synthetic tests and field evaluation.
