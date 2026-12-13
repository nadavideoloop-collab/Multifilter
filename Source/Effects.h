#pragma once
#include "DspUtils.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <memory>

namespace prism
{
//==============================================================================
class Effect
{
public:
    virtual ~Effect() = default;
    virtual void prepare (double sampleRate) = 0;
    virtual void reset() = 0;
    virtual void process (float* L, float* R, int n, const Ctrl& c) = 0;
};

//==============================================================================
//  CHARACTER  (primary = Tilt, secondary = Sensitivity)
//==============================================================================
struct CharacterBase : Effect
{
    double sr = 48000.0;
    void prepare (double s) override { sr = s; prepareFx(); reset(); }
    virtual void prepareFx() {}
    static float inputGain (const Ctrl& c) { return dbToGain (-12.0f + 30.0f * c.secondary); }
};

struct Drive : CharacterBase
{
    OnePole hpIn[2], lpOut[2];
    void prepareFx() override
    {
        for (auto& f : hpIn) f.set (90.0f, sr);
        for (auto& f : lpOut) f.set (7000.0f, sr);
    }
    void reset() override { for (int i = 0; i < 2; ++i) { hpIn[i].reset(); lpOut[i].reset(); } }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float pre = inputGain (c) * (1.0f + c.amount * c.amount * 40.0f);
        const float bias = 0.15f * c.amount;
        const float off = std::tanh (bias);
        const float post = lerp (1.0f, 0.35f, c.amount);
        float* ch[2] = { L, R };
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < n; ++i)
            {
                float x = hpIn[k].hp (ch[k][i]) * pre;
                float y = std::tanh (x + bias) - off;
                ch[k][i] = lpOut[k].lp (y) * post;
            }
    }
};

struct Sweeten : CharacterBase
{
    EnvFollower env;
    OnePole split[2];
    void prepareFx() override { env.set (5.0f, 140.0f, sr); for (auto& s : split) s.set (2500.0f, sr); }
    void reset() override { env.reset(); for (auto& s : split) s.reset(); }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float in = inputGain (c);
        const float thr = dbToGain (-14.0f - 18.0f * c.amount);
        const float ratio = 1.0f + 5.0f * c.amount;
        const float makeup = 1.0f + 1.2f * c.amount;
        const float presence = 0.6f * c.amount;
        for (int i = 0; i < n; ++i)
        {
            float l = L[i] * in, r = R[i] * in;
            const float e = env.process (0.5f * (std::abs (l) + std::abs (r)));
            float g = 1.0f;
            if (e > thr) g = std::pow (thr / e, 1.0f - 1.0f / ratio);
            l *= g * makeup; r *= g * makeup;
            l = std::tanh (l * 1.4f) / 1.4f; r = std::tanh (r * 1.4f) / 1.4f;
            const float lh = l - split[0].lp (l), rh = r - split[1].lp (r);
            L[i] = l + presence * lh;
            R[i] = r + presence * rh;
        }
    }
};

struct Fuzz : CharacterBase
{
    OnePole hpIn[2], tone[2];
    void prepareFx() override
    {
        for (auto& f : hpIn) f.set (60.0f, sr);
        for (auto& f : tone) f.set (3800.0f, sr);
    }
    void reset() override { for (int i = 0; i < 2; ++i) { hpIn[i].reset(); tone[i].reset(); } }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float pre = inputGain (c) * (4.0f + c.amount * c.amount * 250.0f);
        float* ch[2] = { L, R };
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < n; ++i)
            {
                const float x = hpIn[k].hp (ch[k][i]) * pre;
                float y = x > 0.0f ? std::tanh (x) : -std::tanh (-x * 0.7f) * 0.85f;
                y = juce::jlimit (-0.8f, 0.8f, y * 1.2f);
                ch[k][i] = tone[k].lp (y) * 0.4f;
            }
    }
};

struct Howl : CharacterBase
{
    EnvFollower env;
    SVF filt[2];
    void prepareFx() override { env.set (3.0f, 250.0f, sr); }
    void reset() override { env.reset(); filt[0].reset(); filt[1].reset(); }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float in = inputGain (c);
        const float q = 1.5f + c.amount * 16.0f;
        const float drive = 3.0f + c.amount * 25.0f;
        for (int i = 0; i < n; ++i)
        {
            const float e = env.process (0.5f * (L[i] + R[i]) * in);
            const float fc = 180.0f + 3000.0f * juce::jmin (1.0f, e * 5.0f);
            if ((i & 7) == 0) { filt[0].set (fc, q, sr); filt[1].set (fc * 1.02f, q, sr); }
            float lp, bp, hp;
            filt[0].process (L[i] * in, lp, bp, hp);
            L[i] = std::tanh ((lp + bp) * drive) * 0.35f;
            filt[1].process (R[i] * in, lp, bp, hp);
            R[i] = std::tanh ((lp + bp) * drive) * 0.35f;
        }
    }
};

struct Swell : CharacterBase
{
    EnvFollower env;
    float gain = 1.0f;
    bool quiet = true;
    void prepareFx() override { env.set (1.0f, 60.0f, sr); }
    void reset() override { env.reset(); gain = 1.0f; quiet = true; }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float thr = dbToGain (-22.0f - 36.0f * c.secondary);
        const float attackSec = 0.03f + c.amount * 3.0f;
        const float coef = 1.0f - std::exp (-1.0f / (attackSec * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            const float e = env.process (0.5f * (std::abs (L[i]) + std::abs (R[i])));
            if (quiet && e > thr) { quiet = false; gain = 0.0f; }
            else if (! quiet && e < thr * 0.4f) quiet = true;
            gain += (1.0f - gain) * coef;
            const float g = gain * gain;
            L[i] *= g; R[i] *= g;
        }
    }
};

//==============================================================================
//  MOVEMENT  (primary = Rate, secondary = Drift)
//==============================================================================
struct MovementBase : Effect
{
    double sr = 48000.0;
    void prepare (double s) override { sr = s; prepareFx(); reset(); }
    virtual void prepareFx() {}
};

struct Doubler : MovementBase
{
    DelayLine d[2];
    Lfo lfo[2];
    void prepareFx() override { for (auto& x : d) x.prepare ((int) (sr * 0.25)); }
    void reset() override { d[0].clear(); d[1].clear(); lfo[0].setPhase (0.0f); lfo[1].setPhase (0.37f); }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float baseMs = 8.0f + c.amount * c.amount * 130.0f;
        const float depthMs = 0.25f + 2.0f * std::abs (c.driftMod);
        const float hz = juce::jmin (c.rateHz, 3.0f) * 0.5f;
        const float ms2s = (float) sr * 0.001f;
        for (int i = 0; i < n; ++i)
        {
            const float mono = 0.5f * (L[i] + R[i]);
            d[0].push (L[i]); d[1].push (R[i]);
            const float dl = (baseMs + depthMs * lfo[0].sine (hz, sr)) * ms2s;
            const float dr = (baseMs * 1.33f + depthMs * lfo[1].sine (hz * 1.1f, sr)) * ms2s;
            const float wl = d[0].read (dl), wr = d[1].read (dr);
            L[i] = 0.72f * L[i] + 0.72f * wl;
            R[i] = 0.72f * (mono * 0.3f + R[i] * 0.7f) + 0.72f * wr;
        }
    }
};

struct Vibrato : MovementBase
{
    DelayLine d[2];
    Lfo lfo;
    SmoothNoise warble;
    void prepareFx() override { for (auto& x : d) x.prepare ((int) (sr * 0.05)); warble.prepare (sr, 77u); }
    void reset() override { d[0].clear(); d[1].clear(); lfo.setPhase (0.0f); }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float ms2s = (float) sr * 0.001f;
        const float depthMs = c.amount * 4.5f;
        const float randomness = c.secondary; // sine -> random tape warble
        warble.setRate (c.rateHz * 1.5f + 0.5f);
        for (int i = 0; i < n; ++i)
        {
            d[0].push (L[i]); d[1].push (R[i]);
            const float s = lfo.sine (c.rateHz, sr);
            const float m = lerp (s, warble.process(), randomness);
            const float del = (6.0f + depthMs * (0.5f + 0.5f * m)) * ms2s;
            L[i] = d[0].read (del);
            R[i] = d[1].read (del);
        }
    }
};

struct Phaser : MovementBase
{
    static constexpr int kStages = 6;
    float z[2][kStages] {};
    float fb[2] {};
    Lfo lfo[2];
    void reset() override
    {
        for (auto& ch : z) for (auto& s : ch) s = 0.0f;
        fb[0] = fb[1] = 0.0f;
        lfo[0].setPhase (0.0f); lfo[1].setPhase (0.25f);
    }
    float allpassChain (int ch, float x, float a)
    {
        for (int s = 0; s < kStages; ++s)
        {
            const float y = a * x + z[ch][s];
            z[ch][s] = x - a * y;
            x = y;
        }
        return x;
    }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float feedback = 0.15f + 0.6f * c.amount;
        const float depth = 0.4f + 0.6f * c.amount;
        float* ch[2] = { L, R };
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < n; ++i)
            {
                const float m = 0.5f + 0.5f * lfo[k].tri (c.rateHz, sr) * depth;
                const float fc = 180.0f * std::pow (14.0f, m);
                const float t = std::tan (kPi * fc / (float) sr);
                const float a = (t - 1.0f) / (t + 1.0f);
                const float x = ch[k][i];
                const float y = allpassChain (k, x + fb[k] * feedback, a);
                fb[k] = std::tanh (y);
                ch[k][i] = 0.5f * (x + y);
            }
    }
};

struct Tremolo : MovementBase
{
    Lfo lfo;
    void reset() override { lfo.setPhase (0.0f); }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float depth = juce::jmin (1.0f, c.amount * 1.4f);
        const float sq = 1.0f + juce::jmax (0.0f, c.amount - 0.5f) * 30.0f; // sine -> square chop
        const float norm = 1.0f / std::tanh (sq);
        const float width = c.secondary; // drift widens into stereo pan
        for (int i = 0; i < n; ++i)
        {
            const float ph = lfo.phase;
            const float s = std::tanh (std::sin (kTwoPi * ph) * sq) * norm;
            const float s2 = std::tanh (std::sin (kTwoPi * (ph + 0.5f * width)) * sq) * norm;
            lfo.sine (c.rateHz, sr);
            L[i] *= 1.0f - depth * (0.5f - 0.5f * s);
            R[i] *= 1.0f - depth * (0.5f - 0.5f * s2);
        }
    }
};

struct Pitch : MovementBase
{
    DelayLine d[2];
    float phase = 0.0f;
    float glide = 1.0f;
    float window = 2048.0f;
    void prepareFx() override
    {
        window = (float) (sr * 0.045);
        for (auto& x : d) x.prepare ((int) window * 2 + 16);
    }
    void reset() override { d[0].clear(); d[1].clear(); phase = 0.0f; glide = 1.0f; }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        // AMOUNT: -12 .. +12 semitones (centre = unison). RATE: glide speed. DRIFT: detune wobble.
        const float semis = (c.amount - 0.5f) * 24.0f + c.driftMod * 0.6f;
        const float target = std::pow (2.0f, semis / 12.0f);
        const float glideCoef = 1.0f - std::exp (-1.0f / ((0.002f + 0.6f * (1.0f - c.primary)) * (float) sr));
        const float grit = 256.0f + 3800.0f * (1.0f - c.secondary);
        for (int i = 0; i < n; ++i)
        {
            glide += (target - glide) * glideCoef;
            d[0].push (L[i]); d[1].push (R[i]);
            phase += (1.0f - glide) / window;
            phase -= std::floor (phase);
            const float p2 = phase + 0.5f - std::floor (phase + 0.5f);
            const float g1 = std::sin (kPi * phase), g2 = std::sin (kPi * p2);
            const float d1 = 2.0f + phase * window, d2 = 2.0f + p2 * window;
            float l = d[0].read (d1) * g1 + d[0].read (d2) * g2;
            float r = d[1].read (d1) * g1 + d[1].read (d2) * g2;
            l = std::round (l * grit) / grit;
            r = std::round (r * grit) / grit;
            L[i] = l; R[i] = r;
        }
    }
};

//==============================================================================
//  DIFFUSION  (primary = Time, secondary = Drift), AMOUNT = mix + feedback
//==============================================================================
struct DiffusionBase : Effect
{
    double sr = 48000.0;
    void prepare (double s) override { sr = s; prepareFx(); reset(); }
    virtual void prepareFx() {}
    static float wetFromAmount (float a) { return juce::jmin (1.0f, a * 1.6f) * 0.75f; }
    static float fbFromAmount (float a, float maxFb) { return a < 0.5f ? 0.15f + a * 0.8f : lerp (0.55f, maxFb, (a - 0.5f) * 2.0f); }
};

struct Cascade : DiffusionBase   // BBD-style analog delay
{
    DelayLine d[2];
    OnePole lp[2], hp[2];
    Lfo lfo;
    float fbs[2] {};
    void prepareFx() override
    {
        for (auto& x : d) x.prepare ((int) (sr * 2.2));
        for (auto& f : lp) f.set (2300.0f, sr);
        for (auto& f : hp) f.set (120.0f, sr);
    }
    void reset() override { for (int k = 0; k < 2; ++k) { d[k].clear(); lp[k].reset(); hp[k].reset(); fbs[k] = 0.0f; } }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float wet = wetFromAmount (c.amount);
        const float fb = fbFromAmount (c.amount, 1.08f); // >1 = self-oscillation
        const float base = c.timeSec * (float) sr;
        const float modDepth = (0.0006f + 0.004f * std::abs (c.driftMod)) * (float) sr;
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            const float m = lfo.sine (0.6f + c.secondary * 3.0f, sr) * modDepth;
            for (int k = 0; k < 2; ++k)
            {
                const float x = ch[k][i];
                const float tap = d[k].read (base * (k == 0 ? 1.0f : 1.04f) + m);
                const float loop = hp[k].hp (lp[k].lp (tap));
                d[k].push (std::tanh (x + loop * fb));
                ch[k][i] = x + wet * tap;
            }
        }
    }
};

struct Reels : DiffusionBase   // tape echo
{
    DelayLine d[2];
    OnePole lp[2], hp[2];
    SmoothNoise wow;
    Lfo flutter;
    Rng hiss { 991u };
    void prepareFx() override
    {
        for (auto& x : d) x.prepare ((int) (sr * 2.2));
        for (auto& f : lp) f.set (6500.0f, sr);
        for (auto& f : hp) f.set (90.0f, sr);
        wow.prepare (sr, 4242u);
        wow.setRate (0.9f);
    }
    void reset() override { for (int k = 0; k < 2; ++k) { d[k].clear(); lp[k].reset(); hp[k].reset(); } }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float wet = wetFromAmount (c.amount);
        const float fb = fbFromAmount (c.amount, 1.02f);
        const float base = c.timeSec * (float) sr;
        const float wowDepth = (0.0004f + 0.006f * c.secondary) * (float) sr;
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            const float m = wow.process() * wowDepth + flutter.sine (6.5f, sr) * 0.00012f * (float) sr;
            const float noise = hiss.bipolar() * 0.0015f;
            for (int k = 0; k < 2; ++k)
            {
                const float x = ch[k][i];
                const float tap = d[k].read (base * (k == 0 ? 1.0f : 0.97f) + m);
                const float loop = hp[k].hp (lp[k].lp (tap));
                d[k].push (std::tanh ((x + loop * fb + noise) * 1.3f) / 1.3f);
                ch[k][i] = x + wet * tap;
            }
        }
    }
};

struct Space : DiffusionBase   // reverb
{
    juce::Reverb verb;
    std::vector<float> tmpL, tmpR;
    void prepareFx() override { verb.setSampleRate (sr); tmpL.resize (4096); tmpR.resize (4096); }
    void reset() override { verb.reset(); }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        juce::Reverb::Parameters p;
        p.roomSize = juce::jlimit (0.05f, 0.98f, 0.2f + c.primary * 0.78f + c.driftMod * 0.04f);
        p.damping = 0.25f + 0.5f * (1.0f - c.secondary);
        p.width = 1.0f;
        p.wetLevel = c.amount * 0.9f;
        p.dryLevel = 1.0f - c.amount * 0.45f;
        p.freezeMode = c.amount > 0.985f ? 1.0f : 0.0f;
        verb.setParameters (p);
        verb.processStereo (L, R, n);
    }
};

struct Collage : DiffusionBase   // glitchy granular delay
{
    struct Grain { double pos = 0.0; float rate = 1.0f, bend = 0.0f; int len = 0, age = 0; bool active = false; };
    DelayLine d[2];
    Grain grains[2];
    Rng rng { 3141u };
    int nextGrain = 0, countdown = 0;
    void prepareFx() override { for (auto& x : d) x.prepare ((int) (sr * 5.0)); }
    void reset() override { d[0].clear(); d[1].clear(); for (auto& g : grains) g.active = false; countdown = 0; }
    void spawn (const Ctrl& c)
    {
        auto& g = grains[nextGrain];
        nextGrain ^= 1;
        const float lenSec = juce::jlimit (0.04f, 1.2f, c.timeSec * 0.6f);
        g.len = (int) (lenSec * (float) sr);
        g.age = 0;
        const float chaos = c.amount;
        const float r = rng.next();
        if (r < 0.15f * chaos)       g.rate = -1.0f;
        else if (r < 0.30f * chaos)  g.rate = 2.0f;
        else if (r < 0.50f * chaos)  g.rate = 0.5f;
        else                         g.rate = 1.0f;
        g.bend = rng.bipolar() * (0.05f + c.secondary * 0.8f) / (float) g.len;
        const float back = c.timeSec * (1.0f + rng.next() * 2.0f) * (float) sr;
        const float maxBack = (float) d[0].size() * 0.45f;
        const float needed = (float) g.len * juce::jmax (1.0f, g.rate) + 64.0f;
        g.pos = (double) d[0].writePos() - juce::jlimit (needed, maxBack, back + needed);
        g.active = true;
        countdown = g.len / 2;
    }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float wet = juce::jmin (1.0f, c.amount * 1.5f) * 0.8f;
        const float fb = 0.2f + 0.35f * c.amount;
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            if (--countdown <= 0) spawn (c);
            float out[2] = { 0.0f, 0.0f };
            for (auto& g : grains)
            {
                if (! g.active) continue;
                const float t = (float) g.age / (float) g.len;
                const float w = std::sin (kPi * t);
                const int ip = (int) std::floor (g.pos);
                const float f = (float) (g.pos - ip);
                for (int k = 0; k < 2; ++k)
                    out[k] += w * lerp (d[k].at (ip), d[k].at (ip + 1), f);
                g.pos += g.rate + g.bend * (float) g.age;
                if (++g.age >= g.len) g.active = false;
            }
            for (int k = 0; k < 2; ++k)
            {
                const float x = ch[k][i];
                d[k].push (std::tanh (x + out[k] * fb));
                ch[k][i] = x + wet * out[k];
            }
        }
    }
};

struct Reverse : DiffusionBase   // reverse delay
{
    DelayLine d[2];
    float counter = 0.0f;
    float fbState[2] {};
    void prepareFx() override { for (auto& x : d) x.prepare ((int) (sr * 6.5)); }
    void reset() override { d[0].clear(); d[1].clear(); counter = 0.0f; fbState[0] = fbState[1] = 0.0f; }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        // DRIFT knob sets playback speed: 0 = normal, up to +1 octave (centre ~ half way)
        const float speed = std::pow (2.0f, c.secondary * 2.0f - 1.0f) * (c.secondary < 0.02f ? 2.0f : 1.0f);
        const float rate = juce::jlimit (0.5f, 2.0f, c.secondary < 0.02f ? 1.0f : speed);
        const float len = juce::jmax (0.05f, c.timeSec) * (float) sr;
        const float wet = wetFromAmount (c.amount) * 1.2f;
        const float fb = c.amount > 0.5f ? (c.amount - 0.5f) * 1.3f : 0.0f;
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            counter += 1.0f;
            if (counter >= len) counter -= len;
            const float c2 = std::fmod (counter + len * 0.5f, len);
            const float g1 = std::sin (kPi * counter / len), g2 = std::sin (kPi * c2 / len);
            for (int k = 0; k < 2; ++k)
            {
                const float x = ch[k][i];
                d[k].push (x + fbState[k] * fb);
                const float y = d[k].read (1.0f + counter * (1.0f + rate)) * g1
                              + d[k].read (1.0f + c2 * (1.0f + rate)) * g2;
                fbState[k] = std::tanh (y);
                ch[k][i] = x + wet * y;
            }
        }
    }
};

//==============================================================================
//  TEXTURE  (secondary = Variation)
//==============================================================================
struct TextureBase : Effect
{
    double sr = 48000.0;
    void prepare (double s) override { sr = s; prepareFx(); reset(); }
    virtual void prepareFx() {}
};

struct Filter : TextureBase
{
    SVF f[2];
    OnePole tilt[2];
    void reset() override { for (int k = 0; k < 2; ++k) { f[k].reset(); tilt[k].reset(); } }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        // VARIATION picks the mode: low third = lowpass, middle = tilt, top = highpass.
        const int mode = c.secondary < 0.34f ? 0 : (c.secondary < 0.67f ? 1 : 2);
        const float sub = (c.secondary - (float) mode * 0.335f) / 0.335f; // position inside mode
        const float q = 0.6f + clamp01 (sub) * 5.0f;
        float* ch[2] = { L, R };
        if (mode == 0)
        {
            const float fc = 20000.0f * std::pow (0.004f, c.amount);
            for (int k = 0; k < 2; ++k) { f[k].set (fc, q, sr); for (int i = 0; i < n; ++i) ch[k][i] = f[k].lowpass (ch[k][i]); }
        }
        else if (mode == 2)
        {
            const float fc = 20.0f * std::pow (160.0f, c.amount);
            for (int k = 0; k < 2; ++k) { f[k].set (fc, q, sr); for (int i = 0; i < n; ++i) ch[k][i] = f[k].highpass (ch[k][i]); }
        }
        else
        {
            const float t = (c.amount - 0.5f) * 2.0f; // -1 dark ... +1 bright
            for (int k = 0; k < 2; ++k)
            {
                tilt[k].set (900.0f, sr);
                for (int i = 0; i < n; ++i)
                {
                    const float lo = tilt[k].lp (ch[k][i]);
                    const float hi = ch[k][i] - lo;
                    ch[k][i] = lo * (1.0f - 0.8f * t) + hi * (1.0f + 0.8f * t);
                }
            }
        }
    }
};

struct Squash : TextureBase
{
    EnvFollower env;
    void prepareFx() override { env.set (1.5f, 90.0f, sr); }
    void reset() override { env.reset(); }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float thr = dbToGain (-8.0f - 34.0f * c.amount);
        const float ratio = 4.0f + 16.0f * c.amount;
        const float makeup = dbToGain (16.0f * c.amount);
        const float drive = 1.0f + c.secondary * 6.0f;
        const float norm = 1.0f / std::tanh (drive);
        for (int i = 0; i < n; ++i)
        {
            const float e = env.process (juce::jmax (std::abs (L[i]), std::abs (R[i])));
            float g = 1.0f;
            if (e > thr) g = std::pow (thr / e, 1.0f - 1.0f / ratio);
            g *= makeup;
            L[i] = std::tanh (L[i] * g * drive) * norm * 0.8f;
            R[i] = std::tanh (R[i] * g * drive) * norm * 0.8f;
        }
    }
};

struct Cassette : TextureBase
{
    DelayLine d[2];
    SmoothNoise wow, dropNoise;
    Lfo flutter;
    OnePole lp[2];
    Rng hiss { 555u };
    void prepareFx() override
    {
        for (auto& x : d) x.prepare ((int) (sr * 0.06));
        wow.prepare (sr, 8080u); wow.setRate (0.7f);
        dropNoise.prepare (sr, 1212u); dropNoise.setRate (2.5f);
    }
    void reset() override { d[0].clear(); d[1].clear(); lp[0].reset(); lp[1].reset(); }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float a = c.amount;
        const float ms = (float) sr * 0.001f;
        const float wowD = a * 3.0f * ms, flutD = a * 0.25f * ms;
        const float fc = lerp (16000.0f, 3200.0f, a * (0.5f + 0.5f * c.secondary));
        lp[0].set (fc, sr); lp[1].set (fc * 0.95f, sr);
        const float hissAmt = 0.006f * a * a;
        for (int i = 0; i < n; ++i)
        {
            const float m = 12.0f * ms + wowD * wow.process() + flutD * flutter.sine (9.0f, sr);
            const float dn = dropNoise.process();
            const float drop = (a > 0.4f && dn > 1.0f - (a - 0.4f)) ? 0.35f : 1.0f;
            d[0].push (L[i]); d[1].push (R[i]);
            const float h = hiss.bipolar() * hissAmt;
            L[i] = std::tanh (lp[0].lp (d[0].read (m)) * 1.2f) / 1.2f * drop + h;
            R[i] = std::tanh (lp[1].lp (d[1].read (m)) * 1.2f) / 1.2f * drop + h;
        }
    }
};

struct Broken : TextureBase   // failing motorised machinery
{
    DelayLine d[2];
    Rng rng { 6060u };
    float delaySamps = 100.0f, speed = 1.0f, targetSpeed = 1.0f, gate = 1.0f, gateTarget = 1.0f;
    int eventCountdown = 0;
    void prepareFx() override { for (auto& x : d) x.prepare ((int) (sr * 1.2)); }
    void reset() override { d[0].clear(); d[1].clear(); delaySamps = 100.0f; speed = targetSpeed = 1.0f; gate = gateTarget = 1.0f; eventCountdown = 0; }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float a = c.amount;
        const float maxDelay = (float) sr * 1.0f;
        for (int i = 0; i < n; ++i)
        {
            if (--eventCountdown <= 0)
            {
                eventCountdown = (int) ((0.05f + rng.next() * (1.2f - a)) * (float) sr);
                const float r = rng.next();
                gateTarget = 1.0f; targetSpeed = 1.0f;
                if (r < 0.35f * a)       targetSpeed = 0.2f + rng.next() * 0.6f * (1.0f - c.secondary); // motor drags
                else if (r < 0.55f * a)  gateTarget = 0.0f;                                              // dropout
                else if (r < 0.65f * a)  targetSpeed = 1.15f;                                             // lurch forward
            }
            speed += (targetSpeed - speed) * 0.0005f;
            gate += (gateTarget - gate) * 0.004f;
            delaySamps += 1.0f - speed;
            if (delaySamps < 2.0f) delaySamps = 2.0f;
            if (delaySamps > maxDelay) { delaySamps = 100.0f; targetSpeed = 1.0f; }
            d[0].push (L[i]); d[1].push (R[i]);
            const float wl = d[0].read (delaySamps) * gate, wr = d[1].read (delaySamps * 1.001f) * gate;
            const float mix = juce::jmin (1.0f, a * 1.5f);
            L[i] = lerp (L[i], wl, mix);
            R[i] = lerp (R[i], wr, mix);
        }
    }
};

struct Interference : TextureBase   // telecom glitches, static, radio noise
{
    Rng rng { 909u };
    SVF noiseBand;
    float holdL = 0.0f, holdR = 0.0f, holdCount = 0.0f;
    int freeze = 0;
    float frozenL = 0.0f, frozenR = 0.0f, burst = 0.0f;
    void reset() override { noiseBand.reset(); holdCount = 0.0f; freeze = 0; burst = 0.0f; }
    void process (float* L, float* R, int n, const Ctrl& c) override
    {
        const float a = c.amount;
        const float v = c.secondary; // 0 = digital crush, 1 = radio static
        const float bits = 16.0f - a * 12.0f * (1.0f - 0.5f * v);
        const float q = std::pow (2.0f, bits - 1.0f);
        const float holdLen = 1.0f + a * 24.0f * (1.0f - v);
        noiseBand.set (1200.0f + 2000.0f * v, 1.5f, sr);
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            // sample-rate reduction
            holdCount += 1.0f;
            if (holdCount >= holdLen) { holdCount -= holdLen; holdL = l; holdR = r; }
            l = std::round (holdL * q) / q; r = std::round (holdR * q) / q;
            // glitch freeze
            if (freeze > 0) { --freeze; l = frozenL; r = frozenR; }
            else if (rng.next() < 0.00004f * a) { freeze = (int) ((0.01f + rng.next() * 0.06f) * (float) sr); frozenL = l; frozenR = r; }
            // crackle + radio bursts
            if (rng.next() < 0.0015f * a) l += rng.bipolar() * 0.3f * a, r += rng.bipolar() * 0.3f * a;
            if (rng.next() < 0.00005f * a * (0.3f + v)) burst = 1.0f;
            burst *= 0.99985f;
            const float nz = noiseBand.bandpass (rng.bipolar()) * (0.02f * a * v + burst * 0.15f * a);
            L[i] = lerp (L[i], l, juce::jmin (1.0f, a * 2.0f)) + nz;
            R[i] = lerp (R[i], r, juce::jmin (1.0f, a * 2.0f)) + nz;
        }
    }
};

//==============================================================================
// A module = one slot holding 5 selectable effects.
class Module
{
public:
    enum Kind { Character = 0, Movement, Diffusion, Texture };

    explicit Module (Kind k) : kind (k)
    {
        switch (k)
        {
            case Character: fx[0] = std::make_unique<Drive>();   fx[1] = std::make_unique<Sweeten>(); fx[2] = std::make_unique<Fuzz>();     fx[3] = std::make_unique<Howl>();   fx[4] = std::make_unique<Swell>(); break;
            case Movement:  fx[0] = std::make_unique<Doubler>(); fx[1] = std::make_unique<Vibrato>(); fx[2] = std::make_unique<Phaser>();   fx[3] = std::make_unique<Tremolo>(); fx[4] = std::make_unique<Pitch>(); break;
            case Diffusion: fx[0] = std::make_unique<Cascade>(); fx[1] = std::make_unique<Reels>();   fx[2] = std::make_unique<Space>();    fx[3] = std::make_unique<Collage>(); fx[4] = std::make_unique<Reverse>(); break;
            case Texture:   fx[0] = std::make_unique<Filter>();  fx[1] = std::make_unique<Squash>();  fx[2] = std::make_unique<Cassette>(); fx[3] = std::make_unique<Broken>(); fx[4] = std::make_unique<Interference>(); break;
        }
    }

    void prepare (double s)
    {
        sr = s;
        for (auto& f : fx) f->prepare (s);
        tiltLp[0].set (700.0f, s); tiltLp[1].set (700.0f, s);
        tiltLp[0].reset(); tiltLp[1].reset();
        blend = 0.0f; // fade in from silence after (re)preparing
    }

    void reset() { for (auto& f : fx) f->reset(); }

    // Processes in place. 'active' false -> effect bypassed (with a short crossfade).
    void process (float* L, float* R, int n, int type, bool active, float volGain, const Ctrl& c, float wetDry = 1.0f)
    {
        if (type != current)
        {
            fx[(size_t) type]->reset();
            current = type;
        }
        const float target = active ? 1.0f : 0.0f;
        if (! active && blend <= 0.0001f) { blend = 0.0f; return; }

        if (dryCopyL.size() < (size_t) n) { dryCopyL.resize ((size_t) n); dryCopyR.resize ((size_t) n); }
        std::copy (L, L + n, dryCopyL.begin());
        std::copy (R, R + n, dryCopyR.begin());

        fx[(size_t) current]->process (L, R, n, c);

        if (kind == Character)
        {
            const float t = (c.primary - 0.5f) * 2.0f;
            for (int i = 0; i < n; ++i)
            {
                const float lo = tiltLp[0].lp (L[i]);
                L[i] = lo * (1.0f - 0.7f * t) + (L[i] - lo) * (1.0f + 0.7f * t);
                const float lo2 = tiltLp[1].lp (R[i]);
                R[i] = lo2 * (1.0f - 0.7f * t) + (R[i] - lo2) * (1.0f + 0.7f * t);
            }
        }

        const float step = (target - blend) / (float) n;
        for (int i = 0; i < n; ++i)
        {
            blend += step;
            const float b = blend * wetDry;
            L[i] = lerp (dryCopyL[(size_t) i], L[i] * volGain, b);
            R[i] = lerp (dryCopyR[(size_t) i], R[i] * volGain, b);
        }
        blend = target;
    }

    Kind kind;
private:
    std::array<std::unique_ptr<Effect>, 5> fx;
    OnePole tiltLp[2];
    std::vector<float> dryCopyL, dryCopyR;
    double sr = 48000.0;
    int current = 0;
    float blend = 1.0f;
};
} // namespace prism
