// libc++ 20 has no std::chrono::clock_cast (C++20). Only the direct
// clock_time_conversion specialisations declared by the SDK are needed.
#pragma once
#include <chrono>
#ifdef _LIBCPP_VERSION
namespace std::chrono {
template <class Dest, class Source>
struct clock_time_conversion {};
template <class C>
struct clock_time_conversion<C, C> {
  template <class D>
  time_point<C, D> operator()(const time_point<C, D>& t) const { return t; }
};
template <class Dest, class Source, class D>
auto clock_cast(const time_point<Source, D>& t) {
  return clock_time_conversion<Dest, Source>{}(t);
}
}  // namespace std::chrono
#endif
