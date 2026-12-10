// Each case violates one hardened precondition, or none for "boundaries". Hardening is forced on for this program,
// and the container checks nothing itself, so an abort can only come from the tree's own checks.

#include <yk/cp-library/fenwick_tree.hpp>

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <string_view>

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

using tree_type = yk::cp_library::fenwick_tree<int, std::plus<int>, unchecked_vector<int>>;

}  // namespace

int main(int argc, char** argv)
{
  if (argc != 2) return 2;
  std::string_view const name = argv[1];
  tree_type tree{3, 1, 4};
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
