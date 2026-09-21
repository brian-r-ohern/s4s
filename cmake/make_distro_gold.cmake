# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20)

foreach(required ROOT BIN_DIR EXPECTED_VERSION)
  if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
    message(FATAL_ERROR "Missing required -D${required}=... argument")
  endif()
endforeach()
if(NOT DEFINED EXE_SUFFIX)
  set(EXE_SUFFIX "")
endif()

set(DUMP "${BIN_DIR}/stanag4607-dump${EXE_SUFFIX}")
set(FILTER "${BIN_DIR}/stanag4607-filter${EXE_SUFFIX}")
set(DOWNCONVERT "${BIN_DIR}/stanag4607-downconvert${EXE_SUFFIX}")
set(CANDIDATE_DIR "${ROOT}/release-tests/gold-candidate")

foreach(tool IN ITEMS "${DUMP}" "${FILTER}" "${DOWNCONVERT}")
  if(NOT EXISTS "${tool}")
    message(FATAL_ERROR "Required executable is missing: ${tool}")
  endif()
  execute_process(
    COMMAND "${tool}" --version
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE version_output
    ERROR_VARIABLE version_error
    OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT rc EQUAL 0 OR NOT version_output MATCHES " ${EXPECTED_VERSION}$")
    message(FATAL_ERROR "Gold candidates require v${EXPECTED_VERSION}: ${version_output}${version_error}")
  endif()
endforeach()

function(normalize_lf path)
  # file(WRITE) uses the host's text-mode newline behavior.  configure_file's
  # explicit newline policy guarantees LF bytes even on Windows.
  set(native_copy "${path}.native-newlines")
  file(COPY_FILE "${path}" "${native_copy}")
  configure_file("${native_copy}" "${path}" @ONLY NEWLINE_STYLE UNIX)
  file(REMOVE "${native_copy}")
endfunction()

# Candidate generation is deliberately separate from the frozen gold directory.
file(REMOVE_RECURSE "${CANDIDATE_DIR}")
file(MAKE_DIRECTORY "${CANDIDATE_DIR}")
file(COPY
  "${ROOT}/test-data/4607/Ed_4_pr_scenario_10tgts_situationAwarenessMask.4607"
  DESTINATION "${CANDIDATE_DIR}")
file(RENAME
  "${CANDIDATE_DIR}/Ed_4_pr_scenario_10tgts_situationAwarenessMask.4607"
  "${CANDIDATE_DIR}/filter-input-v40.4607")
file(COPY
  "${ROOT}/test-data/4607/Ed_4_pr_scenario_10tgts_precisionTargetingMaskPlusRCS.4607"
  DESTINATION "${CANDIDATE_DIR}")
file(RENAME
  "${CANDIDATE_DIR}/Ed_4_pr_scenario_10tgts_precisionTargetingMaskPlusRCS.4607"
  "${CANDIDATE_DIR}/dump-input-v40.4607")

execute_process(
  COMMAND "${FILTER}" dump-input-v40.4607 -o downconvert-input-v50.4607 --set-version 50
  WORKING_DIRECTORY "${CANDIDATE_DIR}"
  RESULT_VARIABLE upconvert_rc
  OUTPUT_VARIABLE upconvert_out
  ERROR_VARIABLE upconvert_err)
if(NOT upconvert_rc EQUAL 0)
  message(FATAL_ERROR "V50 gold-input generation failed: ${upconvert_out}${upconvert_err}")
endif()

execute_process(
  COMMAND "${FILTER}" filter-input-v40.4607 -o expected-filtered-v40.4607 --set-nationality ZZ
  WORKING_DIRECTORY "${CANDIDATE_DIR}"
  RESULT_VARIABLE filter_rc
  OUTPUT_VARIABLE filter_out
  ERROR_VARIABLE filter_err)
if(NOT filter_rc EQUAL 0)
  message(FATAL_ERROR "Filter gold-candidate generation failed: ${filter_out}${filter_err}")
endif()

execute_process(
  COMMAND "${DUMP}" --summary dump-input-v40.4607
  WORKING_DIRECTORY "${CANDIDATE_DIR}"
  RESULT_VARIABLE dump_rc
  OUTPUT_FILE "${CANDIDATE_DIR}/expected-dump-summary.txt"
  ERROR_VARIABLE dump_err)
if(NOT dump_rc EQUAL 0)
  message(FATAL_ERROR "Dump gold-candidate generation failed: ${dump_err}")
endif()
normalize_lf("${CANDIDATE_DIR}/expected-dump-summary.txt")

execute_process(
  COMMAND "${DOWNCONVERT}" downconvert-input-v50.4607 -o downconverted-v40.4607 --target-version 40
  WORKING_DIRECTORY "${CANDIDATE_DIR}"
  RESULT_VARIABLE downconvert_rc
  OUTPUT_VARIABLE downconvert_out
  ERROR_VARIABLE downconvert_err)
if(NOT downconvert_rc EQUAL 0)
  message(FATAL_ERROR "Down-conversion gold-candidate generation failed: ${downconvert_out}${downconvert_err}")
endif()
file(RENAME "${CANDIDATE_DIR}/downconverted-v40.4607" "${CANDIDATE_DIR}/expected-downconverted-v40.4607")
file(RENAME "${CANDIDATE_DIR}/downconverted-v40.4607.conversion.txt" "${CANDIDATE_DIR}/expected-downconverted-v40.4607.conversion.txt")
file(RENAME "${CANDIDATE_DIR}/downconverted-v40.4607.pss.utf8" "${CANDIDATE_DIR}/expected-downconverted-v40.4607.pss.utf8")
normalize_lf("${CANDIDATE_DIR}/expected-downconverted-v40.4607.conversion.txt")
normalize_lf("${CANDIDATE_DIR}/expected-downconverted-v40.4607.pss.utf8")

foreach(generated IN ITEMS expected-filtered-v40.4607 expected-downconverted-v40.4607)
  execute_process(
    COMMAND "${DUMP}" --summary "${generated}"
    WORKING_DIRECTORY "${CANDIDATE_DIR}"
    RESULT_VARIABLE validate_rc
    OUTPUT_QUIET
    ERROR_VARIABLE validate_err)
  if(NOT validate_rc EQUAL 0)
    message(FATAL_ERROR "Generated candidate does not validate: ${generated}: ${validate_err}")
  endif()
endforeach()

set(hash_lines "")
foreach(name IN ITEMS
    filter-input-v40.4607
    dump-input-v40.4607
    downconvert-input-v50.4607
    expected-filtered-v40.4607
    expected-dump-summary.txt
    expected-downconverted-v40.4607
    expected-downconverted-v40.4607.conversion.txt
    expected-downconverted-v40.4607.pss.utf8)
  file(SHA256 "${CANDIDATE_DIR}/${name}" hash)
  string(APPEND hash_lines "${hash}  ${name}\n")
endforeach()
file(WRITE "${CANDIDATE_DIR}/GOLD_CANDIDATE_SHA256SUMS.txt" "${hash_lines}")

message(STATUS "Gold candidates generated without modifying the frozen baseline")
message(STATUS "Candidate directory: ${CANDIDATE_DIR}")
message(STATUS "Compare this hash list across qualified platforms before promotion:")
message(STATUS "${hash_lines}")
