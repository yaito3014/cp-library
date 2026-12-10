#include <catch2/catch_test_macros.hpp>

#include <yk/cp-library/cumsum.hpp>

#include <functional>
#include <memory>
#include <type_traits>
#include <vector>

TEST_CASE("cumsum")
{
  yk::cp_library::cumsum cs{3,1,4,1,5};
}

TEST_CASE("cumsum built from an initializer_list")
{
  yk::cp_library::cumsum<int> const explicit_type{3, 1, 4, 1, 5};
  yk::cp_library::cumsum<int> const with_container_args({3, 1, 4, 1, 5}, std::plus<int>{}, std::allocator<int>{});
}

TEST_CASE("cumsum deduces its type from iterators")
{
  std::vector const values{3, 1, 4, 1, 5};
  yk::cp_library::cumsum const deduced(values.begin(), values.end());
  STATIC_CHECK(std::is_same_v<decltype(deduced), yk::cp_library::cumsum<int> const>);
  yk::cp_library::cumsum const with_op(values.begin(), values.end(), std::multiplies<int>{});
  STATIC_CHECK(std::is_same_v<decltype(with_op), yk::cp_library::cumsum<int, std::multiplies<int>> const>);
}
