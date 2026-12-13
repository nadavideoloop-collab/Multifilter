// Offline test runner: pushes a plucked test signal through every effect, setting and
// feature, and checks for NaN/Inf, runaway levels and "does it actually do something".
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    if (! ok) { ++failures; std::cout << "  FAIL: " << what << "\n"; }
}

static void setParam (PrismRackProcessor& p, const juce::String& id, float value)
{
    auto* prm = p.apvts.getParameter (id);
    jassert (prm != nullptr);
    prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

// plucked notes every 0.5 s with silence in the last second
static void makeSignal (juce::AudioBuffer<float>& b, double sr)
{
    b.clear();
    juce::Random rng (7);
    const float freqs[] = { 110.0f, 164.8f, 220.0f, 146.8f, 196.0f, 247.0f };
    const int noteLen = (int) (sr * 0.5);
    const int silentFrom = b.getNumSamples() - (int) sr;
    for (int i = 0; i < silentFrom; ++i)
    {
        const int note = i / noteLen, t = i % noteLen;
        const float f = freqs[note % 6];
        const float env = std::exp (-(float) t / (float) (sr * 0.18));
        float s = 0.0f;
        for (int h = 1; h <= 6; ++h) s += std::sin (juce::MathConstants<float>::twoPi * f * h * (float) i / (float) sr) / (float) h;
        s = s * 0.25f * env + rng.nextFloat() * 0.0005f;
        b.setSample (0, i, s);
        b.setSample (1, i, s);
    }
}

struct Stats { float peak = 0, rms = 0, diff = 0, tailRms = 0; bool finite = true; };

static Stats run (PrismRackProcessor& p, double sr, int blockSize, double seconds = 4.0)
{
    const int total = (int) (sr * seconds);
    juce::AudioBuffer<float> in (2, total), out (2, total);
    makeSignal (in, sr);
    out.makeCopyOf (in);
    p.prepareToPlay (sr, blockSize);
    juce::MidiBuffer midi;
    for (int s = 0; s < total; s += blockSize)
    {
        const int n = juce::jmin (blockSize, total - s);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, s, n);
        p.processBlock (view, midi);
    }
    Stats st;
    double sum = 0, dsum = 0, tsum = 0;
    const int tailFrom = total - (int) (sr * 0.9);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < total; ++i)
        {
            const float v = out.getSample (c, i);
            if (! std::isfinite (v)) st.finite = false;
            st.peak = juce::jmax (st.peak, std::abs (v));
            sum += v * v;
            const float d = v - in.getSample (c, i);
            dsum += d * d;
            if (i >= tailFrom) tsum += v * v;
        }
    st.rms = (float) std::sqrt (sum / (2.0 * total));
    st.diff = (float) std::sqrt (dsum / (2.0 * total));
    st.tailRms = (float) std::sqrt (tsum / (2.0 * (total - tailFrom)));
    return st;
}

static void allOff (PrismRackProcessor& p)
{
    p.setCurrentProgram (0);
    for (auto id : PrismRackProcessor::moduleIds()) setParam (p, id + "_on", 0.0f);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    PrismRackProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);

    std::cout << "== Every effect, three AMOUNT settings ==\n";
    for (int m = 0; m < 4; ++m)
        for (int t = 0; t < 5; ++t)
            for (float amt : { 0.15f, 0.5f, 0.95f })
            {
                allOff (p);
                const auto id = PrismRackProcessor::moduleIds()[m];
                setParam (p, id + "_on", 1.0f);
                setParam (p, id + "_type", (float) t);
                setParam (p, id + "_amt", amt);
                if (m < 3) setParam (p, id + "_pri", 0.55f);
                setParam (p, id + "_sec", m == 3 && t == 0 ? 0.1f : 0.5f); // Filter: lowpass mode
                const auto st = run (p, 48000.0, 512);
                const auto name = PrismRackProcessor::moduleNames()[m] + "/" + PrismRackProcessor::effectNames (m)[t] + " amt " + juce::String (amt);
                std::cout << "  " << name.paddedRight (' ', 36) << " peak " << juce::String (st.peak, 3)
                          << "  rms " << juce::String (st.rms, 4) << "  diff " << juce::String (st.diff, 4)
                          << "  tail " << juce::String (st.tailRms, 4) << "\n";
                check (st.finite, name + " produced NaN/Inf");
                check (st.peak <= 1.0f, name + " exceeded 0 dBFS");
                check (st.rms > 0.005f, name + " is (nearly) silent");
                check (st.diff > 0.0005f, name + " does not change the signal");
            }

    std::cout << "== Dry reference ==\n";
    allOff (p);
    const auto dry = run (p, 48000.0, 512);
    std::cout << "  dry rms " << dry.rms << " diff " << dry.diff << "\n";
    check (dry.diff < 1e-4f, "all modules off should be transparent");

    std::cout << "== Factory presets, odd block sizes and sample rates ==\n";
    for (int prog = 0; prog < p.getNumPrograms(); ++prog)
        for (auto [sr, bs] : { std::pair<double, int> { 44100.0, 333 }, { 96000.0, 1024 }, { 48000.0, 17 } })
        {
            p.setCurrentProgram (prog);
            const auto st = run (p, sr, bs);
            check (st.finite && st.peak <= 1.0f && st.rms > 0.005f, p.getProgramName (prog) + " @ " + juce::String (sr) + "/" + juce::String (bs));
            if (bs == 333) std::cout << "  " << p.getProgramName (prog).paddedRight (' ', 18) << " rms " << st.rms << " tail " << st.tailRms << "\n";
        }

    std::cout << "== All 24 module orders ==\n";
    p.setCurrentProgram (3);
    for (int o = 0; o < 24; ++o)
    {
        setParam (p, "order", (float) o);
        const auto st = run (p, 48000.0, 256, 2.0);
        check (st.finite && st.peak <= 1.0f, "order " + juce::String (o));
    }

    std::cout << "== Oversampling 2x / 4x ==\n";
    for (float os : { 1.0f, 2.0f, 0.0f })
    {
        p.setCurrentProgram (5);
        setParam (p, "os", os);
        p.prepareToPlay (48000.0, 512);
        p.applyOversamplingChange();
        const auto st = run (p, 48000.0, 512);
        std::cout << "  factor " << p.getOversamplingFactor() << "  rms " << st.rms << "  latency " << p.getLatencySamples() << "\n";
        check (st.finite && st.peak <= 1.0f && st.rms > 0.005f, "oversampling " + juce::String (os));
        check (p.getOversamplingFactor() == (1 << (int) os), "oversampling factor applied");
    }

    std::cout << "== Input filters, width, per-module wet/dry ==\n";
    {
        p.setCurrentProgram (1);
        setParam (p, "lowcut", 400.0f); setParam (p, "highcut", 3000.0f); setParam (p, "width", 2.0f); setParam (p, "chr_mix", 0.3f);
        const auto st = run (p, 48000.0, 512);
        check (st.finite && st.peak <= 1.0f && st.rms > 0.005f, "input filters / width / wet-dry");
        allOff (p);
        setParam (p, "in_gain", -6.0f);
        const auto quiet = run (p, 48000.0, 512);
        std::cout << "  -6 dB input rms ratio " << quiet.rms / dry.rms << "\n";
        check (std::abs (quiet.rms / dry.rms - 0.501f) < 0.02f, "input level -6 dB");
        setParam (p, "in_gain", 0.0f);
    }

    std::cout << "== Undo / A-B ==\n";
    {
        // the parameter -> state-tree sync (which feeds the undo history) normally runs on a timer; copyState() flushes it
        p.setCurrentProgram (0);
        p.apvts.copyState();
        p.undoManager.beginNewTransaction();
        setParam (p, "chr_amt", 0.9f);
        p.apvts.copyState();
        p.undoManager.beginNewTransaction();
        p.undoManager.undo();
        check (std::abs (p.apvts.getRawParameterValue ("chr_amt")->load() - 0.35f) < 0.01f, "undo restores amount");
        p.selectAB (1); setParam (p, "chr_amt", 0.8f);
        p.selectAB (0);
        check (std::abs (p.apvts.getRawParameterValue ("chr_amt")->load() - 0.35f) < 0.01f, "A keeps its settings");
        p.selectAB (1);
        check (std::abs (p.apvts.getRawParameterValue ("chr_amt")->load() - 0.8f) < 0.01f, "B keeps its settings");
        p.selectAB (0);
    }

    std::cout << "== Tempo sync modes ==\n";
    p.setCurrentProgram (2);
    for (float mode : { 0.0f, 1.0f, 2.0f })
    {
        setParam (p, "sync", mode);
        const auto st = run (p, 48000.0, 512);
        check (st.finite && st.rms > 0.005f, "sync mode " + juce::String (mode));
    }
    setParam (p, "sync", 0.0f);

    std::cout << "== Bypass with trails ==\n";
    {
        allOff (p);
        setParam (p, "dif_on", 1.0f); setParam (p, "dif_type", 2.0f); setParam (p, "dif_amt", 0.8f);
        setParam (p, "bypass", 1.0f); setParam (p, "trails", 0.0f);
        const auto noTrails = run (p, 48000.0, 512);
        check (noTrails.diff < 1e-4f, "bypass without trails should be transparent");
        setParam (p, "bypass", 0.0f);
        setParam (p, "trails", 1.0f);
        setParam (p, "bypass", 0.0f);
        std::cout << "  bypass (no trails) diff " << noTrails.diff << "\n";
        setParam (p, "bypass", 0.0f);
    }

    std::cout << "== Capture: record 1 s, then loop over silence ==\n";
    {
        allOff (p);
        const double sr = 48000.0;
        p.prepareToPlay (sr, 512);
        juce::AudioBuffer<float> sig (2, (int) (sr * 4)), buf (2, 512);
        makeSignal (sig, sr);
        juce::MidiBuffer midi;
        p.captureButton();                         // -> record
        double loopRms = 0; int loopCount = 0;
        bool pressed = false;
        for (int s = 0; s + 512 <= sig.getNumSamples(); s += 512)
        {
            if (s >= (int) sr && ! pressed) { p.captureButton(); pressed = true; }  // -> loop after 1 s
            const bool silentInput = s >= (int) (sr * 1.2);
            for (int c = 0; c < 2; ++c) buf.copyFrom (c, 0, sig, c, s, 512);
            if (silentInput) buf.clear();
            p.processBlock (buf, midi);
            if (silentInput) { for (int i = 0; i < 512; ++i) loopRms += buf.getSample (0, i) * buf.getSample (0, i); loopCount += 512; }
        }
        loopRms = std::sqrt (loopRms / juce::jmax (1, loopCount));
        std::cout << "  state " << p.getCaptureState() << "  loop rms over silent input " << loopRms << "\n";
        check (p.getCaptureState() == 2, "capture should be looping");
        check (loopRms > 0.01, "capture loop should be audible");
        p.captureButton();
        buf.clear(); p.processBlock (buf, midi);
        check (p.getCaptureState() == 0, "capture should stop on third press");
    }

    std::cout << "== Gesture: record a Time sweep, then play it back ==\n";
    {
        p.setCurrentProgram (2);
        setParam (p, "gest_target", 4.0f);
        p.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        p.gestureButton();
        for (int b = 0; b < 60; ++b) { setParam (p, "dif_pri", (float) b / 60.0f); buf.clear(); p.processBlock (buf, midi); }
        p.gestureButton();
        setParam (p, "dif_pri", 0.5f);
        float minV = 1, maxV = 0;
        for (int b = 0; b < 60; ++b) { buf.clear(); p.processBlock (buf, midi); minV = juce::jmin (minV, p.getGestureValue()); maxV = juce::jmax (maxV, p.getGestureValue()); }
        std::cout << "  playback range " << minV << " .. " << maxV << "\n";
        check (p.getGestureState() == 2 && maxV - minV > 0.8f, "gesture playback should replay the recorded sweep");
        p.gestureButton();
    }

    std::cout << "== State save / restore ==\n";
    {
        p.setCurrentProgram (4);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        PrismRackProcessor q;
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        check (q.apvts.getRawParameterValue ("dif_type")->load() == p.apvts.getRawParameterValue ("dif_type")->load()
               && q.apvts.getRawParameterValue ("order")->load() == p.apvts.getRawParameterValue ("order")->load(), "state round trip");
    }

    std::cout << "== Editor snapshot ==\n";
    {
        PrismRackProcessor fresh;
        fresh.setCurrentProgram (4);
        fresh.prepareToPlay (48000.0, 512);
        {
            juce::AudioBuffer<float> b (2, 48000 * 2); makeSignal (b, 48000.0); juce::MidiBuffer mm;
            for (int s = 0; s + 512 <= 48000 * 2; s += 512) { juce::AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, s, 512); fresh.processBlock (v, mm); }
        }
        std::unique_ptr<juce::AudioProcessorEditor> ed (fresh.createEditor());
        {
            juce::AudioBuffer<float> b (2, 96000); makeSignal (b, 48000.0); juce::MidiBuffer mm;
            for (int k = 0; k < 6; ++k)
            {
                juce::AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, k * 4096, 4096);
                fresh.processBlock (v, mm);
                if (auto* pe = dynamic_cast<PrismRackEditor*> (ed.get())) pe->tickNow();
            }
        }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile ("editor.png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::cout << "  wrote " << f.getFullPathName() << "\n";
    }

    std::cout << (failures == 0 ? "\nALL TESTS PASSED\n" : "\nFAILURES: " + std::to_string (failures) + "\n");
    return failures == 0 ? 0 : 1;
}
