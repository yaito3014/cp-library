// Each case violates one hardened precondition, or none for the "boundaries" ones. Hardening is forced on for this
// program, and the container checks nothing itself, so an abort can only come from the data structure's own checks.

#include <yk/cp-library/cumsum.hpp>
#include <yk/cp-library/fenwick_tree.hpp>

#include <yk/cats.hpp>

#include <cstddef>
#include <cstdlib>
#include <functional>
#include <initializer_list>
#include <string_view>
#include <type_traits>

namespace {

constexpr std::size_t capacity = 8;

template<class T>
struct unchecked_vector {
  T elements[capacity] = {};
  std::size_t count = 0;

  constexpr unchecked_vector(std::initializer_list<T> il) noexcept
  {
    for (T const& x : il) elements[count++] = x;
  }

  constexpr std::size_t size() const noexcept { return count; }
  constexpr bool empty() const noexcept { return count == 0; }
  constexpr T& operator[](std::size_t i) noexcept { return elements[i]; }
  constexpr T const& operator[](std::size_t i) const noexcept { return elements[i]; }
};

// Declared only a commutative semigroup, so it has no identity element for an empty prefix.
struct maximum {
  constexpr int operator()(int a, int b) const noexcept { return a < b ? b : a; }
};

}  // namespace

template<>
struct yk::cats::operation_laws<maximum, int, yk::cats::instances::strict>
    : std::integral_constant<yk::cats::law_set, yk::cats::structures::commutative_semigroup> {};

namespace {

int run_fenwick_tree(std::string_view name)
{
  yk::cp_library::fenwick_tree<int, std::plus<int>, unchecked_vector<int>> tree{3, 1, 4};
  int sink = 0;

  if (name == "boundaries") {
    sink += tree.prefix_sum(3) + tree.range_sum(3, 3) + tree.range_sum(0, 3) + tree.get(2);
    tree.apply(2, 1);
    tree.set(2, 5);
    return tree.prefix_sum(3) == 9 ? 0 : 1;
  }
  if (name == "prefix_sum_past_end")
    sink += tree.prefix_sum(4);
  else if (name == "range_sum_reversed")
    sink += tree.range_sum(2, 1);
  else if (name == "range_sum_past_end")
    sink += tree.range_sum(0, 4);
  else if (name == "get_past_end")
    sink += tree.get(3);
  else if (name == "apply_past_end")
    tree.apply(3, 1);
  else if (name == "set_past_end")
    tree.set(3, 1);
  else
    return 2;

  // Reaching here means the violation went unchecked.
  static_cast<void>(sink);
  return 1;
}

int run_cumsum(std::string_view name)
{
  yk::cp_library::cumsum<int, std::plus<int>, unchecked_vector<int>> const sums{3, 1, 4};
  yk::cp_library::cumsum<int, maximum, unchecked_vector<int>> const maxima{3, 1, 4};
  int sink = 0;

  if (name == "boundaries") {
    sink += sums.prefix_sum(0) + sums.prefix_sum(3) + sums.range_sum(3, 3) + sums.range_sum(0, 3) + maxima.prefix_sum(1) + maxima.prefix_sum(3);
    return sums.prefix_sum(3) == 8 && maxima.prefix_sum(3) == 4 ? 0 : 1;
  }
  if (name == "prefix_sum_past_end")
    sink += sums.prefix_sum(4);
  else if (name == "prefix_sum_empty_without_identity")
    sink += maxima.prefix_sum(0);
  else if (name == "range_sum_reversed")
    sink += sums.range_sum(2, 1);
  else if (name == "range_sum_past_end")
    sink += sums.range_sum(0, 4);
  else
    return 2;

  // Reaching here means the violation went unchecked.
  static_cast<void>(sink);
  return 1;
}

}  // namespace

// Takes the case as "<data structure>.<case>".
int main(int argc, char** argv)
{
#ifdef _WIN32
  // An abort otherwise shows a message box or files an error report, which stalls an unattended run.
  _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
  if (argc != 2) return 2;
  std::string_view const name = argv[1];
  std::size_t const dot = name.find('.');
  if (dot == std::string_view::npos) return 2;
  std::string_view const structure = name.substr(0, dot);
  std::string_view const case_name = name.substr(dot + 1);

  if (structure == "fenwick_tree") return run_fenwick_tree(case_name);
  if (structure == "cumsum") return run_cumsum(case_name);
  return 2;
}
