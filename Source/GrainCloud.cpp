#include "GrainCloud.h"

void GrainCloud::prepare (double sampleRate)
{
    sampleRate_ = sampleRate;
    size_ = juce::roundToInt (seconds * sampleRate);

    for (auto& buffer : buffers)
        buffer.assign ((size_t) size_, 0.0f);

    writePos = 0;
    countdown = 0;

    for (auto& grain : grains)
        grain = Grain {};
}

void GrainCloud::setGrainSize (float amount)
{
    minSec = juce::jmap (amount, 0.02f, 0.15f);
    maxSec = juce::jmap (amount, 0.10f, 0.60f);
}

float GrainCloud::lengthScale() const
{
    // Average grain at the default Grain Size is 0.2175 s.
    return juce::jlimit (0.25f, 4.0f, 0.5f * (minSec + maxSec) / 0.2175f);
}

void GrainCloud::render (int numChannels, float* out)
{
    for (auto& grain : grains)
    {
        if (! grain.active)
            continue;

        const float env    = std::sin (juce::MathConstants<float>::pi * grain.envPhase);
        const float window = env * env;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float gain = numChannels == 1 ? 0.7f : (ch == 0 ? grain.gainL : grain.gainR);
            out[ch] += window * gain * grain.level * read ((size_t) ch, grain.readPos);
        }

        grain.readPos += grain.increment;
        if (grain.readPos >= (float) size_)
            grain.readPos -= (float) size_;

        grain.envPhase += grain.envStep;
        if (grain.envPhase >= 1.0f)
            grain.active = false;
    }
}

void GrainCloud::schedule (const std::array<int, 4>& pitches, float density, juce::Random& random)
{
    if (density > 0.0f && --countdown <= 0)
    {
        spawn (pitches, random);
        const float interval = juce::jmap (random.nextFloat(), 0.04f, 0.25f)
                               * (float) sampleRate_ * lengthScale() / density;
        countdown = juce::jmax (1, juce::roundToInt (interval));
    }
}

void GrainCloud::spawn (const std::array<int, 4>& pitches, juce::Random& random)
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

    const int semis   = pitches[(size_t) random.nextInt (4)];
    const float ratio = (float) std::pow (2.0, semis / 12.0);
    const float sr    = (float) sampleRate_;

    // Start somewhere in the recent past and keep the grain behind the write head.
    const float back = juce::jmap (random.nextFloat(), 0.5f, 1.5f) * sr;
    float length     = juce::jmap (random.nextFloat(), minSec, maxSec) * sr;
    length           = juce::jmax (1.0f, juce::jmin (length, 0.9f * back / ratio));

    float position = (float) writePos - back;
    if (position < 0.0f)
        position += (float) size_;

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

float GrainCloud::read (size_t channel, float position) const
{
    if (position >= (float) size_)
        position -= (float) size_;

    const int i0 = (int) position;
    const float frac = position - (float) i0;
    const int i1 = (i0 + 1) % size_;

    const auto& buffer = buffers[channel];
    return buffer[(size_t) i0] * (1.0f - frac) + buffer[(size_t) i1] * frac;
}
