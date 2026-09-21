# Step 10 — semantic segment expansion

v0.10.0 adds reusable semantic decoders for Job Definition, Edition B draft HRR, Edition B draft Maritime Mode, and Edition B draft Packet Security.

## Job Definition

Legacy Editions 1–A use the fixed field sequence already exercised by the public Job Definition samples. Edition B draft uses J1, a 32-bit existence mask. The decoder therefore receives edition context rather than attempting to infer the layout from payload size.

## HRR

Edition B draft HRR uses a 40-bit existence mask. H25 and H26 determine the widths of scatterer magnitude and phase. Sparse HRR records additionally carry explicit range and Doppler indices. The decoder retains both raw quantized values and engineering-unit values where the draft defines a direct conversion.

## Maritime Mode

Edition B segment type 4 is Maritime Mode. MM1 controls fields MM2–MM22. The model includes target estimates, maritime/location classification values, CRV summaries, weather/ocean data, the extension flag, and repeated clutter-detection records.

## Packet Security

Edition B segment type 103 is Packet Security. PS1 identifies the syntax and PS2 is UTF-8 text up to the segment boundary. The library decodes the text but does not perform STANAG 4774, ISM.XML, or nation-specific marking-policy validation; those are separate validation concerns.

## CLI identification

Every shipped dump application exposes the toolkit version through `--version`, and its usage text includes the version number. Python and Java also provide `--decode-all` for JSON inspection of the newly typed semantic segments. The C++ semantic decoders are public library APIs; the compact C++ dump remains optimized for high-volume summary use.
