#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// Granular-style pitch shifter: two crossfaded read heads moving through a
// short delay window. The read speed sets the pitch.
class PitchShifter
{
public:
    static constexpr int windowSize = 2048;
    static constexpr int minDelay   = 256;
    static constexpr int bufferSize = 4096;
    // Mean delay the shifter adds to the signal passing through it (samples).
    static constexpr float averageLatency = (float) minDelay + 0.5f * (float) windowSize;

    void reset()
    {
        buffer.fill (0.0f);
        writePos = 0;
        phase = 0.0f;
    }

    // phaseStep: per-sample change of the grain phase (sets the pitch ratio).
    float process (float input, float phaseStep)
    {
        buffer[(size_t) writePos] = input;

        float out = 0.0f;
        for (int head = 0; head < 2; ++head)
        {
            float p = phase + 0.5f * (float) head;
            if (p >= 1.0f) p -= 1.0f;

            const float s    = std::sin (juce::MathConstants<float>::pi * p);
            const float gain = s * s; // two heads 0.5 apart always sum to 1

            const float delay = (float) minDelay + (float) windowSize * p;
            float readPos = (float) writePos - delay;
            if (readPos < 0.0f) readPos += (float) bufferSize;

            const int i0 = (int) readPos;
            const float frac = readPos - (float) i0;
            const int i1 = (i0 + 1) % bufferSize;

            out += gain * (buffer[(size_t) i0] * (1.0f - frac) + buffer[(size_t) i1] * frac);
        }

        phase += phaseStep;
        while (phase < 0.0f) phase += 1.0f;
        while (phase >= 1.0f) phase -= 1.0f;

        writePos = (writePos + 1) % bufferSize;
        return out;
    }

private:
    std::array<float, bufferSize> buffer {};
    int writePos = 0;
    float phase = 0.0f;
};
