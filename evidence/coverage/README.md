# Historical UI coverage reports

The CSV/JSON reports and v0.18–v0.36 notes in this directory predate the current integrated implementation. Their names are retained for reproducibility: `latest/` means the latest observation in that particular historical audit, **not current main**. Do not treat unresolved rows as confirmed present-day bugs or infer a visual pass from a static match.

- [Static caller inventory](static-callers.csv), [owner candidates](owner-candidates.csv), [RTTI subset](rtti-vtables.json) are retained inputs to native research.
- [Initial ledger](coverage-ledger.csv) and [later ledger](latest/coverage-ledger.csv) describe observed producer groups, not all possible screens.
- [Historical backlog](latest/historical-backlog.csv) records observation history, including stale candidates.
- `historical-v018/` and the numbered run CSVs are historical observations, not new captures.

Use the repository's UI audit tools to produce a fresh report outside Git when validating a new build. Specify the tested revision, exact executable, configuration, dimensions, and observation scope. See [current integration evidence](../README.md) and [native research](../../docs/research/README.md).
