#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

// A rolling recording of the recent input plus a swarm of short, windowed, pitched and panned
// grains read back from it. The stutter effect also slices this recording.
class GrainCloud
{
public:
    static constexpr float seconds   = 4.0f;
    static constexpr int   maxGrains = 16;

    // Allocates the recording and clears all state. Call from prepareToPlay.
    void prepare (double sampleRate);

    // Grain Size knob (0..1): sets the shortest and longest grain.
    void setGrainSize (float amount);

    // Longer grains overlap more and get louder; this scales the spawn interval to compensate.
    float lengthScale() const;

    // Recording. record() writes at the current position, advance() moves on one sample.
    void record (size_t channel, float x)        { buffers[channel][(size_t) writePos] = x; }
    void advance()                               { writePos = (writePos + 1) % size_; }
    int size() const                             { return size_; }
    int writePosition() const                    { return writePos; }
    float at (size_t channel, int index) const   { return buffers[channel][(size_t) index]; }

    // Adds one sample of every active grain into out[0..numChannels) and moves the grains on.
    void render (int numChannels, float* out);

    // Starts a new grain when the random countdown runs out. density sets how often.
    void schedule (const std::array<int, 4>& pitches, float density, juce::Random& random);

private:
    struct Grain
    {
        bool active = false;
        float readPos = 0.0f;
        float increment = 1.0f;
        float envPhase = 0.0f;
        float envStep = 0.0f;
        float gainL = 0.0f;
        float gainR = 0.0f;
        float level = 1.0f;     // pitch-dependent trim: up-pitched grains are quieter
    };

    void spawn (const std::array<int, 4>& pitches, juce::Random& random);
    float read (size_t channel, float position) const;

    double sampleRate_ = 44100.0;
    int size_ = 0;
    int writePos = 0;
    int countdown = 0;
    float minSec = 0.08f, maxSec = 0.35f;

    std::array<std::vector<float>, 2> buffers;
    std::array<Grain, maxGrains> grains {};
};
