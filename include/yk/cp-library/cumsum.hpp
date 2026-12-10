#ifndef YK_CP_LIBRARY_CUMSUM_HPP
#define YK_CP_LIBRARY_CUMSUM_HPP

#include <yk/cp-library/detail/core.hpp>

#include <yk/cats.hpp>

#include <functional>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <utility>
#include <vector>

#include <cstddef>

namespace yk::cp_library {

template<class T, class Op = std::plus<T>, class Container = std::vector<T>>
  requires yk::cats::satisfies<Op, T, yk::cats::structures::semigroup>::value
class cumsum {
public:
  using value_type = T;
  using size_type = std::size_t;

  // A parameter pack has no default argument, so container arguments take the overload below: an initializer-list
  // constructor's other parameters must all have one ([dcl.init.list]).
  constexpr cumsum(std::initializer_list<T> il, Op op = {}) : op_(std::move(op)), c(il) {}

  template<class Arg, class... Args>
  constexpr cumsum(std::initializer_list<T> il, Op op, Arg&& arg, Args&&... args)
      : op_(std::move(op)), c(il, std::forward<Arg>(arg), std::forward<Args>(args)...)
  {
  }

  template<detail::qualifies_as_input_iterator InputIterator, class... Args>
  constexpr cumsum(InputIterator first, InputIterator last, Op op = {}, Args&&... args) : op_(std::move(op)), c(first, last, std::forward<Args>(args)...)
  {
  }

private:
  [[no_unique_address]] Op op_;

protected:
  Container c;
};

template<detail::qualifies_as_input_iterator InputIterator, class Op = std::plus<typename std::iterator_traits<InputIterator>::value_type>, class... Args>
cumsum(InputIterator, InputIterator, Op = {}, Args&&...) -> cumsum<typename std::iterator_traits<InputIterator>::value_type, Op>;

}  // namespace yk::cp_library

#endif  // YK_CP_LIBRARY_CUMSUM_HPP
