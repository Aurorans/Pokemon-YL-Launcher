#include <cmath>
#include <cstdio>

#include "pbr_sdr.h"

using pbr::sdr::Curve;

static int bad = 0;
static void expect(const char* what, double got, double want) {
  if (std::fabs(got - want) > 1e-9) {
    std::printf("FAIL %s: %.6f, wanted %.6f\n", what, got, want);
    bad++;
  }
}

int main() {
  Curve c;
  c.has_keys = true;
  c.values = {0.0, 1.0, 3.0};
  c.slopes = {0.0};
  c.keys = {{2, 0, 0, 0, 0.0}, {0, 1, 0, 0, 1.0}, {2, 1, 0, 0, 2.0}, {2, 2, 0, 0, 3.0}};
  expect("spline into a step key, t=0.5", c.at(0.5), 0.5);
  expect("spline into a step key, t=0.25", c.at(0.25), 0.15625);
  expect("step key holds, t=1.5", c.at(1.5), 1.0);
  expect("spline after the hold, t=2.5", c.at(2.5), 2.0);
  expect("past the end", c.at(9.0), 3.0);
  expect("before the start", c.at(-1.0), 0.0);
  Curve l;
  l.has_keys = true;
  l.values = {0.0, 4.0};
  l.keys = {{1, 0, 0, 0, 0.0}, {0, 1, 0, 0, 2.0}};
  expect("linear key into a step key, t=0.5", l.at(0.5), 1.0);
  Curve s;
  s.has_keys = true;
  s.values = {0.0, 4.0};
  s.keys = {{0, 0, 0, 0, 0.0}, {1, 1, 0, 0, 2.0}};
  expect("step key into a linear key, t=1.9", s.at(1.9), 0.0);
  std::printf(bad ? "pbr_curve_test: %d FAILED\n" : "pbr_curve_test: OK\n", bad);
  return bad ? 1 : 0;
}
