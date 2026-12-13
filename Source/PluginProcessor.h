#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Effects.h"
#include <atomic>

// Lock-free ring of floats for GUI visualisers (writer: audio thread, reader: GUI).
struct ScopeRing
{
    static constexpr int size = 512;
    std::array<std::atomic<float>, size> data {};
    std::atomic<int> write { 0 };
    void push (float v)
    {
        const int w = write.load (std::memory_order_relaxed);
        data[(size_t) w].store (v, std::memory_order_relaxed);
        write.store ((w + 1) % size, std::memory_order_relaxed);
    }
    // oldest -> newest
    void copyTo (float* dest) const
    {
        const int w = write.load (std::memory_order_relaxed);
        for (int i = 0; i < size; ++i) dest[i] = data[(size_t) ((w + i) % size)].load (std::memory_order_relaxed);
    }
};

class PrismRackProcessor : public juce::AudioProcessor,
                           private juce::AsyncUpdater,
                           private juce::AudioProcessorValueTreeState::Listener
{
public:
    PrismRackProcessor();
    ~PrismRackProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Prism Rack"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---- metadata shared with the editor
    static const juce::StringArray& moduleIds();       // "chr","mov","dif","tex"
    static const juce::StringArray& moduleNames();
    static const juce::StringArray& effectNames (int module);
    static const juce::StringArray& orderNames();
    static const std::array<int, 4>& orderPermutation (int index);
    static int orderIndexFor (const std::array<int, 4>& perm);
    static const juce::StringArray& gestureTargetNames();
    static const juce::StringArray& presetCategories();
    juce::String getProgramCategory (int index) const;

    // ---- user presets (files) and A/B compare
    static juce::File getUserPresetFolder();
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    juce::String currentPresetName { "Init" };
    void selectAB (int slot);
    int getABSlot() const { return abSlot; }

    // ---- capture (sustain / looper)  0 idle, 1 recording, 2 looping
    void captureButton();
    void captureClear();
    int getCaptureState() const { return captureState.load(); }
    float getCaptureProgress() const;

    // ---- gesture (record a knob's motion, replay as modulation)  0 idle, 1 recording, 2 playing
    void gestureButton();
    void gestureClear();
    int getGestureState() const { return gestureState.load(); }
    float getGestureValue() const { return gestureOut.load(); }
    int getGestureLength() const { return gestureLenAtomic.load(); }
    int getGesturePlayhead() const { return gesturePlayAtomic.load(); }
    float getGesturePoint (int i) const { return juce::isPositiveAndBelow (i, (int) gestureBuf.size()) ? gestureBuf[(size_t) i] : 0.0f; }

    // ---- tempo
    void tapTempo();
    float getCurrentBpm() const { return currentBpm.load(); }

    // ---- oversampling: applied on the message thread (or call directly in tests)
    void applyOversamplingChange();
    int getOversamplingFactor() const { return osFactor; }

    // ---- GUI feeds
    ScopeRing moduleScope[4];
    ScopeRing outputScope;
    std::atomic<float> inPeak[2] {}, outPeak[2] {};
    std::atomic<float> moduleLevel[4] {};
    std::atomic<float> lfoRateHz { 1.0f }, delayTimeSec { 0.3f };

private:
    static constexpr int kSub = 32;

    void handleAsyncUpdate() override { applyOversamplingChange(); }
    void parameterChanged (const juce::String& id, float) override;
    void prepareChain (int factor);

    std::array<std::unique_ptr<prism::Module>, 4> modules;
    double sr = 48000.0;
    int maxBlock = 512;
    int osFactor = 1;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler[2]; // 2x, 4x

    struct Smooth { float v = 0.0f; bool init = false; float next (float t, float c) { if (! init) { v = t; init = true; } v += (t - v) * c; return v; } };
    Smooth sAmt[4], sPri[4], sSec[4], sVol[4], sWet[4];
    float smoothCoef = 0.2f;
    float lastMix = -1.0f, lastOut = -1.0f, lastWidth = -1.0f, lastIn = -1.0f;
    int scopeDecim = 0, outScopeCount = 0;
    float outScopeAcc = 0.0f, gestureMixOverride = -1.0f;

    prism::SmoothNoise driftNoise[2];
    prism::SVF lowCut[2], highCut[2];

    juce::AudioBuffer<float> dryBuffer, workBuffer;

    // capture
    juce::AudioBuffer<float> captureBuf;
    std::atomic<int> captureState { 0 };
    std::atomic<int> captureRequest { -1 };
    int captureLen = 0, captureRead = 0, captureWrite = 0;
    float captureFadeIn = 0.0f;
    void processCapture (juce::AudioBuffer<float>& buffer, int start, int n);

    // gesture
    std::vector<float> gestureBuf;
    std::atomic<int> gestureState { 0 };
    std::atomic<int> gestureRequest { -1 };
    std::atomic<float> gestureOut { 0.0f };
    std::atomic<int> gestureLenAtomic { 0 }, gesturePlayAtomic { 0 };
    int gestureLen = 0, gestureRead = 0, gestureTargetIdx = 0;

    // tempo
    std::atomic<float> currentBpm { 120.0f };
    juce::int64 lastTapMs = 0;
    std::vector<double> tapIntervals;

    int currentProgram = 0;
    juce::ValueTree abState[2];
    int abSlot = 0;

    std::atomic<float>* p (const juce::String& id) { return apvts.getRawParameterValue (id); }
    std::atomic<float>* pType[4] {}, *pOn[4] {}, *pAmt[4] {}, *pPri[4] {}, *pSec[4] {}, *pVol[4] {}, *pDual[4] {}, *pWet[4] {};
    std::atomic<float>* pMix = nullptr, *pOut = nullptr, *pOrder = nullptr, *pBypass = nullptr, *pTrails = nullptr,
                      * pSync = nullptr, *pTempo = nullptr, *pCapPos = nullptr, *pCapLvl = nullptr, *pGestTarget = nullptr,
                      * pInGain = nullptr, *pLowCut = nullptr, *pHighCut = nullptr, *pWidth = nullptr, *pLimiter = nullptr, *pOs = nullptr;
    juce::AudioBuffer<float> tailBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PrismRackProcessor)
};
