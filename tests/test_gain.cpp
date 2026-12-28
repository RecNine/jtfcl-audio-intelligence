#include "jtfcl/Gain.h"
#include <array>
#include <cmath>
#include <cstdio>
int main() {
  std::array<float, 3> a{0.5f, -0.25f, 0.0f};
  jtfcl::applyGain(a, 6.0206f);
  if (std::abs(jtfcl::samplePeak(a) - 1.0f) > 1e-4f) { std::puts("FAIL"); return 1; }
  std::puts("OK");
}
