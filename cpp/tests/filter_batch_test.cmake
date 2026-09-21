# SPDX-License-Identifier: Apache-2.0
if(NOT DEFINED FILTER OR NOT DEFINED DUMP OR NOT DEFINED SOURCE_DIR OR NOT DEFINED WORK_DIR)
  message(FATAL_ERROR "FILTER, DUMP, SOURCE_DIR, and WORK_DIR are required")
endif()
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")
file(GLOB INPUTS "${SOURCE_DIR}/Ed_3*.4607")
list(LENGTH INPUTS INPUT_COUNT)
if(INPUT_COUNT LESS 2)
  message(FATAL_ERROR "filter_batch_test requires at least two Edition 3 samples")
endif()
foreach(src IN LISTS INPUTS)
  get_filename_component(name "${src}" NAME)
  file(COPY_FILE "${src}" "${WORK_DIR}/${name}")
endforeach()
list(GET INPUTS 0 FIRST_INPUT)
set(NOOP_OUTPUT "${WORK_DIR}/nothing-to-do.4607")
execute_process(
  COMMAND "${FILTER}" "${FIRST_INPUT}" -o "${NOOP_OUTPUT}"
  RESULT_VARIABLE noop_rc OUTPUT_VARIABLE noop_stdout ERROR_VARIABLE noop_stderr)
if(NOT noop_rc EQUAL 0 OR NOT noop_stdout MATCHES "nothing to do")
  message(FATAL_ERROR "no-op filter behavior failed rc=${noop_rc}\nstdout=${noop_stdout}\nstderr=${noop_stderr}")
endif()
if(EXISTS "${NOOP_OUTPUT}")
  message(FATAL_ERROR "no-op filter unexpectedly created ${NOOP_OUTPUT}")
endif()
execute_process(
  COMMAND "${FILTER}" --set-version 30 --out-basename corrected_A_ "Ed_3*.4607"
  WORKING_DIRECTORY "${WORK_DIR}"
  RESULT_VARIABLE rc OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "batch filter failed rc=${rc}\nstdout=${stdout}\nstderr=${stderr}")
endif()
if(NOT stdout MATCHES "Time sort: disabled")
  message(FATAL_ERROR "conversion unexpectedly enabled time sorting\nstdout=${stdout}")
endif()
file(GLOB OUTPUTS "${WORK_DIR}/corrected_A_Ed_3*.4607")
list(LENGTH OUTPUTS OUTPUT_COUNT)
if(NOT OUTPUT_COUNT EQUAL INPUT_COUNT)
  message(FATAL_ERROR "expected ${INPUT_COUNT} outputs, found ${OUTPUT_COUNT}")
endif()
# Existing outputs must not be overwritten; a repeat batch must return nonzero.
execute_process(
  COMMAND "${FILTER}" --set-version 30 --out-basename corrected_A_ "Ed_3*.4607"
  WORKING_DIRECTORY "${WORK_DIR}"
  RESULT_VARIABLE repeat_rc OUTPUT_VARIABLE repeat_stdout ERROR_VARIABLE repeat_stderr)
if(repeat_rc EQUAL 0)
  message(FATAL_ERROR "repeat batch unexpectedly overwrote existing outputs")
endif()

# End-to-end legacy-to-Edition-B timestamp derivation. The public scenario has
# 154 Dwell packets and 40 same-context metadata packets; none should retain
# the old unresolved/default P15 value.
set(EDB_OUTPUT "${WORK_DIR}/timestamp-derived.4607")
execute_process(
  COMMAND "${FILTER}" "${FIRST_INPUT}" --set-version 50 -o "${EDB_OUTPUT}"
  RESULT_VARIABLE edb_rc OUTPUT_VARIABLE edb_stdout ERROR_VARIABLE edb_stderr)
if(NOT edb_rc EQUAL 0 OR NOT edb_stdout MATCHES "dwell=154" OR
   NOT edb_stdout MATCHES "inherited-context=40" OR
   NOT edb_stdout MATCHES "unresolved-default=0")
  message(FATAL_ERROR "Edition-B timestamp derivation failed rc=${edb_rc}\nstdout=${edb_stdout}\nstderr=${edb_stderr}")
endif()
execute_process(
  COMMAND "${DUMP}" --format json "${EDB_OUTPUT}"
  RESULT_VARIABLE dump_rc OUTPUT_VARIABLE dump_stdout ERROR_VARIABLE dump_stderr)
if(NOT dump_rc EQUAL 0 OR dump_stdout MATCHES "\"timestamp_ms\":0")
  message(FATAL_ERROR "Edition-B output retained a zero/default timestamp rc=${dump_rc}\nstderr=${dump_stderr}")
endif()
