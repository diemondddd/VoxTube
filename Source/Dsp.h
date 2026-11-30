#pragma once

#include <algorithm>
#include <cmath>

namespace vt
{
    constexpr double kPi = 3.14159265358979323846;

    inline float dbToLin (float db) noexcept { return std::exp (db * 0.115129255f); }
    inline float powToDb (float power) noexcept { return 10.0f * std::log10 (power + 1.0e-12f); }

    // Transposed direct-form II biquad with RBJ cookbook designs.
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }

        void reset() noexcept { z1 = z2 = 0.0f; }

        void identity() noexcept
        {
            b0 = 1.0f; b1 = b2 = a1 = a2 = 0.0f;
        }

        void lowShelf (double fs, double f0, double gainDb, double q) noexcept
        {
            if (std::abs (gainDb) < 0.01) { identity(); return; }
            Terms t (fs, f0, gainDb, q);
            set (t.A * ((t.A + 1) - (t.A - 1) * t.cw + t.s2a),
                 2 * t.A * ((t.A - 1) - (t.A + 1) * t.cw),
                 t.A * ((t.A + 1) - (t.A - 1) * t.cw - t.s2a),
                 (t.A + 1) + (t.A - 1) * t.cw + t.s2a,
                 -2 * ((t.A - 1) + (t.A + 1) * t.cw),
                 (t.A + 1) + (t.A - 1) * t.cw - t.s2a);
        }

        void highShelf (double fs, double f0, double gainDb, double q) noexcept
        {
            if (std::abs (gainDb) < 0.01) { identity(); return; }
            Terms t (fs, f0, gainDb, q);
            set (t.A * ((t.A + 1) + (t.A - 1) * t.cw + t.s2a),
                 -2 * t.A * ((t.A - 1) + (t.A + 1) * t.cw),
                 t.A * ((t.A + 1) + (t.A - 1) * t.cw - t.s2a),
                 (t.A + 1) - (t.A - 1) * t.cw + t.s2a,
                 2 * ((t.A - 1) - (t.A + 1) * t.cw),
                 (t.A + 1) - (t.A - 1) * t.cw - t.s2a);
        }

        void peak (double fs, double f0, double gainDb, double q) noexcept
        {
            if (std::abs (gainDb) < 0.01) { identity(); return; }
            Terms t (fs, f0, gainDb, q);
            set (1 + t.alpha * t.A, -2 * t.cw, 1 - t.alpha * t.A,
                 1 + t.alpha / t.A, -2 * t.cw, 1 - t.alpha / t.A);
        }

        void bandPass (double fs, double f0, double q) noexcept
        {
            Terms t (fs, f0, 0.0, q);
            set (t.alpha, 0.0, -t.alpha, 1 + t.alpha, -2 * t.cw, 1 - t.alpha);
        }

        void highPass (double fs, double f0, double q) noexcept
        {
            Terms t (fs, f0, 0.0, q);
            set ((1 + t.cw) * 0.5, -(1 + t.cw), (1 + t.cw) * 0.5,
                 1 + t.alpha, -2 * t.cw, 1 - t.alpha);
        }

    private:
        struct Terms
        {
            double A, cw, alpha, s2a;

            Terms (double fs, double f0, double gainDb, double q)
            {
                f0 = std::min (f0, fs * 0.45);
                A = std::pow (10.0, gainDb / 40.0);
                const double w0 = 2.0 * kPi * f0 / fs;
                cw = std::cos (w0);
                alpha = std::sin (w0) / (2.0 * q);
                s2a = 2.0 * std::sqrt (A) * alpha;
            }
        };

        void set (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
        {
            b0 = (float) (nb0 / na0);
            b1 = (float) (nb1 / na0);
            b2 = (float) (nb2 / na0);
            a1 = (float) (na1 / na0);
            a2 = (float) (na2 / na0);
        }
    };
}
