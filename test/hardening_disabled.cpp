#include <catch2/catch_test_macros.hpp>

#include <yk/cp-library/detail/hardening.hpp>

TEST_CASE("disabled hardening does not evaluate preconditions")
{
  STATIC_CHECK(YK_CP_LIBRARY_HARDENED == 0);
  bool evaluated = false;
  YK_CP_LIBRARY_HARDENED_PRECONDITION((evaluated = true));
  CHECK_FALSE(evaluated);
}
