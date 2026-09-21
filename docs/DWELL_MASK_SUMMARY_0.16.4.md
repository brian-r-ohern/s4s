# Dwell Existence Mask distribution — v0.16.4

`stanag4607-dump` now provides a corpus-oriented Dwell Existence Mask summary in C++, Python, and Java.

## Usage

```text
stanag4607-dump --dwell-masks --format csv "../bulk/*.4607"
python -m stanag4607.cli --dwell-masks --format csv "../bulk/*.4607"
java -jar stanag4607-0.16.4.jar --dwell-masks --format csv "../bulk/*.4607"
```

`--dwell-mask-summary` is accepted as an alias.

## Metrics

For each distinct 64-bit Dwell Existence Mask the output reports:

- `dwells`: number of Dwell Segments using the mask;
- `percent_of_dwells`: share of all decoded Dwells;
- `files`: number of input files containing the mask at least once;
- `percent_of_files_with_dwells`: share of successfully decoded files that contain at least one Dwell.

The summary also records successfully analyzed files, files with and without Dwells, processing failures, total Dwells, and the number of distinct masks. File prevalence is counted once per mask per file so that very large captures do not dominate the corpus-diversity measure.

## Output

Text is intended for interactive inspection. JSON uses schema `stanag4607-dwell-mask-summary-v1`. CSV repeats corpus-level totals on each mask row so a standalone row remains interpretable when filtered or imported into a spreadsheet. Masks are emitted as fixed-width hexadecimal values such as `0xFF3FFFFF9FFE0000`.

Individual malformed/unreadable inputs are reported to stderr and counted in `files_failed`; other selected files continue to be processed. A nonzero exit status indicates that one or more selected files failed.


## v0.16.4 mask-only shortcut

When `--dwell-masks` (or `--dwell-mask-summary`) is selected, all three dump implementations use a narrow structural path: packet and segment framing are still validated, but the Dwell Existence Mask is read directly from the first eight bytes of the Dwell payload. The full Dwell semantic decoder is not invoked. This lets mask aggregation include structurally accessible Dwells that contain unrelated semantic anomalies (for example, an invalid Last Dwell of Revisit value). Normal summary/decode modes are unchanged and retain their full semantic validation behavior.
