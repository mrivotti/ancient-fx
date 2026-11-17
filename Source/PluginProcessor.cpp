#include "PluginProcessor.h"
#include "PluginEditor.h"

// Fields: name, dark, delayMs, feedback, echoMix, pingPong, pitchSemis, toneHz,
//         roomSize, damping, reverbWet, cloudDensity, grainPitches
const std::array<PresetInfo, DelayReverbProcessor::numPresets> DelayReverbProcessor::presets { {
    // Bright
    { "Angel Choir",   false, 420.0f,  0.75f, 0.60f, false, +12.0f, 3500.0f, 0.90f, 0.10f, 0.70f, 0.50f, { 12, 19, 24, 31 } },
    { "Glass Ping",    false, 240.0f,  0.60f, 0.80f, true,   0.0f,  5000.0f, 0.50f, 0.20f, 0.30f, 0.00f, {  0,  0,  0,  0 } },
    { "Starfall",      false, 1100.0f, 0.85f, 0.50f, false,  +7.0f, 3000.0f, 0.95f, 0.05f, 0.90f, 0.90f, {  7, 12, 19, 24 } },
    { "Prism Flood",   false, 650.0f,  0.70f, 0.50f, true,   +5.0f, 4000.0f, 0.80f, 0.25f, 0.60f, 1.00f, {  0,  4,  7, 11 } },
    // Dark
    { "Velvet Cave",   true,  380.0f,  0.60f, 0.50f, false, -12.0f,  900.0f, 0.85f, 0.90f, 0.60f, 0.00f, {  0,  0,  0,  0 } },
    { "Basement Fog",  true,  900.0f,  0.80f, 0.70f, false,   0.0f,  700.0f, 0.50f, 0.95f, 0.70f, 0.50f, { -12, -19, -24, 0 } },
    { "Midnight Tape", true,  320.0f,  0.70f, 0.60f, true,   -5.0f, 1500.0f, 0.65f, 0.70f, 0.40f, 0.20f, {  0, -12, -5, -7 } },
    { "Undertow",      true,  1300.0f, 0.90f, 0.80f, false, -12.0f,  600.0f, 0.98f, 0.90f, 0.90f, 1.00f, { -12, -17, -24, -29 } },
    // Underwater
    { "Coral Reef",    false, 310.0f,  0.72f, 0.55f, true,  +7.0f, 4500.0f, 0.85f, 0.35f, 0.65f, 0.60f, {  7, 12, 14, 19 } },
    { "Sunken Bell",   true,  700.0f,  0.85f, 0.60f, false, -3.0f,  800.0f, 0.95f, 0.80f, 0.85f, 0.30f, { -12, -5, 0, 7 } },
    { "Bubble Drift",  false, 180.0f,  0.55f, 0.70f, true,   0.0f, 6000.0f, 0.60f, 0.40f, 0.45f, 1.00f, { 12, 19, 24, 31 } },
    { "Abyss Drone",   true,  1500.0f, 0.92f, 0.75f, false, -12.0f,  500.0f, 0.98f, 0.92f, 0.95f, 0.80f, { -24, -19, -12, -29 } },
    // Neon and glitch-era
    { "Neon Rain",     false, 260.0f,  0.65f, 0.60f, true,   0.0f, 7000.0f, 0.70f, 0.20f, 0.50f, 0.40f, {  0, 12, 19, 24 } },
    { "Solar Flare",   false, 500.0f,  0.80f, 0.55f, false, +12.0f, 5000.0f, 0.98f, 0.10f, 0.85f, 0.90f, { 12, 19, 24, 36 } },
    { "Dust Radio",    true,  220.0f,  0.50f, 0.80f, false,  -2.0f, 1100.0f, 0.40f, 0.90f, 0.35f, 0.60f, { -7, -12, 0, 5 } },
    // Ancient
    { "Ruins",         true,  1000.0f, 0.88f, 0.65f, true,  -7.0f,  700.0f, 0.90f, 0.85f, 0.80f, 0.70f, { -7, -12, -19, -24 } },
    // Calm: soft, slow repeats in large, warm rooms. Added last so saved presets keep their index.
    { "Still Water",   true,  1100.0f, 0.30f, 0.25f, false,   0.0f, 1000.0f, 0.95f, 0.85f, 0.70f, 0.00f, {  0,  0,  0,  0 } }, // deep cave wash, few repeats
    { "Morning Linen", false,  150.0f, 0.20f, 0.20f, false,   0.0f, 6000.0f, 0.35f, 0.20f, 0.30f, 0.00f, {  0,  0,  0,  0 } }, // short airy slapback
    { "Lantern Hall",  true,   500.0f, 0.45f, 0.35f, true,  +12.0f, 1500.0f, 0.80f, 0.40f, 0.50f, 0.00f, {  0,  0,  0,  0 } }, // octave-up shimmer, bouncing
    { "Quiet Harbour", false, 2000.0f, 0.25f, 0.08f, false,   0.0f, 4000.0f, 0.60f, 0.30f, 0.45f, 0.90f, {  0,  0, 12, 12 } }, // soft grain rain, almost no echo
    { "Drifting Pines", true, 1500.0f, 0.50f, 0.35f, false, -12.0f,  900.0f, 0.85f, 0.75f, 0.55f, 0.30f, {  0,-12,  0,  7 } }, // sub-octave, dark and slow
    { "Soft Lamplight", false, 350.0f, 0.35f, 0.30f, false,  +7.0f, 3500.0f, 0.90f, 0.10f, 0.70f, 0.00f, {  0,  0,  0,  0 } }, // bright bloom, fifth-up repeats
} };

namespace
{
    // Note lengths in beats for each Division choice: 1/16, 1/8 dotted, 1/8, 1/4, 1/2, 1 bar.
    constexpr float divisionBeats[] = { 0.25f, 0.75f, 0.5f, 1.0f, 2.0f, 4.0f };

    // Rhythm gate patterns: 16 sixteenth-note steps per bar, 1 = gate open.
    // Transparent below 0.8, then rounds off smoothly toward 1.0 so the sum can never clip hard.
    inline float softClip (float x)
    {
        constexpr float knee = 0.8f;
        const float a = std::abs (x);
        if (a <= knee)
            return x;
        const float y = knee + (1.0f - knee) * std::tanh ((a - knee) / (1.0f - knee));
        return x < 0.0f ? -y : y;
    }

    constexpr int rhythmPatterns[4][16] = {
        { 1,0,0,0, 1,0,0,0, 1,0,0,0, 1,0,0,0 },   // Pump: a pulse on every beat
        { 0,0,1,0, 0,0,1,0, 0,0,1,0, 0,0,1,0 },   // Offbeat: a pulse on each "and"
        { 1,1,0,1, 1,0,1,1, 1,1,0,1, 0,1,1,1 },   // Stutter: restless and broken
        { 1,0,0,1, 0,0,1,0, 0,1,0,0, 1,0,0,1 },   // Syncopated
    };
}

DelayReverbProcessor::DelayReverbProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); };

    params.preset     = raw ("preset");
    params.intensity  = raw ("intensity");
    params.glitch     = raw ("glitch");
    params.mix        = raw ("mix");

    params.feedbackAmt = raw ("feedbackAmt");
    params.echoAmt     = raw ("echoAmt");
    params.pitchAmt    = raw ("pitchAmt");
    params.reverbAmt   = raw ("reverbAmt");
    params.cloudAmt    = raw ("cloudAmt");
    params.driftAmt    = raw ("driftAmt");
    params.grainSize   = raw ("grainSize");
    params.width       = raw ("width");

    params.stutterAmt  = raw ("stutterAmt");
    params.gateAmt     = raw ("gateAmt");
    params.crushAmt    = raw ("crushAmt");
    params.stutterLen  = raw ("stutterLen");
    params.freeze      = raw ("freeze");

    params.spread      = raw ("spread");
    params.bounce      = raw ("bounce");
    params.autoPan     = raw ("autoPan");
    params.stereo      = raw ("stereo");

    params.tempoSync   = raw ("tempoSync");
    params.division    = raw ("division");
    params.reverseAmt  = raw ("revAmt");
    params.rhythmDepth   = raw ("rhythmDepth");
    params.rhythmPattern = raw ("rhythmPattern");
}

juce::AudioProcessorValueTreeState::ParameterLayout DelayReverbProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    juce::StringArray presetNames;
    for (const auto& preset : presets)
        presetNames.add (juce::String (preset.name) + (preset.dark ? " (Dark)" : " (Bright)"));

    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "preset", 1 },
                                                              "Preset",
                                                              presetNames,
                                                              0));

    auto addFloat = [&layout] (const char* id, const char* name, float defaultValue, float maxValue = 1.0f)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 },
                                                                 name,
                                                                 juce::NormalisableRange<float> (0.0f, maxValue, 0.001f),
                                                                 defaultValue));
    };

    // Main macros
    addFloat ("intensity", "Intensity", 0.75f);
    addFloat ("glitch",    "Glitch",    0.30f);
    addFloat ("mix",       "Mix",       1.00f);
    addFloat ("stereo",    "Stereo",    1.00f);

    // Intensity section: multipliers on what the preset defines
    addFloat ("feedbackAmt", "Feedback",   1.00f);
    addFloat ("echoAmt",     "Echo",       1.00f);
    addFloat ("pitchAmt",    "Pitch",      1.00f);
    addFloat ("reverbAmt",   "Reverb",     1.00f);
    addFloat ("cloudAmt",    "Cloud",      1.00f);
    addFloat ("driftAmt",    "Drift",      0.50f);
    addFloat ("grainSize",   "Grain Size", 0.50f);
    addFloat ("revAmt",      "Reverse",    0.00f);
    addFloat ("width",       "Width",      1.00f, 2.0f); // 0 = mono, 1 = normal, 2 = wide

    // Glitch section
    addFloat ("stutterAmt", "Stutter",        1.00f);
    addFloat ("gateAmt",    "Gate",           1.00f);
    addFloat ("crushAmt",   "Crush",          1.00f);
    addFloat ("stutterLen", "Stutter Length", 0.50f);
    addFloat ("rhythmDepth", "Rhythm", 0.00f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "rhythmPattern", 1 },
                                                             "Rhythm Pattern",
                                                             juce::NormalisableRange<float> (0.0f, 3.0f, 1.0f),
                                                             0.0f));

    // Stereo section
    addFloat ("spread",  "Spread",   0.00f);
    addFloat ("bounce",  "Bounce",   1.00f);
    addFloat ("autoPan", "Auto-Pan", 0.00f);

    // Tempo section
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "tempoSync", 1 },
                                                             "Tempo Sync",
                                                             juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f),
                                                             0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "division", 1 },
                                                             "Division",
                                                             juce::NormalisableRange<float> (0.0f, 5.0f, 1.0f),
                                                             2.0f));

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "freeze", 1 },
                                                            "Freeze",
                                                            false));

    return layout;
}

void DelayReverbProcessor::updateToneFilters (int presetIndex)
{
    // Pointer assignment only (ref-counted), so this is safe on the audio thread.
    for (auto* set : { &toneFilters, &loopToneFilters, &reverseToneFilters })
        for (auto& filter : *set)
            filter.coefficients = toneCoeffs[(size_t) presetIndex];
}

void DelayReverbProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    // Allocate everything the audio thread needs up front.
    dryBuffer.setSize (2, juce::jmax (1, samplesPerBlock), false, true, false);

    for (size_t i = 0; i < presets.size(); ++i)
    {
        const auto& p = presets[i];
        // Bright shelf: +3 dB on the output only (gain factor is linear, so 1.41 = +3 dB).
        toneCoeffs[i] = p.dark ? juce::dsp::IIR::Coefficients<float>::makeLowPass ((float) sampleRate, p.toneHz, 0.707f)
                               : juce::dsp::IIR::Coefficients<float>::makeHighShelf ((float) sampleRate, p.toneHz, 0.707f, 1.41f);
    }

    bufferSize = juce::roundToInt (maxDelaySeconds * sampleRate);
    cloudSize  = juce::roundToInt (cloudSeconds * sampleRate);

    for (auto& buffer : delayBuffers)
        buffer.assign ((size_t) bufferSize, 0.0f);

    for (auto& buffer : cloudBuffers)
        buffer.assign ((size_t) cloudSize, 0.0f);

    writePos = 0;
    cloudWritePos = 0;
    grainCountdown = 0;
    lfoPhase = 0.0f;
    panPhase = 0.0f;
    revPhase = { 0.0f, 0.0f };
    freeRunBeats = 0.0;
    rhythmGain = 1.0f;

    stutterRemaining = 0;
    stutterOffset = 0;
    gateRemaining = 0;
    crushCounter = { 0, 0 };
    crushHeld = { 0.0f, 0.0f };
    lastSlice = { 0.0f, 0.0f };
    stutterMix = 0.0f;
    gateGain = 1.0f;

    for (auto& grain : grains)
        grain = Grain {};

    for (auto& shifter : shifters)
        shifter.reset();

    for (auto* set : { &toneFilters, &loopToneFilters, &reverseToneFilters })
        for (auto& filter : *set)
            filter.reset();

    crushRemaining = 0;
    crushEnv = 0.0f;
    wasFrozen = false;
    frozenDelay = 1.0f;

    // Feedback band limits: 80 Hz high-pass, and a low-pass just under 7 kHz (kept below Nyquist).
    const float loopLowCut = juce::jmin (7000.0f, 0.4f * (float) sampleRate);
    for (auto& filter : loopHighPass)
    {
        filter.reset();
        filter.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass ((float) sampleRate, 80.0f, 0.707f);
    }
    for (auto& filter : loopLowPass)
    {
        filter.reset();
        filter.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass ((float) sampleRate, loopLowCut, 0.707f);
    }

    feedbackSmooth.reset (sampleRate, 0.03);
    echoMixSmooth.reset (sampleRate, 0.03);
    cloudLevelSmooth.reset (sampleRate, 0.03);
    pitchMixSmooth.reset (sampleRate, 0.03);
    mixSmooth.reset (sampleRate, 0.03);
    widthSmooth.reset (sampleRate, 0.03);
    inputSmooth.reset (sampleRate, 0.03);
    reverseSmooth.reset (sampleRate, 0.03);
    reverseSmooth.setCurrentAndTargetValue (0.0f);
    spreadSmooth.reset (sampleRate, 0.05);
    bounceSmooth.reset (sampleRate, 0.03);
    panDepthSmooth.reset (sampleRate, 0.05);
    spreadSmooth.setCurrentAndTargetValue (0.0f);
    bounceSmooth.setCurrentAndTargetValue (0.0f);
    panDepthSmooth.setCurrentAndTargetValue (0.0f);
    delaySmooth.reset (sampleRate, 0.1);     // gliding delay time, like tape
    freezeSmooth.reset (sampleRate, 0.05);
    freezeSmooth.setCurrentAndTargetValue (0.0f);
    duckSmooth.reset (sampleRate, 0.015);    // brief dip while a preset change swaps in
    duckSmooth.setCurrentAndTargetValue (1.0f);

    feedbackSmooth.setCurrentAndTargetValue (0.0f);
    echoMixSmooth.setCurrentAndTargetValue (0.0f);
    cloudLevelSmooth.setCurrentAndTargetValue (0.0f);
    pitchMixSmooth.setCurrentAndTargetValue (0.0f);
    mixSmooth.setCurrentAndTargetValue (params.mix->load());
    widthSmooth.setCurrentAndTargetValue (params.width->load());
    inputSmooth.setCurrentAndTargetValue (1.0f);
    delaySmooth.setCurrentAndTargetValue (0.35f * (float) sampleRate);

    currentPreset = -1; // forces the tone filters to be rebuilt on the next block

    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

bool DelayReverbProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    return mainIn == mainOut;
}

void DelayReverbProcessor::spawnGrain (const PresetInfo& preset)
{
    Grain* voice = nullptr;
    for (auto& grain : grains)
    {
        if (! grain.active)
        {
            voice = &grain;
            break;
        }
    }

    if (voice == nullptr)
        return;

    const int semis   = preset.grainPitches[(size_t) random.nextInt (4)];
    const float ratio = (float) std::pow (2.0, semis / 12.0);
    const float sr    = (float) currentSampleRate;

    // Start somewhere in the recent past and keep the grain behind the write head.
    const float back = juce::jmap (random.nextFloat(), 0.5f, 1.5f) * sr;
    float length     = juce::jmap (random.nextFloat(), grainMinSec, grainMaxSec) * sr;
    length           = juce::jmax (1.0f, juce::jmin (length, 0.9f * back / ratio));

    float position = (float) cloudWritePos - back;
    if (position < 0.0f)
        position += (float) cloudSize;

    const float pan = random.nextFloat() * juce::MathConstants<float>::halfPi;

    voice->active    = true;
    voice->readPos   = position;
    voice->increment = ratio;
    voice->envPhase  = 0.0f;
    voice->envStep   = 1.0f / length;
    voice->gainL     = std::cos (pan);
    voice->gainR     = std::sin (pan);
    // Higher grains carry more energy per pitch step; trim them so they don't pierce.
    voice->level     = juce::jmin (1.0f, 1.0f / std::sqrt (ratio));
}

float DelayReverbProcessor::readCloud (size_t channel, float position) const
{
    if (position >= (float) cloudSize)
        position -= (float) cloudSize;

    const int i0 = (int) position;
    const float frac = position - (float) i0;
    const int i1 = (i0 + 1) % cloudSize;

    const auto& buffer = cloudBuffers[channel];
    return buffer[(size_t) i0] * (1.0f - frac) + buffer[(size_t) i1] * frac;
}

float DelayReverbProcessor::readDelay (size_t channel, float position) const
{
    // Wrapping a tiny negative position can round up to exactly the buffer length; fold it back
    // before splitting into index and fraction.
    if (position >= (float) bufferSize)
        position -= (float) bufferSize;

    const int i0 = (int) position;
    const float frac = position - (float) i0;
    const int i1 = (i0 + 1) % bufferSize;

    const auto& buffer = delayBuffers[channel];
    return buffer[(size_t) i0] * (1.0f - frac) + buffer[(size_t) i1] * frac;
}

void DelayReverbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);

    if (numChannels == 0 || numSamples == 0)
        return;

    // Keep an untouched copy of the input for the Mix blend at the end.
    if (dryBuffer.getNumSamples() < numSamples) // only if the host exceeds the size it announced
        dryBuffer.setSize (2, numSamples, false, true, true);
    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    const int requestedPreset = juce::jlimit (0, (int) presets.size() - 1, juce::roundToInt (params.preset->load()));
    const float intensity    = juce::jlimit (0.0f, 1.0f, params.intensity->load());
    const float glitch       = juce::jlimit (0.0f, 1.0f, params.glitch->load());
    const bool freeze        = params.freeze->load() > 0.5f;

    // A preset change dips the wet signal, swaps while it is quiet, then fades back in,
    // so the tone filters, loop routing and reverb settings never jump audibly.
    bool presetSwapped = false;
    if (currentPreset < 0)
    {
        currentPreset = requestedPreset;
        updateToneFilters (currentPreset);
        presetSwapped = true;
    }
    else if (requestedPreset != currentPreset)
    {
        duckSmooth.setTargetValue (0.0f);
        if (duckSmooth.getCurrentValue() < 0.001f)
        {
            currentPreset = requestedPreset;
            updateToneFilters (currentPreset);
            duckSmooth.setTargetValue (1.0f);
            presetSwapped = true;
        }
    }
    else
        duckSmooth.setTargetValue (1.0f);

    const PresetInfo& preset = presets[(size_t) currentPreset];


    // Intensity section.
    const float feedbackAmt = params.feedbackAmt->load();
    const float echoAmt     = params.echoAmt->load();
    const float pitchAmt    = params.pitchAmt->load();
    const float reverbAmt   = params.reverbAmt->load();
    const float cloudAmt    = params.cloudAmt->load();
    driftScale = 2.0f * params.driftAmt->load();

    const float gs = params.grainSize->load();
    grainMinSec = juce::jmap (gs, 0.02f, 0.15f);
    grainMaxSec = juce::jmap (gs, 0.10f, 0.60f);

    // Glitch section.
    const float stutterAmt = params.stutterAmt->load();
    const float gateAmt    = params.gateAmt->load();
    const float crushAmt   = params.crushAmt->load();
    const float ss         = params.stutterLen->load();
    stutterMinSec = juce::jmap (ss, 0.002f, 0.010f);
    stutterMaxSec = juce::jmap (ss, 0.020f, 0.100f);

    const float sr = (float) currentSampleRate;
    const float stutterChance = glitch * stutterAmt * 8.0f / sr;
    const float gateChance    = glitch * gateAmt * 5.0f / sr;

    // Smoothed targets. Freeze holds the loop with a high feedback and mutes new input.
    feedbackSmooth.setTargetValue (juce::jlimit (0.0f, 0.95f, preset.feedback * intensity * feedbackAmt));
    freezeSmooth.setTargetValue (freeze ? 1.0f : 0.0f);
    echoMixSmooth.setTargetValue (preset.echoMix * intensity * echoAmt);
    cloudLevelSmooth.setTargetValue (0.8f * intensity * cloudAmt);
    inputSmooth.setTargetValue (freeze ? 0.0f : 1.0f);
    reverseSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, params.reverseAmt->load()));

    // Stereo section. The Stereo macro scales Spread, Bounce and Auto-Pan together.
    // Bounce only applies to presets that ping-pong.
    const float stereoMacro = juce::jlimit (0.0f, 1.0f, params.stereo->load());
    spreadSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, params.spread->load() * stereoMacro));
    bounceSmooth.setTargetValue (preset.pingPong ? juce::jlimit (0.0f, 1.0f, params.bounce->load() * stereoMacro) : 0.0f);
    panDepthSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, params.autoPan->load() * stereoMacro));
    widthSmooth.setTargetValue (juce::jlimit (0.0f, 2.0f, params.width->load()));
    mixSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, params.mix->load()));
    // Tempo: with Sync on, the echo time is a note length at the host's tempo (120 BPM if the host sends none).
    double tempo = 120.0;
    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            auto hostBpm = position->getBpm();
            if (hostBpm.hasValue() && *hostBpm > 1.0)
                tempo = *hostBpm;
        }
    }

    // Rhythm gate timing: use the host's song position when available, otherwise run freely.
    double beatStart = freeRunBeats;
    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            auto ppq = position->getPpqPosition();
            if (position->getIsPlaying() && ppq.hasValue())
                beatStart = *ppq;
        }
    }

    const double beatsPerSample = tempo / (60.0 * currentSampleRate);
    freeRunBeats = beatStart + numSamples * beatsPerSample;
    const int rhythmPattern   = juce::jlimit (0, 3, juce::roundToInt (params.rhythmPattern->load()));
    const float rhythmDepth   = juce::jlimit (0.0f, 1.0f, params.rhythmDepth->load());

    const bool syncToTempo = params.tempoSync->load() > 0.5f;
    const int divisionIndex = juce::jlimit (0, 5, juce::roundToInt (params.division->load()));
    float syncedDelayMs = divisionBeats[divisionIndex] * 60000.0f / (float) tempo;

    // Too long for the delay line (slow tempo): halve until it fits, leaving room for Spread's 1.3x.
    const float maxSyncMs = ((float) bufferSize - 2.0f) / sr * 1000.0f / 1.3f;
    while (syncedDelayMs > maxSyncMs)
        syncedDelayMs *= 0.5f;

    const float delayMs = syncToTempo ? syncedDelayMs : preset.delayMs;
    const float delayTarget = juce::jlimit (1.0f, (float) bufferSize - 2.0f, delayMs * 0.001f * sr);

    // Freeze locks the delay to a whole number of samples so the loop repeats without interpolation loss.
    if (freeze && ! wasFrozen)
        frozenDelay = juce::jmax (1.0f, std::round (delaySmooth.getTargetValue()));
    wasFrozen = freeze;
    delaySmooth.setTargetValue (freeze ? frozenDelay : delayTarget);

    // The wet signal is ducked while a preset swaps in, so jump to the new delay time instead of
    // gliding there (the glide would be heard as a fast pitch sweep as the signal returns).
    if (presetSwapped && ! freeze)
        delaySmooth.setCurrentAndTargetValue (delayTarget);

    // Pitch shift in the feedback path: every repeat climbs (or falls) again.
    const float pitchSemis = preset.pitchSemis * intensity * pitchAmt;
    const bool usePitch    = std::abs (pitchSemis) > 0.01f;
    pitchMixSmooth.setTargetValue (usePitch ? 1.0f : 0.0f);
    const double ratio     = std::pow (2.0, pitchSemis / 12.0);
    const float phaseStep  = (float) (-(ratio - 1.0) / (double) PitchShifter::windowSize);

    // Generative drift: the room size slowly breathes on two sine LFOs.
    const float twoPi = juce::MathConstants<float>::twoPi;
    // Drift runs at a fixed slow rate, or one cycle per two bars when Tempo Sync is on.
    const float driftRateHz = syncToTempo ? (float) (tempo / 60.0 / 8.0) : 0.05f;
    lfoPhase += twoPi * driftRateHz * (float) numSamples / sr;
    while (lfoPhase > twoPi)
        lfoPhase -= twoPi;

    const float drift = driftScale * (0.06f * std::sin (lfoPhase) + 0.03f * std::sin (lfoPhase * 2.3f));

    juce::Reverb::Parameters reverbParams;
    reverbParams.roomSize   = juce::jlimit (0.0f, 1.0f, preset.roomSize + drift);
    reverbParams.damping    = preset.damping;
    reverbParams.width      = 1.0f;
    reverbParams.wetLevel   = juce::jlimit (0.0f, 1.0f, preset.reverbWet * intensity * reverbAmt);
    // juce::Reverb internally multiplies dryLevel by 2, so 0.5 is unity gain.
    reverbParams.dryLevel   = 0.5f * (1.0f - 0.3f * intensity);
    reverbParams.freezeMode = 0.0f;
    reverb.setParameters (reverbParams);

    // Tail estimate for the host: echoes until -60 dB, plus the room. Freeze never ends.
    {
        const float fbEff = juce::jlimit (0.0f, 0.95f, preset.feedback * intensity * feedbackAmt);
        const double repeats = fbEff > 0.01f ? 6.9 / -std::log ((double) fbEff) : 0.0;
        const double echoTail = (double) delayMs * 0.001 * (repeats + 1.0);
        const double roomTail = reverbParams.wetLevel > 0.01f ? 2.0 + 6.0 * (double) reverbParams.roomSize : 0.0;
        tailSeconds = freeze ? 30.0 : juce::jmin (30.0, echoTail + roomTail);
    }

    const float fastCoeff   = 1.0f - std::exp (-1.0f / (0.002f * sr)); // ~2 ms fades
    const float fadeSamples = 0.002f * sr;
    const float density     = preset.cloudDensity;
    // Longer grains overlap more and get louder; stretch the spawn interval to keep the
    // average overlap the same as at the default Grain Size (average grain 0.2175 s).
    const float grainLenScale = juce::jlimit (0.25f, 4.0f, 0.5f * (grainMinSec + grainMaxSec) / 0.2175f);

    float* channelData[2] = { nullptr, nullptr };
    for (int ch = 0; ch < numChannels; ++ch)
        channelData[ch] = buffer.getWritePointer (ch);

    for (int i = 0; i < numSamples; ++i)
    {
        const float feedback   = feedbackSmooth.getNextValue();
        const float echoMix    = echoMixSmooth.getNextValue();
        const float cloudLevel = cloudLevelSmooth.getNextValue();
        const float delayF     = delaySmooth.getNextValue();
        const float pitchMix   = pitchMixSmooth.getNextValue();
        const float inGain     = inputSmooth.getNextValue();
        const float spreadAmt  = spreadSmooth.getNextValue();
        const float crossAmt   = bounceSmooth.getNextValue();
        const float revMix     = reverseSmooth.getNextValue();
        const float fz         = freezeSmooth.getNextValue();

        float dry[2] = { 0.0f, 0.0f };
        for (int ch = 0; ch < numChannels; ++ch)
        {
            dry[ch] = channelData[ch][i];
            if (! freeze)
                cloudBuffers[(size_t) ch][(size_t) cloudWritePos] = dry[ch];
        }

        // Bounce feeds the echo input from the left only (mono sum), so echoes truly alternate
        // even for centred or mono sources.
        float delayIn[2] = { 0.0f, 0.0f };

        // Glitch triggers.
        float gateTarget = 1.0f;
        bool inStutter = false;

        if (glitch > 0.0f)
        {
            if (stutterRemaining > 0)
            {
                --stutterRemaining;
                inStutter = true;
            }
            else if (random.nextFloat() < stutterChance)
            {
                stutterLength    = juce::jmax (1, juce::roundToInt (juce::jmap (random.nextFloat(), stutterMinSec, stutterMaxSec) * sr));
                stutterRemaining = stutterLength * random.nextInt (juce::Range<int> (2, 9));
                stutterStart     = (cloudWritePos - stutterLength + 1 + cloudSize) % cloudSize;
                stutterOffset    = 0;
            }

            if (gateRemaining > 0)
            {
                --gateRemaining;
                gateTarget = 0.0f;
            }
            else if (random.nextFloat() < gateChance)
            {
                gateRemaining = juce::roundToInt (juce::jmap (random.nextFloat(), 0.01f, 0.06f) * sr);
                gateTarget = 0.0f;
            }
        }

        // Stutter slice with short fades at each repeat's start and end, so the loop never clicks.
        if (inStutter)
        {
            const float edge = juce::jmin (fadeSamples, 0.5f * (float) stutterLength);
            const float off  = (float) stutterOffset;
            const float env  = juce::jlimit (0.0f, 1.0f,
                                             juce::jmin (off / edge, ((float) stutterLength - 1.0f - off) / edge));

            for (int ch = 0; ch < numChannels; ++ch)
                lastSlice[(size_t) ch] = cloudBuffers[(size_t) ch][(size_t) ((stutterStart + stutterOffset) % cloudSize)] * env;

            stutterOffset = (stutterOffset + 1) % stutterLength;
        }

        // Crossfade into and out of the stutter, and smooth the gate, so nothing switches instantly.
        stutterMix += ((inStutter ? 1.0f : 0.0f) - stutterMix) * fastCoeff;
        gateGain   += (gateTarget - gateGain) * fastCoeff;

        for (int ch = 0; ch < numChannels; ++ch)
            dry[ch] = dry[ch] * (1.0f - stutterMix) + lastSlice[(size_t) ch] * stutterMix;

        if (numChannels == 2)
        {
            const float mono = 0.5f * (dry[0] + dry[1]);
            delayIn[0] = dry[0] * (1.0f - crossAmt) + mono * crossAmt;
            delayIn[1] = dry[1] * (1.0f - crossAmt);
        }
        else
            delayIn[0] = dry[0];

        // Sum active grains.
        float grainOut[2] = { 0.0f, 0.0f };
        for (auto& grain : grains)
        {
            if (! grain.active)
                continue;

            const float env    = std::sin (juce::MathConstants<float>::pi * grain.envPhase);
            const float window = env * env;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float gain = numChannels == 1 ? 0.7f : (ch == 0 ? grain.gainL : grain.gainR);
                grainOut[ch] += window * gain * grain.level * readCloud ((size_t) ch, grain.readPos);
            }

            grain.readPos += grain.increment;
            if (grain.readPos >= (float) cloudSize)
                grain.readPos -= (float) cloudSize;

            grain.envPhase += grain.envStep;
            if (grain.envPhase >= 1.0f)
                grain.active = false;
        }

        // Schedule new grains at random intervals; density sets how often.
        if (density > 0.0f && --grainCountdown <= 0)
        {
            spawnGrain (preset);
            const float interval = juce::jmap (random.nextFloat(), 0.04f, 0.25f) * sr * grainLenScale / density;
            grainCountdown = juce::jmax (1, juce::roundToInt (interval));
        }

        float echo[2]   = { 0.0f, 0.0f };
        float fb[2]     = { 0.0f, 0.0f };
        float held[2]   = { 0.0f, 0.0f };   // untouched delay read, recirculated while frozen
        float revOut[2] = { 0.0f, 0.0f };

        // The pitch shifter delays the loop signal. Take the feedback from a tap that much earlier so
        // every repeat still lands on the grid (Tempo Sync stays in time); the echo output tap is unchanged.
        const float loopLatency = pitchMix * PitchShifter::averageLatency;
        const bool reverseOn    = revMix > 0.0001f;
        const float bufF        = (float) bufferSize;
        auto wrapPos = [bufF] (float p) { return p < 0.0f ? p + bufF : p; };

        for (int ch = 0; ch < numChannels; ++ch)
        {
            // Spread: the right channel's echo time is stretched, so echoes spread across the stereo field.
            // Freeze removes it so the locked delay stays a whole number of samples.
            const float chDelay = juce::jmin (bufF - 2.0f,
                                              delayF * (ch == 1 ? 1.0f + 0.3f * spreadAmt * (1.0f - fz) : 1.0f));

            // Output tap: read the delay line at a fractional, smoothly moving position.
            const float outRaw = readDelay ((size_t) ch, wrapPos ((float) writePos - chDelay));
            const float toned  = toneFilters[(size_t) ch].processSample (outRaw);

            // Loop tap.
            const float loopRaw   = readDelay ((size_t) ch, wrapPos ((float) writePos - juce::jmax (1.0f, chDelay - loopLatency)));
            const float loopToned = loopToneFilters[(size_t) ch].processSample (loopRaw);

            // The tone filter is applied to the output. Dark presets also keep it in the loop, since a
            // low-pass only ever cuts. Bright presets feed back the raw signal: a high shelf inside the
            // loop boosts the highs on every repeat, which made the highs build up and clash.
            // The glitch gate only mutes what you hear; it no longer erases the loop.
            const float loopIn = preset.dark ? loopToned : loopRaw;
            echo[ch] = toned * gateGain;
            held[ch] = outRaw;

            // Shifter always runs so its buffer stays filled; pitchMix fades it in and out.
            const float shifted = shifters[(size_t) ch].process (loopIn, phaseStep);
            fb[ch] = loopIn * (1.0f - pitchMix) + shifted * pitchMix;

            // Reverse echo: two crossfaded heads play the recent delay window backwards.
            // The window is kept inside the delay line, and the result gets the same tone as the forward echo.
            float& t = revPhase[(size_t) ch];
            const float window = juce::jmax (1.0f, juce::jmin (chDelay, bufF - 2.0f - chDelay));
            t += 1.0f;
            if (t >= window)
                t = std::fmod (t, window);

            float reversed = 0.0f;
            if (reverseOn)
            {
                for (int head = 0; head < 2; ++head)
                {
                    float u = t + 0.5f * window * (float) head;
                    if (u >= window)
                        u -= window;

                    const float s = std::sin (juce::MathConstants<float>::pi * u / window);
                    reversed += s * s * readDelay ((size_t) ch, wrapPos ((float) writePos - chDelay - u));
                }
            }
            revOut[ch] = reverseToneFilters[(size_t) ch].processSample (reversed) * gateGain;
        }

        // Write feedback (ping-pong crosses channels) through a soft limiter so high feedback stays stable.
        for (int ch = 0; ch < numChannels; ++ch)
        {
            // Bounce: blend each channel's feedback with the opposite channel's.
            const float source = numChannels == 2 ? fb[ch] * (1.0f - crossAmt) + fb[1 - ch] * crossAmt
                                                  : fb[ch];

            const float conditioned = loopLowPass[(size_t) ch].processSample (loopHighPass[(size_t) ch].processSample (source));
            const float looped      = std::tanh (conditioned * feedback);

            // Freeze crossfades to a lossless loop: the raw delay read goes straight back in at unity gain
            // (no filters, pitch shift or limiter), and new input is muted.
            const float written = looped * (1.0f - fz) + held[ch] * fz;
            delayBuffers[(size_t) ch][(size_t) writePos] = delayIn[ch] * inGain + written;

            // Reverse crossfades the echoes between forward and backwards playback.
            const float echoOut = echo[ch] * (1.0f - revMix) + revOut[ch] * revMix;

            channelData[ch][i] = dry[ch] * (1.0f - echoMix)
                                 + echoOut * echoMix
                                 + grainOut[ch] * cloudLevel;
        }

        writePos      = (writePos + 1) % bufferSize;
        if (! freeze)
            cloudWritePos = (cloudWritePos + 1) % cloudSize;
    }

    if (numChannels == 2)
        reverb.processStereo (channelData[0], channelData[1], numSamples);
    else
        reverb.processMono (channelData[0], numSamples);

    // Glitch crush: occasional bursts of sample-and-hold plus bit reduction on the output,
    // like the stutter and gate. Glitch sets how crushed a burst is, Crush how often they happen.
    {
        const float crushChance = glitch * crushAmt * 3.0f / sr;
        const float levels      = std::exp2 (16.0f - 11.0f * glitch);
        const int holdSamples   = 1 + juce::roundToInt (glitch * 10.0f * sr / 44100.0f); // same pitch of grit at any rate

        for (int i = 0; i < numSamples; ++i)
        {
            if (crushRemaining > 0)
                --crushRemaining;
            else if (glitch > 0.0f && random.nextFloat() < crushChance)
                crushRemaining = juce::roundToInt (juce::jmap (random.nextFloat(), 0.05f, 0.3f) * sr);

            crushEnv += ((crushRemaining > 0 ? 1.0f : 0.0f) - crushEnv) * fastCoeff;
            if (crushEnv < 0.0001f)
                continue;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float x = channelData[ch][i];

                if (crushCounter[(size_t) ch] == 0)
                    crushHeld[(size_t) ch] = std::round (x * levels) / levels;

                crushCounter[(size_t) ch] = (crushCounter[(size_t) ch] + 1) % holdSamples;
                channelData[ch][i] = x + (crushHeld[(size_t) ch] - x) * 0.9f * crushEnv;
            }
        }
    }

    // Width (mid/side), Auto-Pan and the rhythm gate shape the wet signal only, so Mix 0 is a clean
    // bypass. The soft clipper also sits on the wet signal, leaving the dry path untouched.
    const float* dryData[2] = { nullptr, nullptr };
    for (int ch = 0; ch < numChannels; ++ch)
        dryData[ch] = dryBuffer.getReadPointer (ch);

    for (int i = 0; i < numSamples; ++i)
    {
        const float wetAmount = mixSmooth.getNextValue();
        const float width     = widthSmooth.getNextValue();
        const float panDepth  = panDepthSmooth.getNextValue();
        const float duck      = duckSmooth.getNextValue();

        // Rhythm gate on the wet signal: 16 steps per bar, smoothed so the steps don't click.
        const double beat = beatStart + i * beatsPerSample;
        const int step = ((int) std::floor (beat * 4.0)) & 15;
        const float open = rhythmPatterns[rhythmPattern][step] ? 1.0f : 0.0f;
        rhythmGain += ((1.0f - rhythmDepth * (1.0f - open)) - rhythmGain) * fastCoeff;

        float wet[2] = { 0.0f, 0.0f };
        for (int ch = 0; ch < numChannels; ++ch)
            wet[ch] = channelData[ch][i];

        if (numChannels == 2)
        {
            const float mid  = 0.5f * (wet[0] + wet[1]);
            const float side = 0.5f * (wet[0] - wet[1]) * width;
            wet[0] = mid + side;
            wet[1] = mid - side;

            // Auto-Pan: a slow sweep from left to right, equal-power, unity at centre.
            panPhase += twoPi * 0.2f / sr;
            if (panPhase > twoPi)
                panPhase -= twoPi;

            const float pan   = panDepth * std::sin (panPhase);
            const float theta = juce::MathConstants<float>::pi * 0.25f * (1.0f + pan);
            wet[0] *= std::cos (theta) * juce::MathConstants<float>::sqrt2;
            wet[1] *= std::sin (theta) * juce::MathConstants<float>::sqrt2;
        }

        for (int ch = 0; ch < numChannels; ++ch)
            channelData[ch][i] = dryData[ch][i] * (1.0f - wetAmount)
                                 + softClip (wet[ch] * rhythmGain * duck) * wetAmount;
    }
}

juce::AudioProcessorEditor* DelayReverbProcessor::createEditor()
{
    return new DelayReverbEditor (*this);
}

void DelayReverbProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void DelayReverbProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// This creates the plugin instance for the host.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DelayReverbProcessor();
}
