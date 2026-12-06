#ifndef INTERVAL_H
#define INTERVAL_H

#include <string>

namespace interval {

using Bound = __int128;
constexpr Bound INF = (Bound)1 << 100;

struct Interval {
  bool Bot = true;
  Bound Lo = 0;
  Bound Hi = 0;

  static Interval bottom() {
    return Interval();
  }
  static Interval top() {
    return of(-INF, INF);
  }
  static Interval constant(Bound C) {
    return of(C, C);
  }
  static Interval of(Bound L, Bound H);
  static Interval ofBits(unsigned W);

  bool isBottom() const {
    return Bot;
  }
  bool contains(Bound V) const {
    return !Bot && Lo <= V && V <= Hi;
  }
  bool subsetOf(const Interval& O) const;
  bool operator==(const Interval& O) const {
    return Bot == O.Bot && (Bot || (Lo == O.Lo && Hi == O.Hi));
  }
  bool operator!=(const Interval& O) const {
    return !(*this == O);
  }

  static Interval join(const Interval& A, const Interval& B);
  static Interval meet(const Interval& A, const Interval& B);
  static Interval widen(const Interval& Old, const Interval& New);
  static Interval narrow(const Interval& Old, const Interval& New,
                         const Interval& Limits = Interval::top());

  static Interval add(const Interval& A, const Interval& B);
  static Interval sub(const Interval& A, const Interval& B);
  static Interval mul(const Interval& A, const Interval& B);
  static Interval sdiv(const Interval& A, const Interval& B);

  std::string str() const;
};

}

#endif
