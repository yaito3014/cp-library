CPMAddPackage("gh:catchorg/catch2@3.16.1")

macro(yk_cp_library_add_test test_name)
  add_executable("test_${test_name}" "${test_name}.cpp")
  target_link_libraries("test_${test_name}" PRIVATE yk::cp-library Catch2::Catch2WithMain)
  add_test(NAME "test_${test_name}" COMMAND "test_${test_name}")
endmacro()

yk_cp_library_add_test(fenwick_tree)

yk_cp_library_add_test(hardening_disabled)
target_compile_definitions(test_hardening_disabled PRIVATE YK_CP_LIBRARY_HARDENED=0)
