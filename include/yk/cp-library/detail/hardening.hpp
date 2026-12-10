#ifndef YK_CP_LIBRARY_DETAIL_HARDENING_HPP
#define YK_CP_LIBRARY_DETAIL_HARDENING_HPP

#include <cstdlib>
#include <version>  // Defines the standard library's own configuration macros tested below.

// Hardened preconditions work as the standard library's do ([structure.specifications]): with hardening enabled, each
// is checked before any other side effect of the function and a violation terminates the program; otherwise a
// violation is undefined behavior. Define YK_CP_LIBRARY_HARDENED to 1 or 0 to choose; by default it follows the
// standard library's own hardening switch, which libstdc++ turns on in unoptimized builds.
#ifndef YK_CP_LIBRARY_HARDENED
#  if defined(_GLIBCXX_ASSERTIONS) \
      || (defined(_LIBCPP_HARDENING_MODE) && defined(_LIBCPP_HARDENING_MODE_NONE) && _LIBCPP_HARDENING_MODE != _LIBCPP_HARDENING_MODE_NONE)
#    define YK_CP_LIBRARY_HARDENED 1
#  else
#    define YK_CP_LIBRARY_HARDENED 0
#  endif
#endif

#if YK_CP_LIBRARY_HARDENED
#  define YK_CP_LIBRARY_HARDENED_PRECONDITION(...) ((__VA_ARGS__) ? static_cast<void>(0) : std::abort())
#else
#  define YK_CP_LIBRARY_HARDENED_PRECONDITION(...) static_cast<void>(0)
#endif

#endif  // YK_CP_LIBRARY_DETAIL_HARDENING_HPP
