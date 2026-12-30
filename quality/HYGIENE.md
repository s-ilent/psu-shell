# Repository hygiene gate

Run from a checkout:

    python3 quality/test_repo_hygiene.py
    python3 quality/repo_hygiene.py --duplicates

The check reads tracked Git paths and current Markdown guides. It rejects unexpected root files, local/game/build artifacts, and missing local link targets in active guidance. It does not require game assets, modify files, follow external URLs, or interpret every Markdown dialect. Historical evidence is deliberately excluded from the current-link gate; old commands in a dated receipt may refer to its original revision. Duplicate output is a review inventory, not a deletion list.

The strict default applies to the integrated layout. The optional `--baseline` is for comparing a historical migration only, not for current integration. Keep any deliberate new root entry point or artifact exception explicit and reviewable. Never add an exception just to silence a generated file.

Run the gate on every integration that changes tracked paths. This is a read-only check; it does not delete duplicate or historical evidence.
