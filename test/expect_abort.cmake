# Passes only if EXECUTABLE, run with CASE, is aborted, as a violated hardened precondition terminates the program.
# On Windows, abort ends the process with exit code 3 rather than a signal.
execute_process(COMMAND "${EXECUTABLE}" "${CASE}" RESULT_VARIABLE result)
if(CMAKE_HOST_WIN32)
  set(aborted 3)
else()
  set(aborted "Subprocess aborted")
endif()
if(NOT result STREQUAL aborted)
  message(FATAL_ERROR "expected ${CASE} to abort, but it ended with: ${result}")
endif()
