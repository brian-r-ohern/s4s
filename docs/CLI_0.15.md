# Command-line interface — v0.15.5

v0.15.5 standardizes command-line behavior across the toolkit applications. Long options use GNU-style `--name`. The only short aliases intentionally retained are conventional `-h` for `--help` and `-o` for `--output`.

## Common conventions

- `--help` and `-h` print complete usage and exit successfully.
- `--version` prints the application/version and exits successfully.
- Invalid options return a non-zero exit status and point to `--help`.
- Output-file applications accept both `-o FILE` and `--output FILE`.

## Dump applications

```text
stanag4607-dump [options] FILE [FILE ...]
stanag4607-dump      [options] FILE [FILE ...]
java -jar stanag4607-0.15.5.jar [options] FILE [FILE ...]
```

Use `--help` on each implementation for the authoritative option list and examples. Wildcard input remains supported.

## Filter/editor applications

```text
stanag4607-filter [options] INPUT -o OUTPUT
stanag4607-filter     [options] INPUT -o OUTPUT
java -jar stanag4607-filter-0.15.5.jar [options] INPUT -o OUTPUT
```

The three implementations expose the same filter/edit concepts. Active selection criteria are ANDed. Target-level filters rebuild affected Dwells, correct Target Report Count, recalculate Segment Size, and recalculate Packet Size.

### Edition B conversion behavior

Legacy-to-Edition-B conversion performs a complete input pre-scan for Mission reference dates keyed by `(Platform ID, Mission ID)`. A Mission packet does not need to appear before data packets that use its reference date. This fixes the ordering limitation found in v0.14.0 on real data containing Mission Segments later in the stream.

Edition B -> legacy down-conversion remains intentionally unsupported in v0.15.5.

## Converter and sorter

```text
python tools/stanag4607_convert.py --help
python tools/stanag4607_sort.py --help
```

Both now include `--version`, complete option descriptions, version-policy notes, and examples.


### v0.15.5 Packet Security file input

Use `--set-packet-security-file FILE` to read PS2 content from a UTF-8 file. This is recommended for STANAG 4774 XML and avoids shell quoting problems. It is mutually exclusive with `--set-packet-security-text` and `--set-text-classification`. Empty, unreadable, or invalid UTF-8 files are rejected. Example:

```bash
stanag4607-filter input.4607 -o edb.4607 --set-version 50 --set-security-syntax stanag-4774 --set-packet-security-file nato-label.xml

Security syntax aliases: `stanag4774` / `stanag-4774` / `0` select STANAG 4774 XML; `us-human-readable` / `2` select US human-readable; `nation-human-readable` / `3` select nation-specified human-readable. `human-readable` selects PS1=2 when the packet classification system is `US`, otherwise PS1=3. `ism.xml` / `1` selects ISM.XML.
```
