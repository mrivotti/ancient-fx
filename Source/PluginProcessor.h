#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "GrainCloud.h"
#include "PitchShifter.h"
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

// Full character of one preset. The Intensity knob scales every amount
// (feedback, echo level, pitch movement, reverb, grains) from 0 to this value.
struct PresetInfo
{
    const char* name;
    bool dark;                        // Dark = low-passed, Bright = shelf-lifted
    float delayMs;                    // echo time
    float feedback;                   // repeat amount at full intensity (0..0.95)
    float echoMix;                    // echo loudness at full intensity (0..1)
    bool pingPong;                    // echoes bounce left/right
    float pitchSemis;                 // pitch movement per repeat at full intensity
    float toneHz;                     // shelf frequency (Bright) or low-pass cutoff (Dark)
    float roomSize;                   // reverb room size (0..1)
    float damping;                    // reverb damping (0..1)
    float reverbWet;                  // reverb amount at full intensity (0..1)
    float cloudDensity;               // generative grain density (0 = none)
    std::array<int, 4> grainPitches;  // semitone choices for grains
};

class DelayReverbProcessor : public juce::AudioProcessor
{
public:
    DelayReverbProcessor();
    ~DelayReverbProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return tailSeconds.load(); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    static constexpr size_t numPresets = 22;
    static const std::array<PresetInfo, numPresets> presets;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateToneFilters (int presetIndex);
    float readDelay (size_t channel, float position) const;

    // Everything the processing stages need that is worked out once per block.
    struct BlockState
    {
        int numSamples = 0;
        int numChannels = 0;
        float* channels[2] = { nullptr, nullptr };
        float sr = 44100.0f;
        const PresetInfo* preset = nullptr;
        bool freeze = false;

        float glitch = 0.0f;
        float crushAmt = 0.0f;
        float stutterChance = 0.0f;
        float gateChance = 0.0f;
        float fastCoeff = 0.0f;     // ~2 ms fade coefficient
        float fadeSamples = 0.0f;
        float density = 0.0f;       // grain density
        float phaseStep = 0.0f;     // pitch shifter step

        double beatStart = 0.0;     // rhythm gate timing
        double beatsPerSample = 0.0;
        int rhythmPattern = 0;
        float rhythmDepth = 0.0f;
    };

    // The smoothed values for one sample of the echo section.
    struct SampleParams
    {
        float feedback, echoMix, cloudLevel, delay, pitchMix, inGain, spread, cross, revMix, freezeMix;
    };

    bool selectPreset();
    BlockState prepareBlock (juce::AudioBuffer<float>& buffer, bool presetSwapped);
    SampleParams nextSampleParams();
    void runEchoSection (const BlockState&);
    void applyGlitch (const BlockState&, float* dry);
    void runEchoLoop (const BlockState&, int i, const SampleParams&,
                      const float* dry, const float* delayIn, const float* grainOut);
    void runReverb (const BlockState&);
    void runCrush (const BlockState&);
    void runWetStage (const BlockState&);

    // Raw parameter pointers, read once per block.
    struct ParamPointers
    {
        std::atomic<float>* preset = nullptr;
        std::atomic<float>* intensity = nullptr;
        std::atomic<float>* glitch = nullptr;
        std::atomic<float>* mix = nullptr;

        // Intensity section
        std::atomic<float>* feedbackAmt = nullptr;
        std::atomic<float>* echoAmt = nullptr;
        std::atomic<float>* pitchAmt = nullptr;
        std::atomic<float>* reverbAmt = nullptr;
        std::atomic<float>* cloudAmt = nullptr;
        std::atomic<float>* driftAmt = nullptr;
        std::atomic<float>* grainSize = nullptr;
        std::atomic<float>* width = nullptr;
        std::atomic<float>* reverseAmt = nullptr;

        // Glitch section
        std::atomic<float>* stutterAmt = nullptr;
        std::atomic<float>* gateAmt = nullptr;
        std::atomic<float>* crushAmt = nullptr;
        std::atomic<float>* stutterLen = nullptr;
        std::atomic<float>* rhythmDepth = nullptr;
        std::atomic<float>* rhythmPattern = nullptr;
        std::atomic<float>* freeze = nullptr;

        // Stereo section
        std::atomic<float>* spread = nullptr;
        std::atomic<float>* bounce = nullptr;
        std::atomic<float>* autoPan = nullptr;
        std::atomic<float>* stereo = nullptr; // Main-section macro that scales the stereo amounts

        // Tempo section
        std::atomic<float>* tempoSync = nullptr;
        std::atomic<float>* division = nullptr;
    };

    static constexpr float maxDelaySeconds = 4.0f; // long enough for a bar at slow tempos

    ParamPointers params;

    double currentSampleRate = 44100.0;
    int bufferSize = 0;
    int writePos = 0;
    int currentPreset = -1;

    float lfoPhase = 0.0f;

    // Per-block settings derived from the section knobs
    float stutterMinSec = 0.006f, stutterMaxSec = 0.06f;
    float driftScale = 1.0f;
    float panPhase = 0.0f;
    std::array<float, 2> revPhase { 0.0f, 0.0f };

    // Rhythm gate state
    double freeRunBeats = 0.0;   // song position used when the host sends none
    float rhythmGain = 1.0f;

    // Glitch state
    int stutterRemaining = 0;
    int stutterLength = 1;
    int stutterStart = 0;
    int stutterOffset = 0;
    int gateRemaining = 0;
    std::array<int, 2> crushCounter { 0, 0 };
    std::array<float, 2> crushHeld { 0.0f, 0.0f };
    std::array<float, 2> lastSlice { 0.0f, 0.0f };
    float stutterMix = 0.0f;
    float gateGain = 1.0f;
    int crushRemaining = 0;     // samples left in the current crush burst
    float crushEnv = 0.0f;      // smoothed 0..1 crush amount

    // Freeze: the delay time is locked (to a whole number of samples) so the loop circulates unchanged.
    bool wasFrozen = false;
    float frozenDelay = 1.0f;

    std::atomic<double> tailSeconds { 4.0 };

    std::array<std::vector<float>, 2> delayBuffers;
    GrainCloud cloud;
    std::array<PitchShifter, 2> shifters;
    // Three taps use the same tone: the echo output, the feedback loop and the reverse echo.
    std::array<juce::dsp::IIR::Filter<float>, 2> toneFilters, loopToneFilters, reverseToneFilters;
    // Tone coefficients for every preset, built in prepareToPlay so a preset change never allocates.
    std::array<juce::dsp::IIR::Coefficients<float>::Ptr, numPresets> toneCoeffs;
    // Band limits inside the feedback loop: cut sub-rumble and fizz on every repeat.
    std::array<juce::dsp::IIR::Filter<float>, 2> loopHighPass, loopLowPass;
    juce::Reverb reverb;
    juce::Random random;

    // Untouched input, kept so Mix can blend dry and wet at the end.
    juce::AudioBuffer<float> dryBuffer;

    // Smoothed values so parameter changes never jump (jumps are what cause clicks).
    juce::SmoothedValue<float> feedbackSmooth, echoMixSmooth, cloudLevelSmooth, pitchMixSmooth,
                               delaySmooth, mixSmooth, widthSmooth, inputSmooth,
                               spreadSmooth, bounceSmooth, panDepthSmooth, reverseSmooth,
                               freezeSmooth, duckSmooth;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayReverbProcessor)
};
