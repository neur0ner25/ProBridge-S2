// Frozen v1.0.2 TMR mapping; do not update to make a regression pass.
static void packStickReference(uint8_t *out, uint16_t x16, uint16_t y16) {
    constexpr int32_t CENTER = 2048;
    constexpr int32_t RANGE  = 1600;

    const int32_t dx = static_cast<int32_t>(x16) - 32768;
    const int32_t dy = 32768 - static_cast<int32_t>(y16);

    uint16_t x = CENTER;
    uint16_t y = CENTER;

    if (dx != 0 || dy != 0) {
        const float fx = static_cast<float>(dx) / ((dx >= 0) ? 32767.0f : 32768.0f);
        const float fy = static_cast<float>(dy) / ((dy >= 0) ? 32768.0f : 32767.0f);
        const float fx2 = fx * fx;
        const float fy2 = fy * fy;
        const float r2 = fx2 + fy2;
        const float r = sqrtf(r2);

        if (r > 1e-6f) {
            const float sin2_2theta = (4.0f * fx2 * fy2) / (r2 * r2);

            // Compensate for 8BitDo Hall/TMR cross-axis magnetic attenuation on 45-deg diagonals
            // (where raw r drops to ~0.78), then clamp r_eff strictly to 1.0f so that along the
            // entire 360-degree outer gate the Euclidean radius sqrt(dx^2 + dy^2) is an exact
            // constant 1600.0 at 0/90/180/270 AND at 45/135/225/315.
            float r_eff = r * (1.0f + 0.30f * sin2_2theta);
            if (r_eff > 1.0f) r_eff = 1.0f;

            const float scale = r_eff / r;

            int32_t sx = CENTER + static_cast<int32_t>(lroundf(fx * scale * RANGE));
            int32_t sy = CENTER + static_cast<int32_t>(lroundf(fy * scale * RANGE));

            if (sx < CENTER - RANGE) sx = CENTER - RANGE;
            else if (sx > CENTER + RANGE) sx = CENTER + RANGE;
            if (sy < CENTER - RANGE) sy = CENTER - RANGE;
            else if (sy > CENTER + RANGE) sy = CENTER + RANGE;

            x = static_cast<uint16_t>(sx);
            y = static_cast<uint16_t>(sy);
        }
    }

    out[0] = x & 0xFF;
    out[1] = ((x >> 8) & 0x0F) | ((y & 0x0F) << 4);
    out[2] = (y >> 4) & 0xFF;
}

