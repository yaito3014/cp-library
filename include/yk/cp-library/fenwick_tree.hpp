#ifndef YK_CP_LIBRARY_FENWICK_TREE_HPP
#define YK_CP_LIBRARY_FENWICK_TREE_HPP

#include <yk/cp-library/detail/hardening.hpp>

#include <yk/cats.hpp>

#include <bit>
#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>
#include <vector>

#include <cstddef>

namespace yk::cp_library {

namespace detail {

// What qualifies as an input iterator for a container's (first, last) constructor ([container.reqmts]):
// iterator_traits takes a declared category, or falls back to the structural Cpp17InputIterator check ([iterator.traits]).
template<class I>
concept qualifies_as_input_iterator = requires { typename std::iterator_traits<I>::iterator_category; }
                                      && std::derived_from<typename std::iterator_traits<I>::iterator_category, std::input_iterator_tag>;

}  // namespace detail

template<class T, class Op = std::plus<T>, class Container = std::vector<T>>
  requires yk::cats::satisfies<Op, T, yk::cats::structures::monoid>::value
class fenwick_tree {
public:
  using value_type = T;
  using size_type = std::size_t;

  template<class... Args>
  constexpr explicit fenwick_tree(size_type n, Op op = {}, Args&&... args) noexcept(nothrow_take_op_ && nothrow_fill_<Args...>)
      : op_(std::move(op)), c(n, yk::cats::identity_element<T>(op_), std::forward<Args>(args)...)
  {
  }

  // A parameter pack has no default argument, so container arguments take the overload below: an initializer-list
  // constructor's other parameters must all have one ([dcl.init.list]).
  constexpr fenwick_tree(std::initializer_list<T> il, Op op = {}) noexcept(
      nothrow_take_op_ && std::is_nothrow_constructible_v<Container, std::initializer_list<T>&> && nothrow_build_
  )
      : op_(std::move(op)), c(il)
  {
    build();
  }

  template<class Arg, class... Args>
  constexpr fenwick_tree(std::initializer_list<T> il, Op op, Arg&& arg, Args&&... args) noexcept(
      nothrow_take_op_ && std::is_nothrow_constructible_v<Container, std::initializer_list<T>&, Arg, Args...> && nothrow_build_
  )
      : op_(std::move(op)), c(il, std::forward<Arg>(arg), std::forward<Args>(args)...)
  {
    build();
  }

  template<detail::qualifies_as_input_iterator InputIterator, class... Args>
  constexpr fenwick_tree(InputIterator first, InputIterator last, Op op = {}, Args&&... args) noexcept(
      nothrow_take_op_ && std::is_nothrow_constructible_v<Container, InputIterator&, InputIterator&, Args...> && nothrow_build_
  )
      : op_(std::move(op)), c(first, last, std::forward<Args>(args)...)
  {
    build();
  }

  template<std::ranges::input_range R, class... Args>
  constexpr fenwick_tree(std::from_range_t fr, R&& r, Op op = {}, Args&&... args) noexcept(
      nothrow_take_op_ && std::is_nothrow_constructible_v<Container, std::from_range_t&, R, Args...> && nothrow_build_
  )
      : op_(std::move(op)), c(fr, std::forward<R>(r), std::forward<Args>(args)...)
  {
    build();
  }

  [[nodiscard]] constexpr size_type size() const noexcept(nothrow_size_) { return c.size(); }

  [[nodiscard]] constexpr bool empty() const noexcept(nothrow_empty_) { return c.empty(); }

  [[nodiscard]] constexpr T prefix_sum(size_type r) const noexcept(nothrow_size_ && nothrow_identity_ && nothrow_prepend_to_local_ && nothrow_return_local_)
  {
    YK_CP_LIBRARY_HARDENED_PRECONDITION(r <= size());
    T result = yk::cats::identity_element<T>(op_);
    for (; r > 0; r -= least_significant_bit(r)) {
      // Nodes are visited right to left, so each one is combined on the left.
      result = std::invoke(op_, c[r - 1], result);
    }
    return result;
  }

  // prefix_sum(r) is prefix_sum(l) followed by the range, so the inverse is combined on the left.
  [[nodiscard]] constexpr T range_sum(size_type l, size_type r) const noexcept(nothrow_size_ && nothrow_difference_of_prefixes_)
    requires yk::cats::satisfies<Op, T, yk::cats::structures::group>::value
  {
    YK_CP_LIBRARY_HARDENED_PRECONDITION(l <= r && r <= size());
    return std::invoke(op_, yk::cats::inverse(op_, prefix_sum(l)), prefix_sum(r));
  }

  [[nodiscard]] constexpr T get(size_type i) const noexcept(nothrow_size_ && nothrow_difference_of_prefixes_)
    requires yk::cats::satisfies<Op, T, yk::cats::structures::group>::value
  {
    YK_CP_LIBRARY_HARDENED_PRECONDITION(i < size());
    return range_sum(i, i + 1);
  }

  // Returns the largest r such that pred(prefix_sum(r)) holds.
  // Requires pred(prefix_sum(0)) to hold, and pred(prefix_sum(r)) never to turn from false back to true as r grows.
  template<class Pred>
    requires std::predicate<Pred&, T const&>
  [[nodiscard]] constexpr size_type max_right(Pred pred) const noexcept(
      nothrow_identity_ && nothrow_size_ && nothrow_combine_into_new_ && nothrow_test_<Pred> && nothrow_replace_local_
  )
  {
    size_type r = 0;
    T acc = yk::cats::identity_element<T>(op_);
    for (size_type step = std::bit_floor(c.size()); step > 0; step >>= 1) {
      if (r + step > c.size()) continue;
      // r is a multiple of 2 * step here, so node r + step covers exactly (r, r + step].
      // Direct-initialized, which is what nothrow_combine_into_new_ models.
      T next(std::invoke(op_, acc, c[r + step - 1]));
      if (std::invoke(pred, std::as_const(next))) {
        r += step;
        acc = std::move(next);
      }
    }
    return r;
  }

  // A node covering i also covers elements after i, so value is appended past them, which is correct only if it commutes.
  constexpr void apply(size_type i, T const& value) noexcept(nothrow_size_ && nothrow_append_to_node_)
    requires yk::cats::satisfies<Op, T, yk::cats::structures::commutative_monoid>::value
  {
    YK_CP_LIBRARY_HARDENED_PRECONDITION(i < size());
    for (size_type k = i + 1; k <= size(); k += least_significant_bit(k)) {
      c[k - 1] = std::invoke(op_, c[k - 1], value);
    }
  }

  constexpr void set(size_type i, T const& value) noexcept(nothrow_size_ && nothrow_replace_element_)
    requires yk::cats::satisfies<Op, T, yk::cats::structures::commutative_group>::value
  {
    YK_CP_LIBRARY_HARDENED_PRECONDITION(i < size());
    apply(i, std::invoke(op_, yk::cats::inverse(op_, get(i)), value));
  }

private:
  [[nodiscard]] static constexpr size_type least_significant_bit(size_type x) noexcept { return x & (~x + 1); }

  constexpr void build() noexcept(nothrow_build_)
  {
    for (size_type p = 1; p <= size(); ++p) {
      // The children of node p are visited right to left, so each one is combined on the left.
      for (size_type j = p - 1; j > p - least_significant_bit(p); j -= least_significant_bit(j)) {
        c[p - 1] = std::invoke(op_, c[j - 1], c[p - 1]);
      }
    }
  }

  // Whether each step the members above perform can throw. Each is written in the step's own constness and value
  // category, so that the noexcept-specifiers stay exact.

  // op_(std::move(op)) in every constructor.
  static constexpr bool nothrow_take_op_ = std::is_nothrow_move_constructible_v<Op>;

  // c(n, identity_element<T>(op_), args...) in the size constructor. The identity element is passed as a prvalue,
  // as in the constructor, so no move of it is counted.
  template<class... Args>
  static constexpr bool nothrow_fill_ =
      noexcept(Container(std::declval<size_type&>(), yk::cats::identity_element<T>(std::declval<Op&>()), std::declval<Args>()...));

  // size(), which hardened preconditions call too. Counted whether or not hardening is enabled, so that the
  // noexcept-specifiers do not depend on it.
  static constexpr bool nothrow_size_ = noexcept(std::declval<Container const&>().size());
  static constexpr bool nothrow_empty_ = noexcept(std::declval<Container const&>().empty());
  static constexpr bool nothrow_identity_ = yk::cats::is_nothrow_identity_element<Op, T>::value;

  // result = op_(c[k], result) in prefix_sum.
  static constexpr bool nothrow_prepend_to_local_ =
      noexcept(std::declval<T&>() = std::invoke(std::declval<Op const&>(), std::declval<Container const&>()[0], std::declval<T&>()));

  // Returning result from prefix_sum, which may move it, and destroying it.
  static constexpr bool nothrow_return_local_ = std::is_nothrow_move_constructible_v<T> && std::is_nothrow_destructible_v<T>;

  // op_(inverse(op_, prefix_sum(l)), prefix_sum(r)) in range_sum.
  static constexpr bool nothrow_difference_of_prefixes_ = noexcept(std::invoke(
      std::declval<Op const&>(), yk::cats::inverse(std::declval<Op const&>(), std::declval<fenwick_tree const&>().prefix_sum(0)),
      std::declval<fenwick_tree const&>().prefix_sum(0)
  ));

  // T next(op_(acc, c[k])) in max_right.
  static constexpr bool nothrow_combine_into_new_ =
      noexcept(static_cast<T>(std::invoke(std::declval<Op const&>(), std::declval<T&>(), std::declval<Container const&>()[0])));

  // if (pred(std::as_const(next))) in max_right.
  template<class Pred>
  static constexpr bool nothrow_test_ = noexcept(static_cast<bool>(std::invoke(std::declval<Pred&>(), std::declval<T const&>())));

  // acc = std::move(next) in max_right, and destroying both.
  static constexpr bool nothrow_replace_local_ = std::is_nothrow_move_assignable_v<T> && std::is_nothrow_destructible_v<T>;

  // c[k] = op_(c[k], value) in apply.
  static constexpr bool nothrow_append_to_node_ =
      noexcept(std::declval<Container&>()[0] = std::invoke(std::declval<Op&>(), std::declval<Container&>()[0], std::declval<T const&>()));

  // apply(i, op_(inverse(op_, get(i)), value)) in set.
  static constexpr bool nothrow_replace_element_ = noexcept(std::declval<fenwick_tree&>().apply(
      0, std::invoke(std::declval<Op&>(), yk::cats::inverse(std::declval<Op&>(), std::declval<fenwick_tree const&>().get(0)), std::declval<T const&>())
  ));

  // c[p] = op_(c[j], c[p]) in build.
  static constexpr bool nothrow_prepend_to_node_ =
      noexcept(std::declval<Container&>()[0] = std::invoke(std::declval<Op&>(), std::declval<Container&>()[0], std::declval<Container&>()[0]));

  static constexpr bool nothrow_build_ = nothrow_size_ && nothrow_prepend_to_node_;

private:
  // Declared before c: the size constructor initializes c from op_.
  [[no_unique_address]] Op op_;

protected:
  Container c;
};

template<detail::qualifies_as_input_iterator InputIterator, class Op = std::plus<typename std::iterator_traits<InputIterator>::value_type>, class... Args>
fenwick_tree(InputIterator, InputIterator, Op = {}, Args&&...) -> fenwick_tree<typename std::iterator_traits<InputIterator>::value_type, Op>;

template<std::ranges::input_range R, class Op = std::plus<std::ranges::range_value_t<R>>, class... Args>
fenwick_tree(std::from_range_t, R&&, Op = {}, Args&&...) -> fenwick_tree<std::ranges::range_value_t<R>, Op>;

}  // namespace yk::cp_library

#endif  // YK_CP_LIBRARY_FENWICK_TREE_HPP
