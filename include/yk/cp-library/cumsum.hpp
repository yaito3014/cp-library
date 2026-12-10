#ifndef YK_CP_LIBRARY_CUMSUM_HPP
#define YK_CP_LIBRARY_CUMSUM_HPP

#include <yk/cp-library/detail/core.hpp>
#include <yk/cp-library/detail/hardening.hpp>

#include <yk/cats.hpp>

#include <functional>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>
#include <vector>

#include <cstddef>

namespace yk::cp_library {

// Container's size() must not throw, so that the hardened preconditions, which call it, leave every noexcept-specifier
// the same whether or not hardening is enabled.
template<class T, class Op = std::plus<T>, class Container = std::vector<T>>
  requires yk::cats::satisfies<Op, T, yk::cats::structures::semigroup>::value && (noexcept(std::declval<Container const&>().size()))
class cumsum {
public:
  using value_type = T;
  using size_type = std::size_t;

  // A parameter pack has no default argument, so container arguments take the overload below: an initializer-list
  // constructor's other parameters must all have one ([dcl.init.list]).
  constexpr cumsum(std::initializer_list<T> il, Op op = {}) noexcept(
      nothrow_take_op_ && std::is_nothrow_constructible_v<Container, std::initializer_list<T>&> && nothrow_build_
  )
      : op_(std::move(op)), c(il)
  {
    build();
  }

  template<class Arg, class... Args>
  constexpr cumsum(std::initializer_list<T> il, Op op, Arg&& arg, Args&&... args) noexcept(
      nothrow_take_op_ && std::is_nothrow_constructible_v<Container, std::initializer_list<T>&, Arg, Args...> && nothrow_build_
  )
      : op_(std::move(op)), c(il, std::forward<Arg>(arg), std::forward<Args>(args)...)
  {
    build();
  }

  template<detail::qualifies_as_input_iterator InputIterator, class... Args>
  constexpr cumsum(InputIterator first, InputIterator last, Op op = {}, Args&&... args) noexcept(
      nothrow_take_op_ && std::is_nothrow_constructible_v<Container, InputIterator&, InputIterator&, Args...> && nothrow_build_
  )
      : op_(std::move(op)), c(first, last, std::forward<Args>(args)...)
  {
    build();
  }

  [[nodiscard]] constexpr size_type size() const noexcept { return c.size(); }

  // Without an identity element, an empty prefix has no value, so r must be positive.
  [[nodiscard]] constexpr T prefix_sum(size_type r) const noexcept(nothrow_read_prefix_ && (!has_identity_ || nothrow_identity_))
  {
    YK_CP_LIBRARY_HARDENED_PRECONDITION((has_identity_ || r > 0) && r <= size());
    if constexpr (has_identity_) {
      if (r == 0) return yk::cats::identity_element<T>(op_);
    }
    return c[r - 1];
  }

  // prefix_sum(r) is prefix_sum(l) followed by the range, so the inverse is combined on the left.
  [[nodiscard]] constexpr T range_sum(size_type l, size_type r) const noexcept(nothrow_difference_of_prefixes_<>)
    requires yk::cats::satisfies<Op, T, yk::cats::structures::group>::value
  {
    YK_CP_LIBRARY_HARDENED_PRECONDITION(l <= r && r <= size());
    return std::invoke(op_, yk::cats::inverse(op_, prefix_sum(l)), prefix_sum(r));
  }

private:
  // Turns the elements into inclusive prefixes, each prefix combined on the left of the next element.
  constexpr void build() noexcept(nothrow_build_)
  {
    for (size_type i = 1; i < size(); ++i) c[i] = std::invoke(op_, c[i - 1], c[i]);
  }

  // Whether each step the members above perform can throw. Each is written in the step's own constness and value
  // category, so that the noexcept-specifiers stay exact.

  // op_(std::move(op)) in every constructor.
  static constexpr bool nothrow_take_op_ = std::is_nothrow_move_constructible_v<Op>;

  // c[i] = op_(c[i - 1], c[i]) in build.
  static constexpr bool nothrow_build_ =
      noexcept(std::declval<Container&>()[0] = std::invoke(std::declval<Op&>(), std::declval<Container&>()[0], std::declval<Container&>()[0]));

  static constexpr bool has_identity_ = yk::cats::satisfies<Op, T, yk::cats::structures::monoid>::value;
  static constexpr bool nothrow_identity_ = yk::cats::is_nothrow_identity_element<Op, T>::value;

  // return c[r - 1] in prefix_sum, which copy-initializes the result from the stored prefix.
  static constexpr bool nothrow_read_prefix_ =
      noexcept(std::declval<Container const&>()[0]) && std::is_nothrow_convertible_v<decltype(std::declval<Container const&>()[0]), T>;

  // op_(inverse(op_, prefix_sum(l)), prefix_sum(r)) in range_sum.
  // A template, so that the initializer is instantiated only when used ([temp.inst]): MSVC instantiates a static data
  // member's initializer with the class, where the class is incomplete and the operation may lack an inverse.
  template<class = void>
  static constexpr bool nothrow_difference_of_prefixes_ = noexcept(std::invoke(
      std::declval<Op const&>(), yk::cats::inverse(std::declval<Op const&>(), std::declval<cumsum const&>().prefix_sum(0)),
      std::declval<cumsum const&>().prefix_sum(0)
  ));

private:
  [[no_unique_address]] Op op_;

protected:
  Container c;
};

template<detail::qualifies_as_input_iterator InputIterator, class Op = std::plus<typename std::iterator_traits<InputIterator>::value_type>, class... Args>
cumsum(InputIterator, InputIterator, Op = {}, Args&&...) -> cumsum<typename std::iterator_traits<InputIterator>::value_type, Op>;

}  // namespace yk::cp_library

#endif  // YK_CP_LIBRARY_CUMSUM_HPP
