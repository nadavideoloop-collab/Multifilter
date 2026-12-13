#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

using namespace prism;

//==============================================================================
// Metadata
const juce::StringArray& PrismRackProcessor::moduleIds()
{
    static const juce::StringArray ids { "chr", "mov", "dif", "tex" };
    return ids;
}

const juce::StringArray& PrismRackProcessor::moduleNames()
{
    static const juce::StringArray n { "CHARACTER", "MOVEMENT", "DIFFUSION", "TEXTURE" };
    return n;
}

const juce::StringArray& PrismRackProcessor::effectNames (int module)
{
    static const juce::StringArray names[4] = {
        { "Drive", "Sweeten", "Fuzz", "Howl", "Swell" },
        { "Doubler", "Vibrato", "Phaser", "Tremolo", "Pitch" },
        { "Cascade", "Reels", "Space", "Collage", "Reverse" },
        { "Filter", "Squash", "Cassette", "Broken", "Interference" } };
    return names[juce::jlimit (0, 3, module)];
}

static std::vector<std::array<int, 4>> makePermutations()
{
    std::vector<std::array<int, 4>> perms;
    std::array<int, 4> a { 0, 1, 2, 3 };
    do { perms.push_back (a); } while (std::next_permutation (a.begin(), a.end()));
    return perms;
}

static const std::vector<std::array<int, 4>>& permutations()
{
    static const auto perms = makePermutations();
    return perms;
}

const juce::StringArray& PrismRackProcessor::orderNames()
{
    static const juce::StringArray names = []
    {
        const char* shortNames[] = { "CHR", "MOV", "DIF", "TEX" };
        juce::StringArray s;
        for (auto& perm : permutations())
            s.add (juce::String (shortNames[perm[0]]) + " > " + shortNames[perm[1]] + " > "
                   + shortNames[perm[2]] + " > " + shortNames[perm[3]]);
        return s;
    }();
    return names;
}

const juce::StringArray& PrismRackProcessor::gestureTargetNames()
{
    static const juce::StringArray n { "Tilt", "Character Amount", "Rate", "Movement Amount",
                                       "Time", "Diffusion Amount", "Texture Amount", "Mix" };
    return n;
}


const std::array<int, 4>& PrismRackProcessor::orderPermutation (int index)
{
    return permutations()[(size_t) juce::jlimit (0, 23, index)];
}

int PrismRackProcessor::orderIndexFor (const std::array<int, 4>& perm)
{
    for (size_t i = 0; i < permutations().size(); ++i)
        if (permutations()[i] == perm) return (int) i;
    return 0;
}

const juce::StringArray& PrismRackProcessor::presetCategories()
{
    static const juce::StringArray c { "Basic", "Drive", "Modulation / Lo-Fi", "Ambient", "Glitch" };
    return c;
}

//==============================================================================
static const float kBeatDivs[] = { 0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 2.0f / 3.0f, 1.0f, 1.5f, 2.0f, 4.0f };

juce::AudioProcessorValueTreeState::ParameterLayout PrismRackProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto pct = [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + "%"; };
    auto dB  = [] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; };
    auto hz  = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz"; };

    const char* priNames[] = { "Tilt", "Rate", "Time", nullptr };
    const char* secNames[] = { "Sensitivity", "Drift", "Drift", "Variation" };
    const float defAmt[] = { 0.35f, 0.3f, 0.35f, 0.0f };
    const bool defOn[] = { true, true, true, false };

    for (int m = 0; m < 4; ++m)
    {
        const auto id = moduleIds()[m];
        const auto nm = moduleNames()[m].toLowerCase();
        const auto nice = nm.substring (0, 1).toUpperCase() + nm.substring (1);
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id + "_type", 1 }, nice + " Effect", effectNames (m), 0));
        layout.add (std::make_unique<AudioParameterBool>   (ParameterID { id + "_on", 1 }, nice + " On", defOn[m]));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { id + "_amt", 1 }, nice + " Amount",
                        NormalisableRange<float> (0.0f, 1.0f), defAmt[m], AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
        if (priNames[m] != nullptr)
        {
            std::function<String (float, int)> priText = pct;
            if (m == 0) priText = [] (float v, int) { const int t = roundToInt ((v - 0.5f) * 200.0f); return t == 0 ? String ("Flat") : (t < 0 ? "Dark " + String (-t) : "Bright " + String (t)); };
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "_pri", 1 }, String (priNames[m]),
                            NormalisableRange<float> (0.0f, 1.0f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (priText)));
        }
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "_sec", 1 }, nice + " " + secNames[m],
                        NormalisableRange<float> (0.0f, 1.0f), m == 0 ? 0.5f : 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "_vol", 1 }, nice + " Effect Vol",
                        NormalisableRange<float> (-18.0f, 12.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (dB)));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "_mix", 1 }, nice + " Wet/Dry",
                        NormalisableRange<float> (0.0f, 1.0f), 1.0f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id + "_dual", 1 }, nice + " In Bypass", true));
    }

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix", NormalisableRange<float> (0.0f, 1.0f), 1.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Master", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (dB)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "in_gain", 1 }, "Input Level", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (dB)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "lowcut", 1 }, "Low Cut", NormalisableRange<float> (20.0f, 1000.0f, 0.1f, 0.35f), 20.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction ([hz] (float v, int n) { return v <= 20.5f ? String ("Off") : hz (v, n); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "highcut", 1 }, "High Cut", NormalisableRange<float> (1000.0f, 20000.0f, 1.0f, 0.4f), 20000.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction ([hz] (float v, int n) { return v >= 19990.0f ? String ("Off") : hz (v, n); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Stereo Width", NormalisableRange<float> (0.0f, 2.0f), 1.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "limiter", 1 }, "Output Limiter", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "os", 1 }, "Oversampling", StringArray { "1x", "2x", "4x" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "order", 1 }, "Module Order", orderNames(), 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "trails", 1 }, "Trails", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "sync", 1 }, "Tempo Mode", StringArray { "Free", "Tap", "Host" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "tempo", 1 }, "Tempo", NormalisableRange<float> (40.0f, 240.0f, 0.1f), 120.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " BPM"; })));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "cap_pos", 1 }, "Capture Position", StringArray { "Pre FX", "Post FX" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "cap_lvl", 1 }, "Capture Level", NormalisableRange<float> (0.0f, 1.0f), 0.8f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "gest_target", 1 }, "Gesture Target", gestureTargetNames(), 4));
    return layout;
}

//==============================================================================
PrismRackProcessor::PrismRackProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "PARAMS", createLayout())
{
    modules[0] = std::make_unique<Module> (Module::Character);
    modules[1] = std::make_unique<Module> (Module::Movement);
    modules[2] = std::make_unique<Module> (Module::Diffusion);
    modules[3] = std::make_unique<Module> (Module::Texture);

    for (int m = 0; m < 4; ++m)
    {
        const auto id = moduleIds()[m];
        pType[m] = p (id + "_type"); pOn[m] = p (id + "_on"); pAmt[m] = p (id + "_amt");
        pPri[m] = m < 3 ? p (id + "_pri") : nullptr;
        pSec[m] = p (id + "_sec"); pVol[m] = p (id + "_vol"); pDual[m] = p (id + "_dual"); pWet[m] = p (id + "_mix");
    }
    pMix = p ("mix"); pOut = p ("out"); pOrder = p ("order"); pBypass = p ("bypass"); pTrails = p ("trails");
    pSync = p ("sync"); pTempo = p ("tempo"); pCapPos = p ("cap_pos"); pCapLvl = p ("cap_lvl"); pGestTarget = p ("gest_target");
    pInGain = p ("in_gain"); pLowCut = p ("lowcut"); pHighCut = p ("highcut"); pWidth = p ("width"); pLimiter = p ("limiter"); pOs = p ("os");

    apvts.addParameterListener ("os", this);
}

PrismRackProcessor::~PrismRackProcessor()
{
    apvts.removeParameterListener ("os", this);
    cancelPendingUpdate();
}

bool PrismRackProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    if (in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono()) return false;
    return ! (out == juce::AudioChannelSet::mono() && in == juce::AudioChannelSet::stereo());
}

void PrismRackProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = juce::jmax (32, samplesPerBlock);
    dryBuffer.setSize (2, maxBlock);
    workBuffer.setSize (2, maxBlock);
    tailBuffer.setSize (2, kSub);
    captureBuf.setSize (2, (int) (sampleRate * 30.0) + 1);
    captureBuf.clear();
    // sized for the highest oversampling factor so it never reallocates later
    gestureBuf.assign ((size_t) (sampleRate * 4.0 * 20.0 / kSub) + 1, 0.0f);

    for (int i = 0; i < 2; ++i)
    {
        oversampler[i] = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) (i + 1),
                            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        oversampler[i]->initProcessing ((size_t) maxBlock);
    }
    for (int c = 0; c < 2; ++c) { lowCut[c].reset(); highCut[c].reset(); }
    lastMix = lastOut = lastWidth = lastIn = -1.0f;

    prepareChain (1 << juce::jlimit (0, 2, (int) pOs->load()));
}

void PrismRackProcessor::prepareChain (int factor)
{
    osFactor = factor;
    const double esr = sr * factor;
    for (auto& m : modules) m->prepare (esr);
    smoothCoef = 1.0f - std::exp (-(float) kSub / (0.02f * (float) esr));
    driftNoise[0].prepare (esr, 1001u);
    driftNoise[1].prepare (esr, 2002u);
    for (auto* s : { sAmt, sPri, sSec, sVol, sWet }) for (int i = 0; i < 4; ++i) s[i].init = false;
    for (auto& o : oversampler) if (o) o->reset();
    gestureState.store (0); gestureLen = 0; gestureLenAtomic.store (0);
    setLatencySamples (factor > 1 && oversampler[factor == 2 ? 0 : 1]
                         ? juce::roundToInt (oversampler[factor == 2 ? 0 : 1]->getLatencyInSamples()) : 0);
}

void PrismRackProcessor::parameterChanged (const juce::String& id, float)
{
    if (id == "os") triggerAsyncUpdate();
}

void PrismRackProcessor::applyOversamplingChange()
{
    const int wanted = 1 << juce::jlimit (0, 2, (int) pOs->load());
    if (wanted == osFactor || oversampler[0] == nullptr) return;
    suspendProcessing (true);   // waits for the audio callback to finish
    prepareChain (wanted);
    suspendProcessing (false);
}

//==============================================================================
void PrismRackProcessor::captureButton()
{
    const int s = captureState.load();
    captureRequest.store (s == 0 ? 1 : (s == 1 ? 2 : 0));
}

void PrismRackProcessor::captureClear() { captureRequest.store (0); }

float PrismRackProcessor::getCaptureProgress() const
{
    const int s = captureState.load();
    if (s == 1) return (float) captureWrite / (float) juce::jmax (1, captureBuf.getNumSamples());
    if (s == 2 && captureLen > 0) return (float) captureRead / (float) captureLen;
    return 0.0f;
}

void PrismRackProcessor::gestureButton()
{
    const int s = gestureState.load();
    gestureRequest.store (s == 0 ? 1 : (s == 1 ? 2 : 0));
}

void PrismRackProcessor::gestureClear() { gestureRequest.store (0); }

void PrismRackProcessor::tapTempo()
{
    const auto now = (juce::int64) juce::Time::getMillisecondCounterHiRes();
    const auto dt = (double) (now - lastTapMs);
    lastTapMs = now;
    if (dt > 2000.0 || dt < 200.0) { tapIntervals.clear(); return; }
    tapIntervals.push_back (dt);
    if (tapIntervals.size() > 4) tapIntervals.erase (tapIntervals.begin());
    double sum = 0.0;
    for (auto v : tapIntervals) sum += v;
    const float bpm = (float) juce::jlimit (40.0, 240.0, 60000.0 / (sum / (double) tapIntervals.size()));
    if (auto* t = apvts.getParameter ("tempo")) t->setValueNotifyingHost (t->convertTo0to1 (bpm));
    if (auto* s = apvts.getParameter ("sync"))
        if (s->convertFrom0to1 (s->getValue()) < 0.5f) s->setValueNotifyingHost (s->convertTo0to1 (1.0f));
}

//==============================================================================
void PrismRackProcessor::processCapture (juce::AudioBuffer<float>& buffer, int start, int n)
{
    const int st = captureState.load();
    if (st == 0) return;
    const int maxLen = captureBuf.getNumSamples();
    const int fade = juce::jmax (64, (int) (sr * 0.02));
    const float lvl = pCapLvl->load();

    if (st == 1)
    {
        for (int i = 0; i < n; ++i)
        {
            if (captureWrite >= maxLen)
            {
                captureLen = maxLen;
                captureRead = fade;
                captureState.store (2);
                captureFadeIn = 0.0f;
                processCapture (buffer, start + i, n - i);
                return;
            }
            for (int c = 0; c < 2; ++c)
                captureBuf.setSample (c, captureWrite, buffer.getSample (c, start + i));
            ++captureWrite;
        }
        return;
    }

    for (int i = 0; i < n; ++i)
    {
        float s[2];
        for (int c = 0; c < 2; ++c)
        {
            float v = captureBuf.getSample (c, captureRead);
            if (captureRead >= captureLen - fade)
            {
                const float t = (float) (captureLen - captureRead) / (float) fade;
                v = v * t + captureBuf.getSample (c, captureRead - (captureLen - fade)) * (1.0f - t);
            }
            s[c] = v;
        }
        if (++captureRead >= captureLen) captureRead = fade;
        captureFadeIn = juce::jmin (1.0f, captureFadeIn + 1.0f / (float) fade);
        for (int c = 0; c < 2; ++c)
            buffer.addSample (c, start + i, s[c] * lvl * captureFadeIn);
    }
}

//==============================================================================
void PrismRackProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int c = numIn; c < numOut; ++c) buffer.clear (c, 0, numSamples);
    if (numSamples == 0) return;

    if (workBuffer.getNumSamples() < numSamples)
    {
        // host sent a bigger block than announced: grow (rare) and re-init oversampling
        workBuffer.setSize (2, numSamples, false, false, true);
        dryBuffer.setSize (2, numSamples, false, false, true);
    }
    auto& work = workBuffer;
    work.copyFrom (0, 0, buffer, 0, 0, numSamples);
    work.copyFrom (1, 0, buffer, numIn > 1 ? 1 : 0, 0, numSamples);

    // ---- capture / gesture requests
    if (const int req = captureRequest.exchange (-1); req >= 0)
    {
        if (req == 1) { captureWrite = 0; captureState.store (1); }
        else if (req == 2)
        {
            const int fade = juce::jmax (64, (int) (sr * 0.02));
            if (captureWrite > fade * 3) { captureLen = captureWrite; captureRead = fade; captureFadeIn = 0.0f; captureState.store (2); }
            else captureState.store (0);
        }
        else captureState.store (0);
    }
    if (const int req = gestureRequest.exchange (-1); req >= 0)
    {
        if (req == 1) { gestureLen = 0; gestureTargetIdx = juce::jlimit (0, 7, (int) pGestTarget->load()); gestureState.store (1); }
        else if (req == 2) { if (gestureLen > 4) { gestureRead = 0; gestureState.store (2); } else gestureState.store (0); }
        else gestureState.store (0);
    }

    // ---- tempo
    float bpm = pTempo->load();
    const int syncMode = (int) pSync->load();
    if (syncMode == 2)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto hostBpm = pos->getBpm()) bpm = (float) *hostBpm;
    currentBpm.store (bpm);

    // ---- input stage: level, low cut, high cut, meter
    {
        const float inG = dbToGain (pInGain->load());
        if (lastIn < 0.0f) lastIn = inG;
        work.applyGainRamp (0, numSamples, lastIn, inG);
        lastIn = inG;
        const float lc = pLowCut->load(), hc = pHighCut->load();
        for (int c = 0; c < 2; ++c)
        {
            auto* d = work.getWritePointer (c);
            if (lc > 20.5f) { lowCut[c].set (lc, 0.707f, sr); for (int i = 0; i < numSamples; ++i) d[i] = lowCut[c].highpass (d[i]); }
            if (hc < 19990.0f) { highCut[c].set (hc, 0.707f, sr); for (int i = 0; i < numSamples; ++i) d[i] = highCut[c].lowpass (d[i]); }
            const float pk = work.getMagnitude (c, 0, numSamples);
            if (pk > inPeak[c].load()) inPeak[c].store (pk);
        }
    }

    const bool capPost = pCapPos->load() > 0.5f;
    if (! capPost) processCapture (work, 0, numSamples);

    for (int c = 0; c < 2; ++c) dryBuffer.copyFrom (c, 0, work, c, 0, numSamples);

    // ---- effect chain (optionally oversampled), in chunks of at most maxBlock
    const auto& perm = permutations()[(size_t) juce::jlimit (0, 23, (int) pOrder->load())];
    const bool bypass = pBypass->load() > 0.5f;
    const bool trails = pTrails->load() > 0.5f;
    const double esr = sr * osFactor;
    auto* os = osFactor == 2 ? oversampler[0].get() : (osFactor == 4 ? oversampler[1].get() : nullptr);
    const int scopeEvery = 8 * osFactor;

    for (int chunkStart = 0; chunkStart < numSamples; chunkStart += maxBlock)
    {
        const int chunkLen = juce::jmin (maxBlock, numSamples - chunkStart);
        float* chans[2] = { work.getWritePointer (0, chunkStart), work.getWritePointer (1, chunkStart) };
        juce::dsp::AudioBlock<float> block (chans, 2, (size_t) chunkLen);
        juce::dsp::AudioBlock<float> up = os != nullptr ? os->processSamplesUp (block) : block;
        float* L = up.getChannelPointer (0);
        float* R = up.getChannelPointer (1);
        const int total = (int) up.getNumSamples();

        for (int start = 0; start < total; start += kSub)
        {
            const int n = juce::jmin (kSub, total - start);

            float tAmt[4], tPri[4], tSec[4], tMix = pMix->load();
            for (int m = 0; m < 4; ++m)
            {
                tAmt[m] = pAmt[m]->load();
                tPri[m] = pPri[m] != nullptr ? pPri[m]->load() : 0.5f;
                tSec[m] = pSec[m]->load();
            }

            // gesture record / playback (control rate)
            const int gs = gestureState.load();
            auto targetRef = [&] (int idx) -> float&
            {
                switch (idx)
                {
                    case 0: return tPri[0]; case 1: return tAmt[0];
                    case 2: return tPri[1]; case 3: return tAmt[1];
                    case 4: return tPri[2]; case 5: return tAmt[2];
                    case 6: return tAmt[3]; default: return tMix;
                }
            };
            const int gMax = juce::jmin ((int) gestureBuf.size(), (int) (esr * 20.0 / kSub));
            if (gs == 1)
            {
                float& v = targetRef (gestureTargetIdx);
                if (gestureLen < gMax) gestureBuf[(size_t) gestureLen++] = v;
                else { gestureRead = 0; gestureState.store (2); }
                gestureOut.store (v);
                gestureLenAtomic.store (gestureLen);
            }
            else if (gs == 2 && gestureLen > 0)
            {
                const float v = gestureBuf[(size_t) gestureRead];
                gesturePlayAtomic.store (gestureRead);
                if (++gestureRead >= gestureLen) gestureRead = 0;
                targetRef (gestureTargetIdx) = v;
                gestureOut.store (v);
            }
            gestureMixOverride = (gs == 2 && gestureTargetIdx == 7) ? tMix : -1.0f;

            for (int pos = 0; pos < 4; ++pos)
            {
                const int m = perm[(size_t) pos];
                Ctrl c;
                c.sr = esr;
                c.amount = sAmt[m].next (tAmt[m], smoothCoef);
                c.primary = sPri[m].next (tPri[m], smoothCoef);
                c.secondary = sSec[m].next (tSec[m], smoothCoef);
                const float vol = dbToGain (sVol[m].next (pVol[m]->load(), smoothCoef));
                const float wet = sWet[m].next (pWet[m]->load(), smoothCoef);

                if (m == 1 || m == 2)
                {
                    auto& dn = driftNoise[m - 1];
                    dn.setRate (0.25f + c.secondary * 3.0f);
                    float noise = 0.0f;
                    for (int i = 0; i < n; ++i) noise = dn.process();
                    c.driftMod = noise * c.secondary;
                }
                if (m == 1)
                {
                    if (syncMode == 0) c.rateHz = 0.05f * std::pow (300.0f, c.primary);
                    else
                    {
                        const int idx = juce::jlimit (0, 8, juce::roundToInt (c.primary * 8.0f));
                        c.rateHz = (bpm / 60.0f) / kBeatDivs[8 - idx];
                    }
                    c.rateHz *= std::pow (2.0f, c.driftMod);
                    lfoRateHz.store (c.rateHz);
                }
                if (m == 2)
                {
                    if (syncMode == 0) c.timeSec = 0.02f * std::pow (75.0f, c.primary);
                    else
                    {
                        const int idx = juce::jlimit (0, 8, juce::roundToInt (c.primary * 8.0f));
                        c.timeSec = kBeatDivs[idx] * 60.0f / bpm;
                    }
                    c.timeSec = juce::jlimit (0.01f, 2.0f, c.timeSec * (1.0f + 0.03f * c.driftMod));
                    delayTimeSec.store (c.timeSec);
                }

                const bool on = pOn[m]->load() > 0.5f;
                const bool bypassed = bypass && pDual[m]->load() > 0.5f;
                const int type = juce::jlimit (0, 4, (int) pType[m]->load());

                if (bypassed && trails && on && m == 2)
                {
                    tailBuffer.clear();
                    modules[(size_t) m]->process (tailBuffer.getWritePointer (0), tailBuffer.getWritePointer (1), n, type, true, vol, c, wet);
                    for (int i = 0; i < n; ++i) { L[start + i] += tailBuffer.getSample (0, i); R[start + i] += tailBuffer.getSample (1, i); }
                }
                else
                    modules[(size_t) m]->process (L + start, R + start, n, type, on && ! bypassed, vol, c, wet);

                // visualiser feeds
                float lvl = 0.0f;
                for (int i = 0; i < n; ++i)
                {
                    lvl = juce::jmax (lvl, std::abs (L[start + i]));
                    if (((scopeDecim + i) % scopeEvery) == 0) moduleScope[m].push (0.5f * (L[start + i] + R[start + i]));
                }
                moduleLevel[m].store (juce::jmax (lvl, moduleLevel[m].load() * 0.995f));
            }
            scopeDecim = (scopeDecim + n) % scopeEvery;
        }

        if (os != nullptr) os->processSamplesDown (block);
    }

    // ---- global mix (gesture can drive it), width, master
    {
        const float mixT = gestureMixOverride >= 0.0f ? gestureMixOverride : pMix->load();
        if (lastMix < 0.0f) lastMix = mixT;
        const float widthT = pWidth->load();
        if (lastWidth < 0.0f) lastWidth = widthT;
        auto* wl = work.getWritePointer (0);
        auto* wr = work.getWritePointer (1);
        const auto* dl = dryBuffer.getReadPointer (0);
        const auto* dr = dryBuffer.getReadPointer (1);
        for (int i = 0; i < numSamples; ++i)
        {
            const float t = (float) (i + 1) / (float) numSamples;
            const float mx = lerp (lastMix, mixT, t);
            const float w = lerp (lastWidth, widthT, t);
            float l = dl[i] + (wl[i] - dl[i]) * mx;
            float r = dr[i] + (wr[i] - dr[i]) * mx;
            const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * w;
            wl[i] = mid + side; wr[i] = mid - side;
        }
        lastMix = mixT; lastWidth = widthT;

        const float outT = dbToGain (pOut->load());
        if (lastOut < 0.0f) lastOut = outT;
        work.applyGainRamp (0, numSamples, lastOut, outT);
        lastOut = outT;
    }

    if (capPost) processCapture (work, 0, numSamples);

    // ---- output limiter (soft knee above -1 dBFS)
    if (pLimiter->load() > 0.5f)
        for (int c = 0; c < 2; ++c)
        {
            auto* w = work.getWritePointer (c);
            for (int i = 0; i < numSamples; ++i)
            {
                const float x = w[i];
                w[i] = std::abs (x) < 0.9f ? x : std::copysign (0.9f + 0.1f * std::tanh ((std::abs (x) - 0.9f) * 10.0f), x);
            }
        }

    // ---- meters / scope
    for (int c = 0; c < 2; ++c)
    {
        const float pk = work.getMagnitude (c, 0, numSamples);
        if (pk > outPeak[c].load()) outPeak[c].store (pk);
    }
    for (int i = 0; i < numSamples; ++i)
    {
        outScopeAcc = juce::jmax (outScopeAcc, std::abs (work.getSample (0, i)) + std::abs (work.getSample (1, i)));
        if (++outScopeCount >= 256) { outputScope.push (outScopeAcc * 0.5f); outScopeAcc = 0.0f; outScopeCount = 0; }
    }

    buffer.copyFrom (0, 0, work, 0, 0, numSamples);
    if (numOut > 1) buffer.copyFrom (1, 0, work, 1, 0, numSamples);
}

//==============================================================================
// Factory presets
struct Preset { const char* name; const char* category; std::vector<std::pair<const char*, float>> values; };

static const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> presets = {
        { "Init", "Basic",
              { { "chr_type", 0 }, { "chr_on", 1 }, { "chr_amt", 0.35f }, { "chr_pri", 0.5f }, { "chr_sec", 0.5f }, { "chr_vol", 0 }, { "chr_mix", 1 },
                { "mov_type", 0 }, { "mov_on", 1 }, { "mov_amt", 0.3f }, { "mov_pri", 0.5f }, { "mov_sec", 0.0f }, { "mov_vol", 0 }, { "mov_mix", 1 },
                { "dif_type", 0 }, { "dif_on", 1 }, { "dif_amt", 0.35f }, { "dif_pri", 0.5f }, { "dif_sec", 0.0f }, { "dif_vol", 0 }, { "dif_mix", 1 },
                { "tex_type", 0 }, { "tex_on", 0 }, { "tex_amt", 0.0f }, { "tex_sec", 0.0f }, { "tex_vol", 0 }, { "tex_mix", 1 },
                { "mix", 1.0f }, { "out", 0.0f }, { "order", 0 }, { "in_gain", 0 }, { "lowcut", 20 }, { "highcut", 20000 }, { "width", 1 } } },
        { "Sweet Doubler", "Drive",
              { { "chr_type", 1 }, { "chr_amt", 0.5f }, { "chr_pri", 0.55f }, { "mov_type", 0 }, { "mov_amt", 0.25f },
                { "dif_type", 2 }, { "dif_amt", 0.25f }, { "dif_pri", 0.4f }, { "width", 1.4f } } },
        { "Fuzz Swell", "Drive",
              { { "chr_type", 2 }, { "chr_amt", 0.7f }, { "chr_pri", 0.4f }, { "mov_type", 4 }, { "mov_on", 0 },
                { "dif_type", 1 }, { "dif_amt", 0.45f }, { "dif_pri", 0.55f }, { "tex_type", 1 }, { "tex_on", 1 }, { "tex_amt", 0.35f } } },
        { "Howling Cascade", "Drive",
              { { "chr_type", 3 }, { "chr_amt", 0.6f }, { "chr_pri", 0.55f }, { "chr_sec", 0.6f },
                { "mov_type", 2 }, { "mov_amt", 0.5f }, { "mov_pri", 0.3f },
                { "dif_type", 0 }, { "dif_amt", 0.75f }, { "dif_pri", 0.55f }, { "dif_sec", 0.4f },
                { "tex_type", 1 }, { "tex_on", 1 }, { "tex_amt", 0.4f }, { "tex_sec", 0.3f } } },
        { "Lo-Fi Cassette Drift", "Modulation / Lo-Fi",
              { { "chr_type", 2 }, { "chr_amt", 0.3f }, { "chr_pri", 0.4f },
                { "mov_type", 1 }, { "mov_amt", 0.4f }, { "mov_pri", 0.3f }, { "mov_sec", 0.7f },
                { "dif_type", 1 }, { "dif_amt", 0.45f }, { "dif_pri", 0.55f }, { "dif_sec", 0.5f },
                { "tex_type", 2 }, { "tex_on", 1 }, { "tex_amt", 0.6f }, { "tex_sec", 0.5f }, { "highcut", 9000 } } },
        { "Warm Drift", "Modulation / Lo-Fi",
              { { "chr_type", 1 }, { "chr_amt", 0.45f }, { "chr_pri", 0.4f },
                { "mov_type", 1 }, { "mov_amt", 0.35f }, { "mov_pri", 0.35f }, { "mov_sec", 0.6f },
                { "dif_type", 2 }, { "dif_amt", 0.4f }, { "dif_pri", 0.6f }, { "dif_sec", 0.3f },
                { "tex_type", 2 }, { "tex_on", 1 }, { "tex_amt", 0.35f }, { "tex_sec", 0.3f } } },
        { "Tape Memory", "Modulation / Lo-Fi",
              { { "chr_amt", 0.25f }, { "chr_pri", 0.45f }, { "mov_amt", 0.2f },
                { "dif_type", 1 }, { "dif_amt", 0.6f }, { "dif_pri", 0.62f }, { "dif_sec", 0.5f },
                { "tex_type", 2 }, { "tex_on", 1 }, { "tex_amt", 0.55f }, { "tex_sec", 0.5f } } },
        { "Square Chop", "Modulation / Lo-Fi",
              { { "chr_type", 0 }, { "chr_amt", 0.45f }, { "mov_type", 3 }, { "mov_amt", 0.9f }, { "mov_pri", 0.6f }, { "mov_sec", 0.5f },
                { "dif_type", 0 }, { "dif_amt", 0.3f }, { "dif_pri", 0.45f } } },
        { "Backwards Cloud", "Ambient",
              { { "chr_type", 4 }, { "chr_amt", 0.4f }, { "chr_sec", 0.6f },
                { "mov_type", 4 }, { "mov_amt", 1.0f }, { "mov_pri", 0.3f },
                { "dif_type", 4 }, { "dif_amt", 0.6f }, { "dif_pri", 0.7f },
                { "tex_type", 0 }, { "tex_on", 1 }, { "tex_amt", 0.35f }, { "tex_sec", 0.1f }, { "order", 14 } } },
        { "Reverb Into Fuzz", "Ambient",
              { { "chr_type", 2 }, { "chr_amt", 0.5f }, { "chr_pri", 0.45f }, { "mov_on", 0 },
                { "dif_type", 2 }, { "dif_amt", 0.7f }, { "dif_pri", 0.85f },
                { "tex_type", 0 }, { "tex_on", 1 }, { "tex_amt", 0.3f }, { "tex_sec", 0.0f }, { "order", 12 } } },
        { "Big Space", "Ambient",
              { { "chr_type", 1 }, { "chr_amt", 0.3f }, { "mov_type", 1 }, { "mov_amt", 0.2f }, { "mov_sec", 0.4f },
                { "dif_type", 2 }, { "dif_amt", 0.75f }, { "dif_pri", 0.9f }, { "dif_sec", 0.5f }, { "width", 1.6f } } },
        { "Broken Radio", "Glitch",
              { { "chr_type", 2 }, { "chr_amt", 0.55f }, { "chr_pri", 0.6f },
                { "mov_type", 3 }, { "mov_amt", 0.75f }, { "mov_pri", 0.55f },
                { "dif_type", 3 }, { "dif_amt", 0.5f }, { "dif_pri", 0.45f }, { "dif_sec", 0.6f },
                { "tex_type", 4 }, { "tex_on", 1 }, { "tex_amt", 0.6f }, { "tex_sec", 0.7f } } },
        { "Collage Machine", "Glitch",
              { { "chr_type", 0 }, { "chr_amt", 0.3f }, { "mov_type", 4 }, { "mov_on", 0 },
                { "dif_type", 3 }, { "dif_amt", 0.8f }, { "dif_pri", 0.5f }, { "dif_sec", 0.7f },
                { "tex_type", 3 }, { "tex_on", 1 }, { "tex_amt", 0.45f }, { "order", 3 } } },
    };
    return presets;
}

int PrismRackProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String PrismRackProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, (int) factoryPresets().size())) return factoryPresets()[(size_t) index].name;
    return {};
}

juce::String PrismRackProcessor::getProgramCategory (int index) const
{
    if (juce::isPositiveAndBelow (index, (int) factoryPresets().size())) return factoryPresets()[(size_t) index].category;
    return {};
}

void PrismRackProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) factoryPresets().size())) return;
    currentProgram = index;
    currentPresetName = factoryPresets()[(size_t) index].name;
    undoManager.beginNewTransaction();
    // start every preset from Init so unspecified values are predictable
    for (int pass = 0; pass < 2; ++pass)
    {
        const auto& preset = factoryPresets()[(size_t) (pass == 0 ? 0 : index)];
        for (auto& [id, value] : preset.values)
            if (auto* param = apvts.getParameter (id))
                param->setValueNotifyingHost (param->convertTo0to1 (value));
    }
}

//==============================================================================
juce::File PrismRackProcessor::getUserPresetFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Prism Rack").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

bool PrismRackProcessor::saveUserPreset (const juce::File& file)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
    if (auto xml = state.createXml())
        if (xml->writeTo (file))
        {
            currentPresetName = file.getFileNameWithoutExtension();
            return true;
        }
    return false;
}

bool PrismRackProcessor::loadUserPreset (const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse (file))
        if (xml->hasTagName (apvts.state.getType()))
        {
            undoManager.beginNewTransaction();
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPresetName = file.getFileNameWithoutExtension();
            return true;
        }
    return false;
}

void PrismRackProcessor::selectAB (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot) return;
    abState[abSlot] = apvts.copyState();
    if (abState[slot].isValid()) apvts.replaceState (abState[slot].createCopy());
    abSlot = slot;
}

//==============================================================================
void PrismRackProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", currentPresetName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void PrismRackProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPresetName = tree.getProperty ("presetName", "Init").toString();
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* PrismRackProcessor::createEditor() { return new PrismRackEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PrismRackProcessor(); }
