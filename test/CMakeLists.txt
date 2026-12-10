CPMAddPackage("gh:catchorg/catch2@3.16.1")

macro(yk_cp_library_add_test test_name)
  add_executable("test_${test_name}" "${test_name}.cpp")
  target_link_libraries("test_${test_name}" PRIVATE yk::cp-library Catch2::Catch2WithMain)
  add_test(NAME "test_${test_name}" COMMAND "test_${test_name}")
endmacro()

yk_cp_library_add_test(cumsum)
yk_cp_library_add_test(fenwick_tree)

yk_cp_library_add_test(hardening_disabled)
target_compile_definitions(test_hardening_disabled PRIVATE YK_CP_LIBRARY_HARDENED=0)

add_executable(test_hardening_violations hardening_violations.cpp)
target_link_libraries(test_hardening_violations PRIVATE yk::cp-library)
target_compile_definitions(test_hardening_violations PRIVATE YK_CP_LIBRARY_HARDENED=1)
add_test(NAME test_hardening_boundaries COMMAND test_hardening_violations boundaries)
foreach(
  case
  IN
  ITEMS prefix_sum_past_end range_sum_reversed range_sum_past_end get_past_end apply_past_end set_past_end
)
  add_test(
    NAME "test_hardening_violations.${case}"
    COMMAND "${CMAKE_COMMAND}" "-DEXECUTABLE=$<TARGET_FILE:test_hardening_violations>" "-DCASE=${case}" -P "${CMAKE_CURRENT_SOURCE_DIR}/expect_abort.cmake"
  )
endforeach()
