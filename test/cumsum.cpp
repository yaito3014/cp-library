#include <catch2/catch_test_macros.hpp>

#include <yk/cp-library/cumsum.hpp>

#include <algorithm>
#include <array>
#include <functional>
#include <initializer_list>
#include <memory>
#include <numeric>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <cstddef>

namespace {

// Sizes up to 16 cover the empty sequence and every length the tests fold.
constexpr std::size_t max_size = 16;

std::vector<int> make_values(std::size_t n)
{
  std::vector<int> v(n);
  for (std::size_t i = 0; i < n; ++i) v[i] = static_cast<int>(i * 7 % 11) - 5;
  return v;
}

// A container whose constructors cannot throw, holding at most max_size elements.
template<class T>
struct fixed_capacity_vector {
  std::array<T, max_size> elements{};
  std::size_t count = 0;

  template<class InputIterator>
  constexpr fixed_capacity_vector(InputIterator first, InputIterator last) noexcept
  {
    for (; first != last; ++first) elements[count++] = *first;
  }

  constexpr fixed_capacity_vector(std::initializer_list<T> il) noexcept : fixed_capacity_vector(il.begin(), il.end()) {}

  constexpr std::size_t size() const noexcept { return count; }
  constexpr T& operator[](std::size_t i) noexcept { return elements[i]; }
  constexpr T const& operator[](std::size_t i) const noexcept { return elements[i]; }
};

// Never throws, but its size() is not declared noexcept.
struct vector_with_potentially_throwing_size : fixed_capacity_vector<int> {
  using fixed_capacity_vector<int>::fixed_capacity_vector;
  constexpr std::size_t size() const { return count; }
};

template<class Sums>
concept has_range_sum = requires(Sums const& s) { s.range_sum(0, 0); };

template<class Container>
concept accepted_as_container = requires { typename yk::cp_library::cumsum<int, std::plus<int>, Container>; };

struct concatenation {
  std::string operator()(std::string const& a, std::string const& b) const { return a + b; }
  std::string query(yk::cats::identity_element_t<std::string>) const { return {}; }
};

// Declared only a commutative semigroup, so it has no identity element to start a fold from.
struct maximum {
  constexpr int operator()(int a, int b) const noexcept { return a < b ? b : a; }
};

using permutation = std::array<int, 3>;

// Applies a, then b. Of the six permutations of three elements, distinct transpositions do not commute.
struct permutation_composition {
  constexpr permutation operator()(permutation const& a, permutation const& b) const noexcept { return {b[a[0]], b[a[1]], b[a[2]]}; }
  constexpr permutation query(yk::cats::identity_element_t<permutation>) const noexcept { return {0, 1, 2}; }
  constexpr permutation query(yk::cats::inverse_t, permutation const& a) const noexcept
  {
    permutation result{};
    for (int i = 0; i < 3; ++i) result[a[i]] = i;
    return result;
  }
};

template<bool NothrowCall, bool NothrowIdentity = true>
struct plus_with_noexcept {
  constexpr int operator()(int a, int b) const noexcept(NothrowCall) { return a + b; }
  constexpr int query(yk::cats::identity_element_t<int>) const noexcept(NothrowIdentity) { return 0; }
  constexpr int query(yk::cats::inverse_t, int x) const noexcept { return -x; }
};

struct plus_with_throwing_move : plus_with_noexcept<true> {
  plus_with_throwing_move() noexcept = default;
  plus_with_throwing_move(plus_with_throwing_move const&) noexcept = default;
  plus_with_throwing_move(plus_with_throwing_move&&) noexcept(false) {}
};

// Only copy construction can throw, which prefix_sum does when returning a stored prefix, and range_sum through it.
struct throwing_copy_construction {
  int value;
  explicit throwing_copy_construction(int v) noexcept : value(v) {}
  throwing_copy_construction(throwing_copy_construction const& other) noexcept(false) : value(other.value) {}
  throwing_copy_construction(throwing_copy_construction&&) noexcept = default;
  throwing_copy_construction& operator=(throwing_copy_construction const&) noexcept = default;
  throwing_copy_construction& operator=(throwing_copy_construction&&) noexcept = default;
};

struct add_values {
  throwing_copy_construction operator()(throwing_copy_construction const& a, throwing_copy_construction const& b) const noexcept
  {
    return throwing_copy_construction(a.value + b.value);
  }
  throwing_copy_construction query(yk::cats::identity_element_t<throwing_copy_construction>) const noexcept { return throwing_copy_construction(0); }
  throwing_copy_construction query(yk::cats::inverse_t, throwing_copy_construction const& x) const noexcept { return throwing_copy_construction(-x.value); }
};

}  // namespace

template<>
struct yk::cats::operation_laws<concatenation, std::string, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::monoid> {};

template<>
struct yk::cats::operation_laws<maximum, int, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::commutative_semigroup> {};

template<>
struct yk::cats::operation_laws<permutation_composition, permutation, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::group> {};

template<bool NothrowCall, bool NothrowIdentity>
struct yk::cats::operation_laws<plus_with_noexcept<NothrowCall, NothrowIdentity>, int, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::commutative_group> {};

template<>
struct yk::cats::operation_laws<plus_with_throwing_move, int, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::commutative_group> {};

template<>
struct yk::cats::operation_laws<add_values, throwing_copy_construction, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::commutative_group> {};

TEST_CASE("cumsum")
{
  yk::cp_library::cumsum cs{3,1,4,1,5};
}

TEST_CASE("cumsum built from an initializer_list")
{
  yk::cp_library::cumsum<int> const explicit_type{3, 1, 4, 1, 5};
  yk::cp_library::cumsum<int> const with_container_args({3, 1, 4, 1, 5}, std::plus<int>{}, std::allocator<int>{});
  std::vector const values{3, 1, 4, 1, 5};
  for (std::size_t r = 0; r <= values.size(); ++r) {
    int const expected = std::accumulate(values.begin(), values.begin() + r, 0);
    CHECK(explicit_type.prefix_sum(r) == expected);
    CHECK(with_container_args.prefix_sum(r) == expected);
  }
}

TEST_CASE("cumsum deduces its type from iterators")
{
  std::vector const values{3, 1, 4, 1, 5};
  yk::cp_library::cumsum const deduced(values.begin(), values.end());
  STATIC_CHECK(std::is_same_v<decltype(deduced), yk::cp_library::cumsum<int> const>);
  yk::cp_library::cumsum const with_op(values.begin(), values.end(), std::multiplies<int>{});
  STATIC_CHECK(std::is_same_v<decltype(with_op), yk::cp_library::cumsum<int, std::multiplies<int>> const>);
}

TEST_CASE("cumsum size counts the elements")
{
  for (std::size_t n = 0; n <= max_size; ++n) {
    auto const values = make_values(n);
    yk::cp_library::cumsum const sums(values.begin(), values.end());
    CHECK(sums.size() == n);
    STATIC_CHECK(noexcept(sums.size()));
  }
  STATIC_CHECK(yk::cp_library::cumsum{3, 1, 4}.size() == 3);
}

TEST_CASE("cumsum prefix_sum folds the half-open prefix")
{
  for (std::size_t n = 0; n <= max_size; ++n) {
    auto const values = make_values(n);
    yk::cp_library::cumsum const sums(values.begin(), values.end());
    for (std::size_t r = 0; r <= n; ++r) CHECK(sums.prefix_sum(r) == std::accumulate(values.begin(), values.begin() + r, 0));
  }
}

TEST_CASE("cumsum over a semigroup folds non-empty prefixes")
{
  for (std::size_t n = 1; n <= max_size; ++n) {
    auto const values = make_values(n);
    yk::cp_library::cumsum<int, maximum> const sums(values.begin(), values.end());
    for (std::size_t r = 1; r <= n; ++r) CHECK(sums.prefix_sum(r) == *std::max_element(values.begin(), values.begin() + r));
  }
}

TEST_CASE("cumsum folds prefixes in array order")
{
  std::string letters;
  for (std::size_t i = 0; i < max_size; ++i) letters += static_cast<char>('a' + i);
  for (std::size_t n = 0; n <= max_size; ++n) {
    std::vector<std::string> values(n);
    for (std::size_t i = 0; i < n; ++i) values[i] = letters.substr(i, 1);
    yk::cp_library::cumsum<std::string, concatenation> const sums(values.begin(), values.end());
    for (std::size_t r = 0; r <= n; ++r) CHECK(sums.prefix_sum(r) == letters.substr(0, r));
  }
}

TEST_CASE("cumsum range_sum folds the half-open range")
{
  for (std::size_t n = 0; n <= max_size; ++n) {
    auto const values = make_values(n);
    yk::cp_library::cumsum const sums(values.begin(), values.end());
    for (std::size_t l = 0; l <= n; ++l) {
      for (std::size_t r = l; r <= n; ++r) CHECK(sums.range_sum(l, r) == std::accumulate(values.begin() + l, values.begin() + r, 0));
    }
  }
}

TEST_CASE("cumsum range_sum requires a group, and folds in order over a non-commutative one")
{
  STATIC_CHECK(has_range_sum<yk::cp_library::cumsum<int>>);
  STATIC_CHECK_FALSE(has_range_sum<yk::cp_library::cumsum<int, std::multiplies<int>>>);
  STATIC_CHECK_FALSE(has_range_sum<yk::cp_library::cumsum<int, maximum>>);

  using sums_type = yk::cp_library::cumsum<permutation, permutation_composition>;
  STATIC_CHECK(has_range_sum<sums_type>);

  std::array<permutation, 6> const permutations{{{0, 1, 2}, {1, 0, 2}, {0, 2, 1}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}}};
  for (std::size_t n = 0; n <= max_size; ++n) {
    std::vector<permutation> values(n);
    for (std::size_t i = 0; i < n; ++i) values[i] = permutations[(i * 5 + 1) % permutations.size()];
    sums_type const sums(values.begin(), values.end());
    for (std::size_t l = 0; l <= n; ++l) {
      for (std::size_t r = l; r <= n; ++r) {
        permutation const expected = std::accumulate(values.begin() + l, values.begin() + r, permutation{0, 1, 2}, permutation_composition{});
        CHECK(sums.range_sum(l, r) == expected);
      }
    }
  }
}

TEST_CASE("cumsum requires a container whose size() cannot throw")
{
  STATIC_CHECK(accepted_as_container<std::vector<int>>);
  STATIC_CHECK(accepted_as_container<fixed_capacity_vector<int>>);
  STATIC_CHECK_FALSE(accepted_as_container<vector_with_potentially_throwing_size>);
}

TEST_CASE("cumsum queries are noexcept exactly when what they perform is")
{
  using nothrow_sums = yk::cp_library::cumsum<int, plus_with_noexcept<true>>;
  STATIC_CHECK(noexcept(std::declval<nothrow_sums const&>().prefix_sum(4)));
  STATIC_CHECK(noexcept(std::declval<nothrow_sums const&>().range_sum(1, 3)));

  // prefix_sum only reads a stored prefix, but range_sum combines two.
  using throwing_call_sums = yk::cp_library::cumsum<int, plus_with_noexcept<false>>;
  STATIC_CHECK(noexcept(std::declval<throwing_call_sums const&>().prefix_sum(4)));
  STATIC_CHECK_FALSE(noexcept(std::declval<throwing_call_sums const&>().range_sum(1, 3)));

  using throwing_identity_sums = yk::cp_library::cumsum<int, plus_with_noexcept<true, false>>;
  STATIC_CHECK_FALSE(noexcept(std::declval<throwing_identity_sums const&>().prefix_sum(4)));
  STATIC_CHECK_FALSE(noexcept(std::declval<throwing_identity_sums const&>().range_sum(1, 3)));

  // Without an identity element, prefix_sum never queries one.
  STATIC_CHECK_FALSE(yk::cats::is_nothrow_identity_element<maximum, int>::value);
  STATIC_CHECK(noexcept(std::declval<yk::cp_library::cumsum<int, maximum> const&>().prefix_sum(4)));

  using throwing_copy_sums = yk::cp_library::cumsum<throwing_copy_construction, add_values>;
  STATIC_CHECK_FALSE(noexcept(std::declval<throwing_copy_sums const&>().prefix_sum(4)));
  STATIC_CHECK_FALSE(noexcept(std::declval<throwing_copy_sums const&>().range_sum(1, 3)));

  nothrow_sums const sums{3, 1, 4};
  CHECK(sums.prefix_sum(2) == 4);
  CHECK(sums.range_sum(1, 3) == 5);
}

TEST_CASE("cumsum constructors are noexcept exactly when what they perform is")
{
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<yk::cp_library::cumsum<int>, std::initializer_list<int>>);

  using nothrow_sums = yk::cp_library::cumsum<int, plus_with_noexcept<true>, fixed_capacity_vector<int>>;
  STATIC_CHECK(std::is_nothrow_constructible_v<nothrow_sums, std::initializer_list<int>>);
  STATIC_CHECK(std::is_nothrow_constructible_v<nothrow_sums, int const*, int const*>);

  // Building combines elements, but never queries the identity element.
  using throwing_call_sums = yk::cp_library::cumsum<int, plus_with_noexcept<false>, fixed_capacity_vector<int>>;
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<throwing_call_sums, std::initializer_list<int>>);
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<throwing_call_sums, int const*, int const*>);

  using throwing_identity_sums = yk::cp_library::cumsum<int, plus_with_noexcept<true, false>, fixed_capacity_vector<int>>;
  STATIC_CHECK(std::is_nothrow_constructible_v<throwing_identity_sums, std::initializer_list<int>>);

  using throwing_op_move_sums = yk::cp_library::cumsum<int, plus_with_throwing_move, fixed_capacity_vector<int>>;
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<throwing_op_move_sums, std::initializer_list<int>>);

  std::array const values{3, 1, 4};
  CHECK(nothrow_sums{3, 1, 4}.prefix_sum(3) == 8);
  CHECK(nothrow_sums(values.begin(), values.end()).prefix_sum(2) == 4);
}

TEST_CASE("cumsum is usable in constant expressions")
{
  STATIC_CHECK([] {
    std::array const values{3, 1, 4, 1, 5};
    yk::cp_library::cumsum const sums(values.begin(), values.end());
    return sums.prefix_sum(0) == 0 && sums.prefix_sum(3) == 8 && sums.range_sum(1, 4) == 6;
  }());
}
