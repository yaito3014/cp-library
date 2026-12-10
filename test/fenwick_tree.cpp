#include <catch2/catch_test_macros.hpp>

#include <yk/cp-library/fenwick_tree.hpp>

#include <array>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <numeric>
#include <ranges>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include <cstddef>

namespace {

// Sizes up to 16 cover the empty tree and every node shape up to a full power-of-two tree.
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

  constexpr fixed_capacity_vector(std::size_t n, T const& value) noexcept : count(n)
  {
    for (std::size_t i = 0; i < n; ++i) elements[i] = value;
  }

  template<class InputIterator>
  constexpr fixed_capacity_vector(InputIterator first, InputIterator last) noexcept
  {
    for (; first != last; ++first) elements[count++] = *first;
  }

  constexpr fixed_capacity_vector(std::initializer_list<T> il) noexcept : fixed_capacity_vector(il.begin(), il.end()) {}

#ifdef __cpp_lib_ranges_to_container
  template<class R>
  constexpr fixed_capacity_vector(std::from_range_t, R&& r) noexcept : fixed_capacity_vector(std::ranges::begin(r), std::ranges::end(r))
  {
  }
#endif

  constexpr std::size_t size() const noexcept { return count; }
  constexpr bool empty() const noexcept { return count == 0; }
  constexpr T& operator[](std::size_t i) noexcept { return elements[i]; }
  constexpr T const& operator[](std::size_t i) const noexcept { return elements[i]; }
};

template<class Tree>
concept has_range_sum = requires(Tree const& t) { t.range_sum(0, 0); };

template<class Tree>
concept has_apply = requires(Tree& t, typename Tree::value_type const& value) { t.apply(0, value); };

template<class Tree>
concept has_get = requires(Tree const& t) { t.get(0); };

template<class Tree>
concept has_set = requires(Tree& t, typename Tree::value_type const& value) { t.set(0, value); };

template<class T, class Op>
concept fenwick_tree_instantiable = requires { typename yk::cp_library::fenwick_tree<T, Op>; };

template<class Container>
concept accepted_as_container = requires { typename yk::cp_library::fenwick_tree<int, std::plus<int>, Container>; };

// Never throws, but its size() is not declared noexcept.
struct vector_with_potentially_throwing_size : fixed_capacity_vector<int> {
  using fixed_capacity_vector<int>::fixed_capacity_vector;
  constexpr std::size_t size() const { return count; }
};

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

// Only move construction can throw. Of the tree's queries, only prefix_sum may do it, when returning its local.
struct throwing_move_construction {
  int value;
  explicit throwing_move_construction(int v) noexcept : value(v) {}
  throwing_move_construction(throwing_move_construction const&) noexcept = default;
  throwing_move_construction(throwing_move_construction&& other) noexcept(false) : value(other.value) {}
  throwing_move_construction& operator=(throwing_move_construction const&) noexcept = default;
  throwing_move_construction& operator=(throwing_move_construction&&) noexcept = default;
};

struct add_values {
  throwing_move_construction operator()(throwing_move_construction const& a, throwing_move_construction const& b) const noexcept
  {
    return throwing_move_construction(a.value + b.value);
  }
  throwing_move_construction query(yk::cats::identity_element_t<throwing_move_construction>) const noexcept { return throwing_move_construction(0); }
};

}  // namespace

template<>
struct yk::cats::operation_laws<add_values, throwing_move_construction, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::commutative_monoid> {};

template<>
struct yk::cats::operation_laws<concatenation, std::string, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::monoid> {};

template<>
struct yk::cats::operation_laws<maximum, int, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::commutative_semigroup> {};

template<>
struct yk::cats::operation_laws<permutation_composition, permutation, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::group> {};

template<>
struct yk::cats::operation_laws<plus_with_throwing_move, int, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::commutative_group> {};

template<bool NothrowCall, bool NothrowIdentity>
struct yk::cats::operation_laws<plus_with_noexcept<NothrowCall, NothrowIdentity>, int, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::commutative_group> {};

TEST_CASE("fenwick_tree")
{
  yk::cp_library::fenwick_tree foo{3, 1, 4, 1, 5};
  std::vector vec{3, 1, 4, 1, 5};
  yk::cp_library::fenwick_tree bar(vec.begin(), vec.end());
#ifdef __cpp_lib_containers_ranges
  yk::cp_library::fenwick_tree baz(std::from_range, vec);
#endif
}

TEST_CASE("fenwick_tree prefix_sum folds the half-open prefix")
{
  for (std::size_t n = 0; n <= max_size; ++n) {
    auto const values = make_values(n);
    yk::cp_library::fenwick_tree const from_iterators(values.begin(), values.end());
#ifdef __cpp_lib_containers_ranges
    yk::cp_library::fenwick_tree const from_range(std::from_range, values);
#endif
    for (std::size_t r = 0; r <= n; ++r) {
      int const expected = std::accumulate(values.begin(), values.begin() + r, 0);
      CHECK(from_iterators.prefix_sum(r) == expected);
#ifdef __cpp_lib_containers_ranges
      CHECK(from_range.prefix_sum(r) == expected);
#endif
    }
  }
}

TEST_CASE("fenwick_tree built from an initializer_list")
{
  yk::cp_library::fenwick_tree const deduced{3, 1, 4, 1, 5};
  yk::cp_library::fenwick_tree<int> const explicit_type{3, 1, 4, 1, 5};
  yk::cp_library::fenwick_tree<int> const with_container_args({3, 1, 4, 1, 5}, std::plus<int>{}, std::allocator<int>{});
  std::vector const values{3, 1, 4, 1, 5};
  for (std::size_t r = 0; r <= values.size(); ++r) {
    int const expected = std::accumulate(values.begin(), values.begin() + r, 0);
    CHECK(deduced.prefix_sum(r) == expected);
    CHECK(explicit_type.prefix_sum(r) == expected);
    CHECK(with_container_args.prefix_sum(r) == expected);
  }
}

TEST_CASE("fenwick_tree iterator constructor accepts only Cpp17InputIterators")
{
  STATIC_CHECK_FALSE(std::is_constructible_v<yk::cp_library::fenwick_tree<int>, int, int>);

  using cxx20_only_iterator = std::ranges::iterator_t<std::ranges::istream_view<int>>;
  STATIC_CHECK(std::input_iterator<cxx20_only_iterator>);
  STATIC_CHECK_FALSE(std::is_constructible_v<yk::cp_library::fenwick_tree<int>, cxx20_only_iterator, cxx20_only_iterator>);

  std::istringstream input("3 1 4 1 5");
  std::istream_iterator<int> const first(input), last;
  yk::cp_library::fenwick_tree<int> const tree(first, last);
  std::vector const values{3, 1, 4, 1, 5};
  REQUIRE(tree.size() == values.size());
  for (std::size_t r = 0; r <= values.size(); ++r) {
    CHECK(tree.prefix_sum(r) == std::accumulate(values.begin(), values.begin() + r, 0));
  }
}

TEST_CASE("fenwick_tree constructed with a size holds identity elements")
{
  STATIC_CHECK_FALSE(std::is_convertible_v<std::size_t, yk::cp_library::fenwick_tree<int>>);

  CHECK(yk::cp_library::fenwick_tree<int>(0).empty());

  for (std::size_t n = 1; n <= max_size; ++n) {
    yk::cp_library::fenwick_tree<int> tree(n);
    CHECK_FALSE(tree.empty());
    CHECK(tree.size() == n);
    for (std::size_t r = 0; r <= n; ++r) CHECK(tree.prefix_sum(r) == 0);

    std::vector<int> values(n);
    for (std::size_t i = 0; i < n; ++i) {
      tree.apply(i, static_cast<int>(i) + 1);
      values[i] = static_cast<int>(i) + 1;
    }
    for (std::size_t r = 0; r <= n; ++r) {
      CHECK(tree.prefix_sum(r) == std::accumulate(values.begin(), values.begin() + r, 0));
    }
  }

  yk::cp_library::fenwick_tree<int, std::multiplies<int>> const product(5);
  CHECK(product.prefix_sum(5) == 1);
}

TEST_CASE("fenwick_tree apply combines the value into one element")
{
  for (std::size_t n = 1; n <= max_size; ++n) {
    auto values = make_values(n);
    yk::cp_library::fenwick_tree tree(values.begin(), values.end());
    for (std::size_t i = 0; i < n; ++i) {
      int const delta = static_cast<int>(i) * 3 - 4;
      tree.apply(i, delta);
      values[i] += delta;
      for (std::size_t r = 0; r <= n; ++r) {
        CHECK(tree.prefix_sum(r) == std::accumulate(values.begin(), values.begin() + r, 0));
      }
    }
  }
}

TEST_CASE("fenwick_tree range_sum folds the half-open range")
{
  for (std::size_t n = 0; n <= max_size; ++n) {
    auto const values = make_values(n);
    yk::cp_library::fenwick_tree const tree(values.begin(), values.end());
    for (std::size_t l = 0; l <= n; ++l) {
      for (std::size_t r = l; r <= n; ++r) {
        CHECK(tree.range_sum(l, r) == std::accumulate(values.begin() + l, values.begin() + r, 0));
      }
    }
  }
}

TEST_CASE("fenwick_tree get returns one element")
{
  for (std::size_t n = 0; n <= max_size; ++n) {
    auto const values = make_values(n);
    yk::cp_library::fenwick_tree const tree(values.begin(), values.end());
    for (std::size_t i = 0; i < n; ++i) CHECK(tree.get(i) == values[i]);
  }
}

TEST_CASE("fenwick_tree set replaces one element")
{
  for (std::size_t n = 1; n <= max_size; ++n) {
    auto values = make_values(n);
    yk::cp_library::fenwick_tree tree(values.begin(), values.end());
    for (std::size_t i = 0; i < n; ++i) {
      int const value = static_cast<int>(i) * 3 - 4;
      tree.set(i, value);
      values[i] = value;
      CHECK(tree.get(i) == value);
      for (std::size_t r = 0; r <= n; ++r) {
        CHECK(tree.prefix_sum(r) == std::accumulate(values.begin(), values.begin() + r, 0));
      }
    }
  }
}

TEST_CASE("fenwick_tree max_right finds the longest prefix satisfying a monotone predicate")
{
  for (std::size_t n = 0; n <= max_size; ++n) {
    // Nonnegative values with zeros, so prefix sums are nondecreasing and have flat runs.
    std::vector<int> values(n);
    for (std::size_t i = 0; i < n; ++i) values[i] = static_cast<int>(i * 7 % 4);
    yk::cp_library::fenwick_tree const tree(values.begin(), values.end());
    CHECK(tree.size() == n);

    int const total = std::accumulate(values.begin(), values.end(), 0);
    for (int x = 0; x <= total + 1; ++x) {
      std::size_t expected = 0;
      while (expected < n && std::accumulate(values.begin(), values.begin() + expected + 1, 0) <= x) ++expected;
      CHECK(tree.max_right([x](int s) { return s <= x; }) == expected);
    }
  }
}

TEST_CASE("fenwick_tree folds prefixes in array order")
{
  std::string letters;
  for (std::size_t i = 0; i < max_size; ++i) letters += static_cast<char>('a' + i);
  for (std::size_t n = 0; n <= max_size; ++n) {
    std::vector<std::string> values(n);
    for (std::size_t i = 0; i < n; ++i) values[i] = letters.substr(i, 1);
    yk::cp_library::fenwick_tree<std::string, concatenation> const tree(values.begin(), values.end());
    for (std::size_t r = 0; r <= n; ++r) CHECK(tree.prefix_sum(r) == letters.substr(0, r));
    CHECK(tree.max_right([&](std::string const& s) { return letters.starts_with(s); }) == n);
  }
}

TEST_CASE("fenwick_tree over a monoid without inverses")
{
  using tree_type = yk::cp_library::fenwick_tree<int, std::multiplies<int>>;
  STATIC_CHECK(has_range_sum<yk::cp_library::fenwick_tree<int>>);
  STATIC_CHECK_FALSE(has_range_sum<tree_type>);
  STATIC_CHECK(has_get<yk::cp_library::fenwick_tree<int>>);
  STATIC_CHECK_FALSE(has_get<tree_type>);
  STATIC_CHECK(has_set<yk::cp_library::fenwick_tree<int>>);
  STATIC_CHECK_FALSE(has_set<tree_type>);

  std::vector values{2, 3, 1, 2, 3, 1, 2};
  tree_type tree(values.begin(), values.end());
  for (std::size_t r = 0; r <= values.size(); ++r) {
    CHECK(tree.prefix_sum(r) == std::accumulate(values.begin(), values.begin() + r, 1, std::multiplies<int>{}));
  }

  tree.apply(2, 3);
  values[2] *= 3;
  for (std::size_t r = 0; r <= values.size(); ++r) {
    CHECK(tree.prefix_sum(r) == std::accumulate(values.begin(), values.begin() + r, 1, std::multiplies<int>{}));
  }
}

TEST_CASE("fenwick_tree requires a monoid, and apply a commutative one")
{
  STATIC_CHECK(fenwick_tree_instantiable<int, std::plus<int>>);
  STATIC_CHECK(has_apply<yk::cp_library::fenwick_tree<int>>);

  STATIC_CHECK(yk::cats::satisfies<concatenation, std::string, yk::cats::structures::monoid>::value);
  STATIC_CHECK_FALSE(yk::cats::satisfies<concatenation, std::string, yk::cats::structures::commutative_magma>::value);
  STATIC_CHECK(fenwick_tree_instantiable<std::string, concatenation>);
  STATIC_CHECK_FALSE(has_apply<yk::cp_library::fenwick_tree<std::string, concatenation>>);

  STATIC_CHECK(yk::cats::satisfies<maximum, int, yk::cats::structures::commutative_semigroup>::value);
  STATIC_CHECK_FALSE(fenwick_tree_instantiable<int, maximum>);
}

TEST_CASE("fenwick_tree range_sum and get over a non-commutative group fold in order")
{
  using tree_type = yk::cp_library::fenwick_tree<permutation, permutation_composition>;
  STATIC_CHECK(has_range_sum<tree_type>);
  STATIC_CHECK(has_get<tree_type>);
  STATIC_CHECK_FALSE(has_apply<tree_type>);
  STATIC_CHECK_FALSE(has_set<tree_type>);

  std::array<permutation, 6> const permutations{{{0, 1, 2}, {1, 0, 2}, {0, 2, 1}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}}};
  for (std::size_t n = 0; n <= max_size; ++n) {
    std::vector<permutation> values(n);
    for (std::size_t i = 0; i < n; ++i) values[i] = permutations[(i * 5 + 1) % permutations.size()];
    tree_type const tree(values.begin(), values.end());
    for (std::size_t l = 0; l <= n; ++l) {
      for (std::size_t r = l; r <= n; ++r) {
        permutation const expected = std::accumulate(values.begin() + l, values.begin() + r, permutation{0, 1, 2}, permutation_composition{});
        CHECK(tree.range_sum(l, r) == expected);
      }
    }
    for (std::size_t i = 0; i < n; ++i) CHECK(tree.get(i) == values[i]);
  }
}

TEST_CASE("fenwick_tree requires a container whose size() cannot throw")
{
  STATIC_CHECK(accepted_as_container<std::vector<int>>);
  STATIC_CHECK(accepted_as_container<fixed_capacity_vector<int>>);
  STATIC_CHECK_FALSE(accepted_as_container<vector_with_potentially_throwing_size>);
}

TEST_CASE("fenwick_tree apply and set are noexcept exactly when what they perform is")
{
  yk::cp_library::fenwick_tree<int, plus_with_noexcept<true>> nothrow_tree(4);
  STATIC_CHECK(noexcept(nothrow_tree.size()));
  STATIC_CHECK(noexcept(nothrow_tree.empty()));
  STATIC_CHECK(noexcept(nothrow_tree.apply(0, 1)));
  STATIC_CHECK(noexcept(nothrow_tree.set(0, 1)));
  nothrow_tree.apply(1, 2);
  nothrow_tree.set(2, 3);
  CHECK(nothrow_tree.prefix_sum(4) == 5);

  yk::cp_library::fenwick_tree<int, plus_with_noexcept<false>> throwing_tree(4);
  STATIC_CHECK_FALSE(noexcept(throwing_tree.apply(0, 1)));
  STATIC_CHECK_FALSE(noexcept(throwing_tree.set(0, 1)));
  throwing_tree.apply(1, 2);
  throwing_tree.set(2, 3);
  CHECK(throwing_tree.prefix_sum(4) == 5);

  // set reads the old element through the identity element, unlike apply.
  yk::cp_library::fenwick_tree<int, plus_with_noexcept<true, false>> throwing_identity_tree(4);
  STATIC_CHECK(noexcept(throwing_identity_tree.apply(0, 1)));
  STATIC_CHECK_FALSE(noexcept(throwing_identity_tree.set(0, 1)));
}

TEST_CASE("fenwick_tree queries are noexcept exactly when what they perform is")
{
  auto const nothrow_pred = [](int s) noexcept { return s < 3; };
  auto const throwing_pred = [](int s) { return s < 3; };

  yk::cp_library::fenwick_tree<int, plus_with_noexcept<true>> const nothrow_tree(4);
  STATIC_CHECK(noexcept(nothrow_tree.prefix_sum(4)));
  STATIC_CHECK(noexcept(nothrow_tree.range_sum(1, 3)));
  STATIC_CHECK(noexcept(nothrow_tree.get(1)));
  STATIC_CHECK(noexcept(nothrow_tree.max_right(nothrow_pred)));
  STATIC_CHECK_FALSE(noexcept(nothrow_tree.max_right(throwing_pred)));

  yk::cp_library::fenwick_tree<int, plus_with_noexcept<false>> const throwing_call_tree(4);
  STATIC_CHECK_FALSE(noexcept(throwing_call_tree.prefix_sum(4)));
  STATIC_CHECK_FALSE(noexcept(throwing_call_tree.range_sum(1, 3)));
  STATIC_CHECK_FALSE(noexcept(throwing_call_tree.get(1)));
  STATIC_CHECK_FALSE(noexcept(throwing_call_tree.max_right(nothrow_pred)));

  yk::cp_library::fenwick_tree<int, plus_with_noexcept<true, false>> const throwing_identity_tree(4);
  STATIC_CHECK_FALSE(noexcept(throwing_identity_tree.prefix_sum(4)));
  STATIC_CHECK_FALSE(noexcept(throwing_identity_tree.range_sum(1, 3)));
  STATIC_CHECK_FALSE(noexcept(throwing_identity_tree.get(1)));
  STATIC_CHECK_FALSE(noexcept(throwing_identity_tree.max_right(nothrow_pred)));

  yk::cp_library::fenwick_tree<throwing_move_construction, add_values> const throwing_move_tree(4);
  STATIC_CHECK_FALSE(noexcept(throwing_move_tree.prefix_sum(4)));
  STATIC_CHECK(noexcept(throwing_move_tree.max_right([](throwing_move_construction const&) noexcept { return true; })));

  CHECK(nothrow_tree.prefix_sum(4) == 0);
  CHECK(nothrow_tree.range_sum(1, 3) == 0);
  CHECK(nothrow_tree.get(1) == 0);
  CHECK(nothrow_tree.max_right(nothrow_pred) == 4);
}

TEST_CASE("fenwick_tree constructors are noexcept exactly when what they perform is")
{
#ifdef __cpp_lib_ranges_to_container
  using array_range = std::array<int, 3> const&;
#endif

  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<yk::cp_library::fenwick_tree<int>, std::size_t>);
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<yk::cp_library::fenwick_tree<int>, std::initializer_list<int>>);

  using nothrow_tree = yk::cp_library::fenwick_tree<int, plus_with_noexcept<true>, fixed_capacity_vector<int>>;
  STATIC_CHECK(std::is_nothrow_constructible_v<nothrow_tree, std::size_t>);
  STATIC_CHECK(std::is_nothrow_constructible_v<nothrow_tree, std::initializer_list<int>>);
  STATIC_CHECK(std::is_nothrow_constructible_v<nothrow_tree, int const*, int const*>);
#ifdef __cpp_lib_ranges_to_container
  STATIC_CHECK(std::is_nothrow_constructible_v<nothrow_tree, std::from_range_t, array_range>);
#endif

  // Building the tree combines elements, but filling it with identity elements does not.
  using throwing_call_tree = yk::cp_library::fenwick_tree<int, plus_with_noexcept<false>, fixed_capacity_vector<int>>;
  STATIC_CHECK(std::is_nothrow_constructible_v<throwing_call_tree, std::size_t>);
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<throwing_call_tree, std::initializer_list<int>>);
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<throwing_call_tree, int const*, int const*>);
#ifdef __cpp_lib_ranges_to_container
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<throwing_call_tree, std::from_range_t, array_range>);
#endif

  using throwing_identity_tree = yk::cp_library::fenwick_tree<int, plus_with_noexcept<true, false>, fixed_capacity_vector<int>>;
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<throwing_identity_tree, std::size_t>);
  STATIC_CHECK(std::is_nothrow_constructible_v<throwing_identity_tree, std::initializer_list<int>>);

  using throwing_op_move_tree = yk::cp_library::fenwick_tree<int, plus_with_throwing_move, fixed_capacity_vector<int>>;
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<throwing_op_move_tree, std::size_t>);
  STATIC_CHECK_FALSE(std::is_nothrow_constructible_v<throwing_op_move_tree, std::initializer_list<int>>);

  std::array const values{3, 1, 4};
#ifdef __cpp_lib_ranges_to_container
  nothrow_tree const tree(std::from_range, values);
  CHECK(tree.prefix_sum(3) == 8);
#endif
  CHECK(nothrow_tree{3, 1, 4}.prefix_sum(2) == 4);
  CHECK(nothrow_tree(values.begin(), values.end()).prefix_sum(1) == 3);
  CHECK(nothrow_tree(3).prefix_sum(3) == 0);
}

TEST_CASE("fenwick_tree is usable in constant expressions")
{
  STATIC_CHECK([] {
    std::array const values{3, 1, 4, 1, 5};
    yk::cp_library::fenwick_tree tree(values.begin(), values.end());
    tree.apply(1, 2);
    return tree.prefix_sum(0) == 0 && tree.prefix_sum(3) == 10 && tree.prefix_sum(5) == 16;
  }());
  STATIC_CHECK([] {
    yk::cp_library::fenwick_tree<int> tree(5);
    tree.apply(2, 4);
    tree.set(3, 1);
    return tree.size() == 5 && tree.prefix_sum(5) == 5 && tree.max_right([](int s) { return s < 4; }) == 2 && tree.get(2) == 4;
  }());
}
