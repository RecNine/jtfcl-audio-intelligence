#pragma once
#include <array>
namespace jtfcl {
// Starting points, not fixed rules. Columns follow the slider order of the sound panel:
// bass, mids, highs, comp from, ratio, limit, width, de-harsh, drive, type,
// bass base, mid clarity, air, output gain.
struct Profile { const char* name; std::array<double, 14> v; };
inline constexpr Profile profiles[] {
  { "Natural Master",   { 0, 0, 0,     -14, 1.5, -1, 1.0,  0, 0,    1, 0.2, 0.2, 0.1, 1 } },
  { "Warm Analog",      { 1.5, 0, -1,  -16, 2,   -1, 1.0,  2, 0.35, 2, 0.3, 0.1, 0,   1.5 } },
  { "Streaming Master", { 0.5, 0, 0.5, -18, 2,   -1, 1.05, 2, 0.1,  4, 0.3, 0.3, 0.2, 3 } },
  { "Dynamic Master",   { 0, 0, 0.5,   -10, 1.3, -1, 1.0,  0, 0,    1, 0.1, 0.2, 0.2, 0 } },
  { "Loud Master",      { 0.5, 0, 0.5, -20, 4,   -1, 1.0,  3, 0.2,  3, 0.5, 0.3, 0.1, 7 } },
  { "Vocal Focused",    { -0.5, 1.5, 0,  -18, 2, -1, 0.95, 3, 0.1,  1, 0.2, 0.6, 0.2, 2 } },
  { "Electronic Master",{ 2, -0.5, 1,  -18, 3,   -1, 1.2,  2, 0.15, 4, 0.7, 0.2, 0.3, 4 } },
  { "Acoustic Master",  { 0, 0.5, 0,   -12, 1.5, -1, 1.05, 1, 0.1,  2, 0,   0.3, 0.3, 0.5 } },
  { "Rock Master",      { 1, 0.5, 0.5, -18, 3,   -1, 1.1,  2, 0.3,  3, 0.4, 0.3, 0.1, 4 } },
  { "Pop Master",       { 1, 0, 1,     -18, 2.5, -1, 1.1,  3, 0.15, 4, 0.4, 0.4, 0.4, 4 } },
  { "Cinematic Master", { 1.5, -0.5, 0.5, -12, 1.5, -1, 1.35, 1, 0.1, 2, 0.2, 0.2, 0.3, 1 } },
  { "AI Music Smooth",  { 0, -0.5, -0.5, -18, 2, -1, 1.0,  6, 0.2,  2, 0.5, 0.4, 0.3, 2 } },
};
}
