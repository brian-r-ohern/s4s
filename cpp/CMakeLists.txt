# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20)
project(stanag4607 VERSION 1.0.0 LANGUAGES CXX)
add_library(stanag4607 src/model.cpp src/primitives.cpp src/dwell.cpp src/segments.cpp src/writer.cpp src/validation.cpp
  src/time_order.cpp src/geojson.cpp)
target_include_directories(stanag4607 PUBLIC include)
target_compile_features(stanag4607 PUBLIC cxx_std_20)

add_executable(stanag4607-dump src/dump.cpp)
target_link_libraries(stanag4607-dump PRIVATE stanag4607)
include(CTest)
if(BUILD_TESTING)
 add_executable(model_test tests/model_test.cpp)
 target_link_libraries(model_test PRIVATE stanag4607)
 add_test(NAME model_test COMMAND model_test)
 add_executable(primitives_test tests/primitives_test.cpp)
 target_link_libraries(primitives_test PRIVATE stanag4607)
 add_test(NAME primitives_test COMMAND primitives_test)
 add_executable(existence_masks_test tests/existence_masks_test.cpp)
 target_link_libraries(existence_masks_test PRIVATE stanag4607)
 add_test(NAME existence_masks_test COMMAND existence_masks_test)
 add_executable(segment_walker_test tests/segment_walker_test.cpp)
 target_link_libraries(segment_walker_test PRIVATE stanag4607)
 add_test(NAME segment_walker_test COMMAND segment_walker_test)

 add_executable(dwell_test tests/dwell_test.cpp)
 target_link_libraries(dwell_test PRIVATE stanag4607)
 add_test(NAME dwell_test COMMAND dwell_test)
 set_tests_properties(dwell_test PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/..)
 add_executable(segments_test tests/segments_test.cpp)
 target_link_libraries(segments_test PRIVATE stanag4607)
 add_test(NAME segments_test COMMAND segments_test)
 add_executable(writer_test tests/writer_test.cpp)
 target_link_libraries(writer_test PRIVATE stanag4607)
 add_test(NAME writer_test COMMAND writer_test)
 set_tests_properties(writer_test PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/..)
 add_executable(validation_test tests/validation_test.cpp)
 target_link_libraries(validation_test PRIVATE stanag4607)
 add_test(NAME validation_test COMMAND validation_test)
 add_executable(time_order_test tests/time_order_test.cpp)
 target_link_libraries(time_order_test PRIVATE stanag4607)
 add_test(NAME time_order_test COMMAND time_order_test)
endif()


add_executable(stanag4607-filter src/filter.cpp)
target_link_libraries(stanag4607-filter PRIVATE stanag4607)
add_executable(stanag4607-downconvert src/downconvert.cpp)
target_link_libraries(stanag4607-downconvert PRIVATE stanag4607)

# Release executables should not require a GCC/MinGW runtime installation on the target.
# MinGW also needs libwinpthread linked statically for a standalone Windows EXE.
if(MINGW)
  target_link_options(stanag4607-dump PRIVATE -static -static-libgcc -static-libstdc++)
  target_link_options(stanag4607-filter PRIVATE -static -static-libgcc -static-libstdc++)
  target_link_options(stanag4607-downconvert PRIVATE -static -static-libgcc -static-libstdc++)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_link_options(stanag4607-dump PRIVATE -static-libgcc -static-libstdc++)
  target_link_options(stanag4607-filter PRIVATE -static-libgcc -static-libstdc++)
  target_link_options(stanag4607-downconvert PRIVATE -static-libgcc -static-libstdc++)
endif()

include(GNUInstallDirs)
install(TARGETS stanag4607 stanag4607-dump stanag4607-filter stanag4607-downconvert
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ../LICENSE ../NOTICE DESTINATION ${CMAKE_INSTALL_DATADIR}/stanag4607)
if(BUILD_TESTING)
 add_executable(edition_b_test tests/edition_b_test.cpp)
 target_link_libraries(edition_b_test PRIVATE stanag4607)
 add_test(NAME edition_b_test COMMAND edition_b_test)
endif()

if(BUILD_TESTING)
 add_test(NAME filter_batch_test
   COMMAND ${CMAKE_COMMAND}
     -DFILTER=$<TARGET_FILE:stanag4607-filter>
     -DDUMP=$<TARGET_FILE:stanag4607-dump>
     -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/../test-data/4607
     -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/filter_batch_test_work
     -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/filter_batch_test.cmake)
endif()
