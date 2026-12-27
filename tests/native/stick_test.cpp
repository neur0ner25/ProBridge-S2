#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include "stick_reference.h"
#include "stick_current.h"

static void packSimplified(uint8_t* out, uint16_t x, uint16_t y) {
    const int32_t dx = int32_t(x) - 32768, dy = 32768 - int32_t(y);
    int32_t sx = 2048, sy = 2048;
    if (dx || dy) {
        const float fx = float(dx) / (dx >= 0 ? 32767.0f : 32768.0f);
        const float fy = float(dy) / (dy >= 0 ? 32768.0f : 32767.0f);
        const float fx2 = fx * fx, fy2 = fy * fy, q = fx2 + fy2;
        const float k = 1.0f + 0.30f * ((4.0f * fx2 * fy2) / (q * q));
        const float scale = q * k * k <= 1.0f ? k : 1.0f / sqrtf(q);
        sx += int32_t(lroundf(fx * scale * 1600));
        sy += int32_t(lroundf(fy * scale * 1600));
        sx = std::clamp(sx, 448, 3648); sy = std::clamp(sy, 448, 3648);
    }
    out[0] = sx & 255; out[1] = ((sx >> 8) & 15) | ((sy & 15) << 4); out[2] = (sy >> 4) & 255;
}
static uint64_t checked = 0, simplifiedDifferences = 0;
static int worstDifference = 0;
static void check(uint16_t x, uint16_t y) {
    uint8_t a[3], b[3], c[3];
    packStickReference(a, x, y); packStickCurrent(b, x, y); packSimplified(c, x, y);
    for (int i = 0; i < 3; ++i) assert(a[i] == b[i]);
    const auto coordX = [](const uint8_t* p) { return int(p[0] | ((p[1] & 15) << 8)); };
    const auto coordY = [](const uint8_t* p) { return int((p[1] >> 4) | (p[2] << 4)); };
    const int diff = std::max(abs(coordX(a) - coordX(c)), abs(coordY(a) - coordY(c)));
    if (diff) ++simplifiedDifferences;
    worstDifference = std::max(worstDifference, diff);
    assert(coordX(b) >= 448 && coordX(b) <= 3648 && coordY(b) >= 448 && coordY(b) <= 3648);
    ++checked;
}
int main() {
    for (unsigned v = 0; v < 65536; ++v) {
        check(v, 32768); check(32768, v); check(v, v); check(v, 65535-v);
        check(v, 0); check(v, 65535); check(0, v); check(65535, v);
    }
    for (unsigned x = 32640; x <= 32896; ++x)
        for (unsigned y = 32640; y <= 32896; ++y) check(x, y);
    uint32_t seed = 0x12345678;
    for (unsigned i = 0; i < 10000000; ++i) {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        check(seed & 65535, seed >> 16);
    }
    printf("PASS: %llu stick inputs match v1.0.2 exactly on host; simplified formula differs on %llu inputs, max %d output count(s)\n",
           (unsigned long long)checked, (unsigned long long)simplifiedDifferences, worstDifference);
}
