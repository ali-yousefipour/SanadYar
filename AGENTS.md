# Engineering rules
- Preserve original bytes and report provenance; never present indicators as proof or scores as calibrated probabilities.
- Keep processing offline and bounded; do not commit real identity documents, OCR outputs, or model training data.
- Run core and Windows integration tests, validate packaged CLI/OCR and inspect the native GUI before declaring a stable release.
- Update README limitations when adding or modifying engines; distinguish detector availability, synthetic tests and field evaluation.
- For every new or changed user-facing capability, update `docs/USER_GUIDE.md` in the same change: entry points, steps/shortcuts, output, privacy effects and limitations must match the shipped UI. Add or update a verification that catches stale help text where practical.
