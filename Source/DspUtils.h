#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <vector>
#include <random>

namespace prism
{
constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
inline float clamp01 (float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }
inline float softClip (float x) { return std::tanh (x); }

//==============================================================================
// Values computed once per control sub-block and handed to every effect.
struct Ctrl
{
    double sr = 48000.0;
    float amount = 0.5f;     // module AMOUNT knob (0..1)
    float primary = 0.5f;    // Tilt / Rate / Time knob (0..1)
    float secondary = 0.0f;  // Sensitivity / Drift / Drift / Variation (0..1)
    float rateHz = 1.0f;     // Movement: resolved LFO rate (free or synced)
    float timeSec = 0.3f;    // Diffusion: resolved delay time (free or synced)
    float driftMod = 0.0f;   // smoothed random value -1..1 scaled by drift knob
};

//==============================================================================
class Rng
{
public:
    explicit Rng (unsigned seed = 1234u) : state (seed ? seed : 1u) {}
    float next() // 0..1
    {
        state ^= state << 13; state ^= state >> 17; state ^= state << 5;
        return (float) (state & 0xFFFFFF) / 16777216.0f;
    }
    float bipolar() { return next() * 2.0f - 1.0f; }
private:
    uint32_t state;
};

//==============================================================================
// Smoothed random walk, used for drift / warble.
class SmoothNoise
{
public:
    void prepare (double sampleRate, unsigned seed) { sr = sampleRate; rng = Rng (seed); }
    void setRate (float hz) { inc = hz / (float) sr; }
    float process()
    {
        phase += inc;
        if (phase >= 1.0f) { phase -= 1.0f; from = to; to = rng.bipolar(); }
        const float t = phase * phase * (3.0f - 2.0f * phase);
        return lerp (from, to, t);
    }
private:
    double sr = 48000.0;
    Rng rng;
    float phase = 0.0f, inc = 0.0001f, from = 0.0f, to = 0.0f;
};

//==============================================================================
class DelayLine
{
public:
    void prepare (int maxSamples)
    {
        int s = 1;
        while (s < maxSamples + 4) s <<= 1;
        buf.assign ((size_t) s, 0.0f);
        mask = s - 1;
        w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // d = delay in samples (>= 1 after push)
    float read (float d) const
    {
        if (d < 1.0f) d = 1.0f;
        const float maxD = (float) (mask - 2);
        if (d > maxD) d = maxD;
        float rp = (float) w - d;
        if (rp < 0.0f) rp += (float) (mask + 1);
        const int i0 = (int) rp;
        const float f = rp - (float) i0;
        // 4-point hermite
        const float xm1 = buf[(size_t) ((i0 - 1) & mask)];
        const float x0  = buf[(size_t) (i0 & mask)];
        const float x1  = buf[(size_t) ((i0 + 1) & mask)];
        const float x2  = buf[(size_t) ((i0 + 2) & mask)];
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
    int size() const { return mask + 1; }
    int writePos() const { return w; }
    float at (int absIndex) const { return buf[(size_t) (absIndex & mask)]; }
private:
    std::vector<float> buf { 0.0f, 0.0f, 0.0f, 0.0f };
    int mask = 3, w = 0;
};

//==============================================================================
// Topology-preserving state variable filter
class SVF
{
public:
    void set (float fc, float q, double sr)
    {
        fc = juce::jlimit (10.0f, (float) sr * 0.45f, fc);
        g = std::tan (kPi * fc / (float) sr);
        k = 1.0f / juce::jmax (0.05f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void process (float v0, float& lp, float& bp, float& hp)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
    float lowpass (float x)  { float l, b, h; process (x, l, b, h); return l; }
    float highpass (float x) { float l, b, h; process (x, l, b, h); return h; }
    float bandpass (float x) { float l, b, h; process (x, l, b, h); return b; }
    void reset() { ic1 = ic2 = 0.0f; }
private:
    float g = 0.1f, k = 1.0f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f, ic1 = 0.0f, ic2 = 0.0f;
};

//==============================================================================
class OnePole
{
public:
    void set (float fc, double sr) { a = 1.0f - std::exp (-kTwoPi * juce::jmin (fc, (float) sr * 0.49f) / (float) sr); }
    float lp (float x) { y += a * (x - y); return y; }
    float hp (float x) { return x - lp (x); }
    void reset() { y = 0.0f; }
    float y = 0.0f;
private:
    float a = 0.1f;
};

//==============================================================================
class EnvFollower
{
public:
    void set (float attackMs, float releaseMs, double sr)
    {
        att = std::exp (-1.0f / (0.001f * attackMs * (float) sr));
        rel = std::exp (-1.0f / (0.001f * releaseMs * (float) sr));
    }
    float process (float x)
    {
        x = std::abs (x);
        const float c = x > env ? att : rel;
        env = x + c * (env - x);
        return env;
    }
    void reset() { env = 0.0f; }
    float env = 0.0f;
private:
    float att = 0.9f, rel = 0.999f;
};

//==============================================================================
class Lfo
{
public:
    void setPhase (float p) { phase = p - std::floor (p); }
    float sine (float hz, double sr)
    {
        const float v = std::sin (kTwoPi * phase);
        advance (hz, sr);
        return v;
    }
    float tri (float hz, double sr)
    {
        const float v = 1.0f - 4.0f * std::abs (phase - 0.5f);
        advance (hz, sr);
        return v;
    }
    float phase = 0.0f;
private:
    void advance (float hz, double sr)
    {
        phase += hz / (float) sr;
        phase -= std::floor (phase);
    }
};
} // namespace prism
