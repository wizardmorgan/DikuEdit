add_executable(diku-core-tests test_io.cpp)
target_link_libraries(diku-core-tests PRIVATE diku-core)

add_test(NAME roundtrip-are COMMAND diku-core-tests ${CMAKE_SOURCE_DIR}/../Areas/base.are)
add_test(NAME roundtrip-diku COMMAND diku-core-tests ${CMAKE_SOURCE_DIR}/tests/sample_diku)
