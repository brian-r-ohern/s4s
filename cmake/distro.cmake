# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20)

foreach(required ROOT BUILD_DIR BIN_DIR PLATFORM EXPECTED_VERSION)
  if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
    message(FATAL_ERROR "Missing required -D${required}=... argument")
  endif()
endforeach()
if(NOT DEFINED EXE_SUFFIX)
  set(EXE_SUFFIX "")
endif()

set(GOLD_DIR "${ROOT}/release-tests/gold")
set(DIST_DIR "${ROOT}/dist")
set(WORK_DIR "${BUILD_DIR}/distro-gold-work")
set(QUALIFY_DIR "${WORK_DIR}/staged-bin")
set(PACKAGE_NAME "stanag4607-software-toolkit-v${EXPECTED_VERSION}-${PLATFORM}")
# CMake/libarchive's portable --mtime grammar uses a space-separated date and
# time.  ZIP stores this as a timezone-free local timestamp.
set(REPRODUCIBLE_TIMESTAMP "2026-09-21 12:00:00")
set(STAGE_DIR "${DIST_DIR}/${PACKAGE_NAME}")
set(ARCHIVE "${DIST_DIR}/${PACKAGE_NAME}.zip")
set(ARCHIVE_HASH "${ARCHIVE}.sha256")

set(SOURCE_DUMP "${BIN_DIR}/stanag4607-dump${EXE_SUFFIX}")
set(SOURCE_FILTER "${BIN_DIR}/stanag4607-filter${EXE_SUFFIX}")
set(SOURCE_DOWNCONVERT "${BIN_DIR}/stanag4607-downconvert${EXE_SUFFIX}")

foreach(path IN ITEMS "${SOURCE_DUMP}" "${SOURCE_FILTER}" "${SOURCE_DOWNCONVERT}")
  if(NOT EXISTS "${path}")
    message(FATAL_ERROR "Required release executable is missing: ${path}")
  endif()
endforeach()

# Qualify clean copies, not executables referenced directly from the build tree.
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${QUALIFY_DIR}")
foreach(tool IN ITEMS "${SOURCE_DUMP}" "${SOURCE_FILTER}" "${SOURCE_DOWNCONVERT}")
  file(COPY "${tool}" DESTINATION "${QUALIFY_DIR}")
endforeach()
set(DUMP "${QUALIFY_DIR}/stanag4607-dump${EXE_SUFFIX}")
set(FILTER "${QUALIFY_DIR}/stanag4607-filter${EXE_SUFFIX}")
set(DOWNCONVERT "${QUALIFY_DIR}/stanag4607-downconvert${EXE_SUFFIX}")

if(UNIX_PERMISSIONS)
  foreach(name IN ITEMS stanag4607-dump stanag4607-filter stanag4607-downconvert)
    file(CHMOD "${QUALIFY_DIR}/${name}"
      PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
    execute_process(COMMAND /bin/sh -c "test -x \"${QUALIFY_DIR}/${name}\"" RESULT_VARIABLE executable_rc)
    if(NOT executable_rc EQUAL 0)
      message(FATAL_ERROR "Executable permission check failed: ${name}")
    endif()
  endforeach()
  message(STATUS "PASS: staged Unix executable permissions")
endif()

foreach(path IN ITEMS
    "${ROOT}/README.md"
    "${ROOT}/LICENSE"
    "${ROOT}/NOTICE"
    "${ROOT}/ACKNOWLEDGMENTS.md"
    "${ROOT}/SECURITY.md"
    "${ROOT}/SUPPORTED_EDITIONS.md")
  if(NOT EXISTS "${path}")
    message(FATAL_ERROR "Required distribution file is missing: ${path}")
  endif()
endforeach()

foreach(path IN ITEMS
    "${GOLD_DIR}/filter-input-v40.4607"
    "${GOLD_DIR}/dump-input-v40.4607"
    "${GOLD_DIR}/downconvert-input-v50.4607"
    "${GOLD_DIR}/expected-filtered-v40.4607"
    "${GOLD_DIR}/expected-dump-summary.txt"
    "${GOLD_DIR}/expected-downconverted-v40.4607"
    "${GOLD_DIR}/expected-downconverted-v40.4607.conversion.txt"
    "${GOLD_DIR}/expected-downconverted-v40.4607.pss.utf8")
  if(NOT EXISTS "${path}")
    message(FATAL_ERROR "Required gold-test artifact is missing: ${path}")
  endif()
endforeach()

function(run_checked description)
  execute_process(
    COMMAND ${ARGN}
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${description} failed (exit ${rc})\n${out}${err}")
  endif()
endfunction()

function(compare_gold actual expected description)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E compare_files "${actual}" "${expected}"
    RESULT_VARIABLE rc)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${description} differs from its frozen expected result")
  endif()
  message(STATUS "PASS: ${description}")
endfunction()

function(normalize_lf path)
  # file(WRITE) uses the host's text-mode newline behavior.  configure_file's
  # explicit newline policy guarantees LF bytes even on Windows.
  set(native_copy "${path}.native-newlines")
  file(COPY_FILE "${path}" "${native_copy}")
  configure_file("${native_copy}" "${path}" @ONLY NEWLINE_STYLE UNIX)
  file(REMOVE "${native_copy}")
endfunction()

foreach(tool IN ITEMS "${DUMP}" "${FILTER}" "${DOWNCONVERT}")
  execute_process(
    COMMAND "${tool}" --version
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE version_output
    ERROR_VARIABLE version_error
    OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "Version check failed for ${tool}: ${version_error}")
  endif()
  if(NOT version_output MATCHES " ${EXPECTED_VERSION}$")
    message(FATAL_ERROR "Wrong release version from ${tool}: '${version_output}'")
  endif()
endforeach()
message(STATUS "PASS: staged executable version checks")

file(COPY
  "${GOLD_DIR}/filter-input-v40.4607"
  "${GOLD_DIR}/dump-input-v40.4607"
  "${GOLD_DIR}/downconvert-input-v50.4607"
  DESTINATION "${WORK_DIR}")

execute_process(
  COMMAND "${FILTER}" filter-input-v40.4607 -o filtered-v40.4607 --set-nationality ZZ
  WORKING_DIRECTORY "${WORK_DIR}"
  RESULT_VARIABLE filter_rc
  OUTPUT_VARIABLE filter_out
  ERROR_VARIABLE filter_err)
if(NOT filter_rc EQUAL 0)
  message(FATAL_ERROR "Gold filter operation failed (exit ${filter_rc})\n${filter_out}${filter_err}")
endif()
compare_gold("${WORK_DIR}/filtered-v40.4607" "${GOLD_DIR}/expected-filtered-v40.4607" "filter output")

execute_process(
  COMMAND "${DUMP}" --summary dump-input-v40.4607
  WORKING_DIRECTORY "${WORK_DIR}"
  RESULT_VARIABLE dump_rc
  OUTPUT_FILE "${WORK_DIR}/dump-summary.txt"
  ERROR_VARIABLE dump_err)
if(NOT dump_rc EQUAL 0)
  message(FATAL_ERROR "Gold dump operation failed (exit ${dump_rc})\n${dump_err}")
endif()
normalize_lf("${WORK_DIR}/dump-summary.txt")
compare_gold("${WORK_DIR}/dump-summary.txt" "${GOLD_DIR}/expected-dump-summary.txt" "dump summary")

execute_process(
  COMMAND "${DOWNCONVERT}" downconvert-input-v50.4607 -o downconverted-v40.4607 --target-version 40
  WORKING_DIRECTORY "${WORK_DIR}"
  RESULT_VARIABLE downconvert_rc
  OUTPUT_VARIABLE downconvert_out
  ERROR_VARIABLE downconvert_err)
if(NOT downconvert_rc EQUAL 0)
  message(FATAL_ERROR "Gold down-conversion failed (exit ${downconvert_rc})\n${downconvert_out}${downconvert_err}")
endif()
normalize_lf("${WORK_DIR}/downconverted-v40.4607.conversion.txt")
normalize_lf("${WORK_DIR}/downconverted-v40.4607.pss.utf8")
compare_gold("${WORK_DIR}/downconverted-v40.4607" "${GOLD_DIR}/expected-downconverted-v40.4607" "down-converted binary")
compare_gold("${WORK_DIR}/downconverted-v40.4607.conversion.txt" "${GOLD_DIR}/expected-downconverted-v40.4607.conversion.txt" "down-conversion report")
compare_gold("${WORK_DIR}/downconverted-v40.4607.pss.utf8" "${GOLD_DIR}/expected-downconverted-v40.4607.pss.utf8" "down-conversion Packet Security companion")

foreach(generated IN ITEMS filtered-v40.4607 downconverted-v40.4607)
  execute_process(
    COMMAND "${DUMP}" --summary "${generated}"
    WORKING_DIRECTORY "${WORK_DIR}"
    RESULT_VARIABLE validate_rc
    OUTPUT_QUIET
    ERROR_VARIABLE validate_err)
  if(NOT validate_rc EQUAL 0)
    message(FATAL_ERROR "Generated-file validation failed for ${generated}: ${validate_err}")
  endif()
endforeach()
message(STATUS "PASS: generated STANAG 4607 files validate and dump")

# Nothing becomes archive-shaped until every release sanity test has passed.
file(REMOVE_RECURSE "${STAGE_DIR}")
file(REMOVE "${ARCHIVE}" "${ARCHIVE_HASH}")
file(MAKE_DIRECTORY "${STAGE_DIR}")

foreach(tool IN ITEMS "${DUMP}" "${FILTER}" "${DOWNCONVERT}")
  file(COPY "${tool}" DESTINATION "${STAGE_DIR}")
endforeach()
foreach(document IN ITEMS README.md LICENSE NOTICE ACKNOWLEDGMENTS.md SECURITY.md SUPPORTED_EDITIONS.md)
  file(COPY "${ROOT}/${document}" DESTINATION "${STAGE_DIR}")
endforeach()

set(hash_lines "")
foreach(name IN ITEMS
    "stanag4607-dump${EXE_SUFFIX}"
    "stanag4607-filter${EXE_SUFFIX}"
    "stanag4607-downconvert${EXE_SUFFIX}"
    README.md LICENSE NOTICE ACKNOWLEDGMENTS.md SECURITY.md SUPPORTED_EDITIONS.md)
  file(SHA256 "${STAGE_DIR}/${name}" hash)
  string(APPEND hash_lines "${hash}  ${name}\n")
endforeach()
file(WRITE "${STAGE_DIR}/SHA256SUMS.txt" "${hash_lines}")

set(compiler_description "unknown")
file(GLOB compiler_files "${BUILD_DIR}/CMakeFiles/*/CMakeCXXCompiler.cmake")
if(compiler_files)
  list(GET compiler_files 0 compiler_file)
  file(READ "${compiler_file}" compiler_data)
  string(REGEX MATCH "set\\(CMAKE_CXX_COMPILER_ID \\\"([^\\\"]+)\\\"\\)" _ "${compiler_data}")
  set(compiler_id "${CMAKE_MATCH_1}")
  string(REGEX MATCH "set\\(CMAKE_CXX_COMPILER_VERSION \\\"([^\\\"]+)\\\"\\)" _ "${compiler_data}")
  set(compiler_version "${CMAKE_MATCH_1}")
  if(NOT compiler_id STREQUAL "" OR NOT compiler_version STREQUAL "")
    set(compiler_description "${compiler_id} ${compiler_version}")
  endif()
endif()

file(WRITE "${STAGE_DIR}/DISTRO_MANIFEST.txt"
  "S4S Toolkit distribution manifest\n"
  "version=${EXPECTED_VERSION}\n"
  "release_status=S4S Toolkit V1.0.1 release distribution\n"
  "platform=${PLATFORM}\n"
  "architecture=${ARCHITECTURE}\n"
  "build_type=Release\n"
  "compiler=${compiler_description}\n"
  "reproducible_archive_timestamp=${REPRODUCIBLE_TIMESTAMP}\n"
  "ctest=PASS\n"
  "gold_filter_byte_comparison=PASS\n"
  "gold_dump_byte_comparison=PASS\n"
  "gold_downconvert_byte_comparison=PASS\n"
  "generated_file_validation=PASS\n"
  "\nFILE HASHES\n${hash_lines}")

execute_process(
  COMMAND "${CMAKE_COMMAND}" -E tar cf "${ARCHIVE}"
    --format=zip
    "--mtime=${REPRODUCIBLE_TIMESTAMP}"
    "${PACKAGE_NAME}"
  WORKING_DIRECTORY "${DIST_DIR}"
  RESULT_VARIABLE archive_rc
  ERROR_VARIABLE archive_err)
if(NOT archive_rc EQUAL 0 OR NOT EXISTS "${ARCHIVE}")
  file(REMOVE "${ARCHIVE}")
  message(FATAL_ERROR "Distribution archive creation failed: ${archive_err}")
endif()
file(SHA256 "${ARCHIVE}" archive_sha256)
get_filename_component(archive_name "${ARCHIVE}" NAME)
file(WRITE "${ARCHIVE_HASH}" "${archive_sha256}  ${archive_name}\n")
file(SIZE "${ARCHIVE}" archive_size)

message(STATUS "Distribution qualification PASSED")
message(STATUS "Archive: ${ARCHIVE}")
message(STATUS "Archive bytes: ${archive_size}")
message(STATUS "Archive SHA-256: ${archive_sha256}")
