#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

// Estimacion simple de BPM (flujo espectral + autocorrelacion)
// y de tonalidad (chroma + perfiles Krumhansl-Schmuckler).
namespace Analyzer
{
    struct KeyResult { int pc = 0; bool minor = false; };

    inline double estimateBpm (const float* x, int n, double sr)
    {
        const int order = 10, N = 1 << order, hop = 256;
        juce::dsp::FFT fft (order);
        juce::dsp::WindowingFunction<float> win ((size_t) N, juce::dsp::WindowingFunction<float>::hann);

        std::vector<float> buf (2 * (size_t) N), prev ((size_t) N / 2, 0.f), env;

        for (int pos = 0; pos + N <= n; pos += hop)
        {
            std::fill (buf.begin(), buf.end(), 0.f);
            std::copy (x + pos, x + pos + N, buf.begin());
            win.multiplyWithWindowingTable (buf.data(), (size_t) N);
            fft.performFrequencyOnlyForwardTransform (buf.data());

            float flux = 0.f;
            for (int k = 1; k < N / 2; ++k)
            {
                const float m = std::log1p (10.f * buf[(size_t) k]);
                flux += std::max (0.f, m - prev[(size_t) k]);
                prev[(size_t) k] = m;
            }
            env.push_back (flux);
        }

        if (env.size() < 400) return 0.0;

        // quitar tendencia (media movil ~0.5 s)
        std::vector<float> e (env.size());
        const int w = 43;
        for (int i = 0; i < (int) env.size(); ++i)
        {
            const int a = std::max (0, i - w), b = std::min ((int) env.size() - 1, i + w);
            double s = 0; for (int j = a; j <= b; ++j) s += env[(size_t) j];
            e[(size_t) i] = std::max (0.f, env[(size_t) i] - (float) (s / (b - a + 1)));
        }

        const double fps = sr / hop;
        auto ac = [&] (double lag)
        {
            const int l0 = (int) lag; const double fr = lag - l0;
            double s = 0; size_t cnt = 0;
            for (size_t i = 0; i + (size_t) l0 + 1 < e.size(); ++i, ++cnt)
                s += e[i] * ((1.0 - fr) * e[i + (size_t) l0] + fr * e[i + (size_t) l0 + 1]);
            return cnt ? s / (double) cnt : 0.0;
        };

        double best = -1, bestBpm = 120;
        for (double b = 70.0; b <= 180.0; b += 0.25)
        {
            const double L = 60.0 * fps / b;
            double s = ac (L) + 0.5 * ac (2.0 * L);
            const double r = std::log2 (b / 115.0) / 0.7;
            s *= std::exp (-0.5 * r * r); // preferencia suave por tempos tipicos
            if (s > best) { best = s; bestBpm = b; }
        }
        return std::round (bestBpm * 2.0) / 2.0;
    }

    inline double pearson (const std::array<double, 12>& a, const double* b)
    {
        double ma = 0, mb = 0;
        for (int i = 0; i < 12; ++i) { ma += a[(size_t) i]; mb += b[i]; }
        ma /= 12; mb /= 12;
        double num = 0, da = 0, db = 0;
        for (int i = 0; i < 12; ++i)
        {
            const double x = a[(size_t) i] - ma, y = b[i] - mb;
            num += x * y; da += x * x; db += y * y;
        }
        return (da > 0 && db > 0) ? num / std::sqrt (da * db) : 0.0;
    }

    inline KeyResult estimateKey (const float* x, int n, double sr)
    {
        static const double major[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
        static const double minor[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };

        const int order = 13, N = 1 << order, hop = N / 2;
        juce::dsp::FFT fft (order);
        juce::dsp::WindowingFunction<float> win ((size_t) N, juce::dsp::WindowingFunction<float>::hann);
        std::vector<float> buf (2 * (size_t) N);
        std::array<double, 12> chroma {};

        const int kLo = (int) std::ceil (80.0 * N / sr), kHi = (int) std::floor (2000.0 * N / sr);

        for (int pos = 0; pos + N <= n; pos += hop)
        {
            std::fill (buf.begin(), buf.end(), 0.f);
            std::copy (x + pos, x + pos + N, buf.begin());
            win.multiplyWithWindowingTable (buf.data(), (size_t) N);
            fft.performFrequencyOnlyForwardTransform (buf.data());

            for (int k = kLo; k <= kHi; ++k)
            {
                const double f = k * sr / N;
                const double midi = 69.0 + 12.0 * std::log2 (f / 440.0);
                const int pc = (((int) std::lround (midi)) % 12 + 12) % 12; // C = 0
                chroma[(size_t) pc] += std::sqrt ((double) buf[(size_t) k]);
            }
        }

        KeyResult best; double bestScore = -2;
        for (int t = 0; t < 12; ++t)
            for (int m = 0; m < 2; ++m)
            {
                std::array<double, 12> rot {};
                for (int i = 0; i < 12; ++i) rot[(size_t) i] = chroma[(size_t) ((t + i) % 12)];
                const double sc = pearson (rot, m ? minor : major);
                if (sc > bestScore) { bestScore = sc; best.pc = t; best.minor = (m == 1); }
            }
        return best;
    }

    inline juce::String keyName (const KeyResult& k, bool shortForm)
    {
        static const char* names[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "G#", "A", "Bb", "B" };
        juce::String s (names[k.pc]);
        if (shortForm) return k.minor ? s + "m" : s;
        return s + (k.minor ? " minor" : " major");
    }

    inline juce::String camelot (const KeyResult& k)
    {
        static const int maj[12] = { 8, 3, 10, 5, 12, 7, 2, 9, 4, 11, 6, 1 };
        static const int mnr[12] = { 5, 12, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10 };
        return juce::String (k.minor ? mnr[k.pc] : maj[k.pc]) + (k.minor ? "A" : "B");
    }
}
