# Passes only if EXECUTABLE, run with CASE, is aborted, as a violated hardened precondition terminates the program.
execute_process(COMMAND "${EXECUTABLE}" "${CASE}" RESULT_VARIABLE result)
if(NOT result STREQUAL "Subprocess aborted")
  message(FATAL_ERROR "expected ${CASE} to abort, but it ended with: ${result}")
endif()
