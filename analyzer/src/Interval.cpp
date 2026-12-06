#include "Interval.h"

#include <algorithm>

namespace interval {

namespace {

Bound clamp(Bound B) { return B >= INF ? INF : (B <= -INF ? -INF : B); }
bool isInf(Bound B) { return B >= INF || B <= -INF; }

Bound mulB(Bound X, Bound Y) {
  if (X == 0 || Y == 0)
    return 0;
  bool Neg = (X < 0) != (Y < 0);
  const Bound Big = (Bound)1 << 63;
  if (X > Big || X < -Big || Y > Big || Y < -Big)
    return Neg ? -INF : INF;
  return clamp(X * Y);
}

Bound divB(Bound X, Bound Y) {
  if (isInf(X))
    return ((X < 0) != (Y < 0)) ? -INF : INF;
  if (isInf(Y))
    return 0;
  return X / Y;
}

Interval corners(const Interval &X, const Interval &Y, Bound (*Op)(Bound, Bound)) {
  Bound V[4] = {Op(X.Lo, Y.Lo), Op(X.Lo, Y.Hi), Op(X.Hi, Y.Lo), Op(X.Hi, Y.Hi)};
  return Interval::of(*std::min_element(V, V + 4), *std::max_element(V, V + 4));
}

std::string boundStr(Bound B) {
  if (B >= INF)
    return "+inf";
  if (B <= -INF)
    return "-inf";
  bool Neg = B < 0;
  Bound V = Neg ? -B : B;
  std::string S;
  do {
    S.insert(S.begin(), char('0' + (int)(V % 10)));
    V /= 10;
  } while (V > 0);
  return Neg ? "-" + S : S;
}

} // namespace

Interval Interval::of(Bound L, Bound H) {
  Interval I;
  L = clamp(L);
  H = clamp(H);
  if (L > H)
    return I;
  I.Bot = false;
  I.Lo = L;
  I.Hi = H;
  return I;
}

Interval Interval::ofBits(unsigned W) {
  if (W <= 1)
    return of(0, 1);
  if (W >= 64)
    return of(-((Bound)1 << 63), ((Bound)1 << 63) - 1);
  return of(-((Bound)1 << (W - 1)), ((Bound)1 << (W - 1)) - 1);
}

bool Interval::subsetOf(const Interval &O) const {
  if (Bot)
    return true;
  if (O.Bot)
    return false;
  return O.Lo <= Lo && Hi <= O.Hi;
}

Interval Interval::join(const Interval &A, const Interval &B) {
  if (A.Bot)
    return B;
  if (B.Bot)
    return A;
  return of(std::min(A.Lo, B.Lo), std::max(A.Hi, B.Hi));
}

Interval Interval::meet(const Interval &A, const Interval &B) {
  if (A.Bot || B.Bot)
    return bottom();
  return of(std::max(A.Lo, B.Lo), std::min(A.Hi, B.Hi));
}

Interval Interval::widen(const Interval &Old, const Interval &New) {
  if (Old.Bot)
    return New;
  if (New.Bot)
    return Old;
  return of(New.Lo < Old.Lo ? -INF : Old.Lo, New.Hi > Old.Hi ? INF : Old.Hi);
}

Interval Interval::narrow(const Interval &Old, const Interval &New, const Interval &Limits) {
  if (Old.Bot || New.Bot)
    return bottom();
  if (!New.subsetOf(Old))
    return Old;
  Bound L = Old.Lo == -INF || Old.Lo == Limits.Lo ? New.Lo : Old.Lo;
  Bound H = Old.Hi == INF || Old.Hi == Limits.Hi ? New.Hi : Old.Hi;
  return of(L, H);
}

Interval Interval::add(const Interval &A, const Interval &B) {
  if (A.Bot || B.Bot)
    return bottom();
  Bound L = (A.Lo <= -INF || B.Lo <= -INF) ? -INF : A.Lo + B.Lo;
  Bound H = (A.Hi >= INF || B.Hi >= INF) ? INF : A.Hi + B.Hi;
  return of(L, H);
}

Interval Interval::sub(const Interval &A, const Interval &B) {
  if (A.Bot || B.Bot)
    return bottom();
  return add(A, of(-B.Hi, -B.Lo));
}

Interval Interval::mul(const Interval &A, const Interval &B) {
  if (A.Bot || B.Bot)
    return bottom();
  return corners(A, B, mulB);
}

Interval Interval::sdiv(const Interval &A, const Interval &B) {
  if (A.Bot || B.Bot)
    return bottom();
  Interval Neg = meet(B, of(-INF, -1)), Pos = meet(B, of(1, INF));
  Interval R;
  if (!Neg.Bot)
    R = join(R, corners(A, Neg, divB));
  if (!Pos.Bot)
    R = join(R, corners(A, Pos, divB));
  return R;
}

std::string Interval::str() const {
  if (Bot)
    return "bot";
  return "[" + boundStr(Lo) + ", " + boundStr(Hi) + "]";
}

} // namespace interval
