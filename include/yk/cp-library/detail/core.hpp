#ifndef YK_CP_LIBRARY_DETAIL_CORE_HPP
#define YK_CP_LIBRARY_DETAIL_CORE_HPP

#include <concepts>
#include <iterator>

namespace yk::cp_library::detail {

// What qualifies as an input iterator for a container's (first, last) constructor ([container.reqmts]):
// iterator_traits takes a declared category, or falls back to the structural Cpp17InputIterator check ([iterator.traits]).
template<class I>
concept qualifies_as_input_iterator = requires { typename std::iterator_traits<I>::iterator_category; }
                                      && std::derived_from<typename std::iterator_traits<I>::iterator_category, std::input_iterator_tag>;

// The one size query the data structures make, through their own size() on a const container.
template<class Container>
concept has_nothrow_size = requires(Container const& c) {
  { c.size() } noexcept;
};

}  // namespace yk::cp_library::detail

#endif  // YK_CP_LIBRARY_DETAIL_CORE_HPP
