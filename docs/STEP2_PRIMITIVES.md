# Step 2 — Primitive Binary Encodings

## Starting point

`stanag4607-toolkit-v0.2-step1` is the canonical base. It has the cleaner edition-profile structure, an explicit Edition A profile, separated inventory and clarification directories, and fewer duplicate transitional files. The `step2-inventory` package was reviewed but not used as the base.

## Implemented

Python, C++20, and Java 17 include strict big-endian primitives for signed and unsigned integers (including 24-bit values), fixed-width US-ASCII, existence masks, binary angles, scaled integers, and reserved/unavailable values where applicable.

The implementations reject invalid widths, overflow, malformed ASCII, truncation, and out-of-domain angles instead of silently clipping data.
