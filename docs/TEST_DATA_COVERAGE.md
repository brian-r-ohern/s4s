# Test Data Coverage

| Binary sample | CSV | Text | Info | CSV JSON |
|---|---|---|---|---|
| `Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607` | dwell, mti, nav, rsr | yes | yes | yes |
| `Ed_1_pr_scenario_10tgts_situationAwarenessMask.4607` | dwell, mti, nav, rsr | yes | yes | yes |
| `Ed_2_pr_scenario_10tgts_precisionTargetingMask.4607` | dwell, mti, nav, rsr | yes | yes | yes |
| `Ed_2_pr_scenario_10tgts_situationAwarenessMask.4607` | dwell, mti, nav, rsr | yes | yes | yes |
| `Ed_3_pr_scenario_10tgts_precisionTargetingMaskPlusRCS.4607` | dwell, mti, rsr | no | yes | yes |
| `Ed_3_pr_scenario_10tgts_situationAwarenessMask.4607` | dwell, mti, rsr | yes | yes | yes |
| `Ed_4_pr_scenario_10tgts_precisionTargetingMaskPlusRCS.4607` | dwell, mti, rsr | yes | yes | yes |
| `Ed_4_pr_scenario_10tgts_situationAwarenessMask.4607` | dwell, mti, rsr | yes (two supporting exports) | yes | yes |

Notes:

- All eight binary samples have the required `dwell`, `mti`, and `rsr` CSV companions and therefore have CSV-derived reference JSON.
- NAV is optional reference material and is present for the Edition 1 and Edition 2 samples.
- Text/info files remain independent supporting evidence and are not rewritten by repository tools.
- CSV semantic comparison intentionally compares only values represented on the wire. Some CSV exporters populate absent optional fields with zero; those placeholders are not treated as evidence that the field existed in the STANAG message.
- Longitude comparison normalizes equivalent 0..360 and -180..180 representations.

See [test-data-known-issues.md](test-data-known-issues.md) for known nonconformities and cautions about interpreting the sample corpus.
