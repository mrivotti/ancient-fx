// Offline render tests for AncientFx. Renders audio through the processor without a host
// and checks level, stability, stereo behaviour and loudness consistency.
#include "../Source/PluginProcessor.h"
#include <cstdio>

namespace
{
    int failures = 0;

    void check (bool ok, const juce::String& what)
    {
        std::printf ("  [%s] %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
        if (! ok) ++failures;
    }

    struct Audio { std::vector<float> l, r; };

    void setParam (DelayReverbProcessor& p, const char* id, float plainValue)
    {
        auto* param = p.apvts.getParameter (id);
        jassert (param != nullptr);
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
    }

    void setDefaults (DelayReverbProcessor& p)
    {
        for (auto* param : p.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
                rp->setValueNotifyingHost (rp->getDefaultValue());
    }

    std::unique_ptr<DelayReverbProcessor> makeProcessor (double sr, int preset)
    {
        auto p = std::make_unique<DelayReverbProcessor>();
        p->setRateAndBufferSizeDetails (sr, 512);
        p->prepareToPlay (sr, 512);
        setDefaults (*p);
        setParam (*p, "preset", (float) preset);
        return p;
    }

    Audio render (DelayReverbProcessor& p, const Audio& in)
    {
        Audio out { in.l, in.r };
        juce::MidiBuffer midi;
        const int n = (int) in.l.size();
        for (int start = 0; start < n; start += 512)
        {
            const int len = juce::jmin (512, n - start);
            juce::AudioBuffer<float> b (2, len);
            b.copyFrom (0, 0, in.l.data() + start, len);
            b.copyFrom (1, 0, in.r.data() + start, len);
            p.processBlock (b, midi);
            std::copy (b.getReadPointer (0), b.getReadPointer (0) + len, out.l.begin() + start);
            std::copy (b.getReadPointer (1), b.getReadPointer (1) + len, out.r.begin() + start);
        }
        return out;
    }

    Audio noise (double sr, double seconds, float amp, double activeSeconds, bool mono, int seed = 1)
    {
        const int n = (int) (seconds * sr), active = (int) (activeSeconds * sr);
        Audio a { std::vector<float> ((size_t) n, 0.0f), std::vector<float> ((size_t) n, 0.0f) };
        juce::Random rng (seed);
        for (int i = 0; i < active; ++i)
        {
            a.l[(size_t) i] = amp * (rng.nextFloat() * 2.0f - 1.0f);
            a.r[(size_t) i] = mono ? a.l[(size_t) i] : amp * (rng.nextFloat() * 2.0f - 1.0f);
        }
        return a;
    }

    double rms (const std::vector<float>& v, size_t from, size_t to)
    {
        double s = 0.0;
        for (size_t i = from; i < to; ++i) s += (double) v[i] * v[i];
        return std::sqrt (s / (double) std::max<size_t> (1, to - from));
    }

    double energy (const std::vector<float>& v, size_t from, size_t to)
    {
        double s = 0.0;
        for (size_t i = from; i < to; ++i) s += (double) v[i] * v[i];
        return s;
    }

    bool allFinite (const Audio& a)
    {
        for (float x : a.l) if (! std::isfinite (x)) return false;
        for (float x : a.r) if (! std::isfinite (x)) return false;
        return true;
    }

    float peak (const Audio& a)
    {
        float m = 0.0f;
        for (float x : a.l) m = juce::jmax (m, std::abs (x));
        for (float x : a.r) m = juce::jmax (m, std::abs (x));
        return m;
    }

    double db (double ratio) { return 20.0 * std::log10 (juce::jmax (1.0e-12, ratio)); }

    // Every preset, at default and worst-case settings, must stay finite, bounded and DC-free.
    void testPresetSweep()
    {
        std::printf ("Preset sweep (finite, peak, DC, tail)\n");
        int passedQuietly = 0;
        for (double sr : { 44100.0, 96000.0 })
            for (size_t i = 0; i < DelayReverbProcessor::numPresets; ++i)
                for (int worst = 0; worst < 2; ++worst)
                {
                    auto p = makeProcessor (sr, (int) i);
                    if (worst)
                    {
                        setParam (*p, "intensity", 1.0f);
                        setParam (*p, "glitch", 1.0f);
                        setParam (*p, "freeze", 0.0f);
                    }
                    auto out = render (*p, noise (sr, 8.0, 0.7f, 1.0, false));

                    const size_t n = out.l.size();
                    double mean = 0.0;
                    for (size_t k = n - (size_t) sr; k < n; ++k) mean += out.l[k];
                    mean /= sr;

                    const float pk = peak (out);
                    const bool ok = allFinite (out) && pk <= 1.0f && std::abs (mean) < 0.01;
                    if (! ok || (worst && i == 0))
                        check (ok, juce::String (DelayReverbProcessor::presets[i].name) + " @" + juce::String ((int) sr)
                                   + (worst ? " worst" : " default") + "  peak " + juce::String (pk, 3)
                                   + "  dc " + juce::String (mean, 4));
                    else
                        ++passedQuietly;
                }
        check (true, juce::String (passedQuietly) + " further preset/rate/setting combinations passed silently");
    }

    // Freeze with maximum glitch and feedback must stay bounded and finite.
    void testFreezeStability()
    {
        std::printf ("Freeze stability\n");
        for (size_t i = 0; i < DelayReverbProcessor::numPresets; ++i)
        {
            auto p = makeProcessor (44100.0, (int) i);
            setParam (*p, "intensity", 1.0f);
            setParam (*p, "glitch", 1.0f);
            auto in = noise (44100.0, 12.0, 0.7f, 2.0, false);
            // Engage freeze after the burst.
            auto first  = render (*p, Audio { { in.l.begin(), in.l.begin() + 88200 }, { in.r.begin(), in.r.begin() + 88200 } });
            setParam (*p, "freeze", 1.0f);
            auto second = render (*p, Audio { { in.l.begin() + 88200, in.l.end() }, { in.r.begin() + 88200, in.r.end() } });
            if (! allFinite (first) || ! allFinite (second) || peak (second) > 1.0f)
                check (false, juce::String (DelayReverbProcessor::presets[i].name) + " freeze unstable");
        }
        check (true, "all presets stayed finite and <= 1.0 under Freeze");
    }

    // With Intensity 0 and Mix 1 the plugin should be (close to) transparent.
    void testUnityAtZeroIntensity()
    {
        std::printf ("Unity gain at Intensity 0\n");
        for (size_t i : { (size_t) 0, (size_t) 6, (size_t) 16 })
        {
            auto p = makeProcessor (44100.0, (int) i);
            setParam (*p, "intensity", 0.0f);
            setParam (*p, "glitch", 0.0f);
            auto in  = noise (44100.0, 3.0, 0.25f, 3.0, false);
            auto out = render (*p, in);
            const size_t a = 44100, b = in.l.size();
            const double d = db (rms (out.l, a, b) / rms (in.l, a, b));
            check (std::abs (d) < 0.5, juce::String (DelayReverbProcessor::presets[i].name) + ": output vs input "
                                           + juce::String (d, 2) + " dB (want within 0.5)");
        }
    }

    // Ping-pong should alternate sides even for a mono (L == R) source.
    void testPingPong()
    {
        std::printf ("Ping-pong on mono input (Glass Ping)\n");
        const double sr = 44100.0;
        auto p = makeProcessor (sr, 1);
        setParam (*p, "glitch", 0.0f);
        setParam (*p, "reverbAmt", 0.0f);
        setParam (*p, "intensity", 1.0f);
        Audio in { std::vector<float> ((size_t) (2 * sr), 0.0f), std::vector<float> ((size_t) (2 * sr), 0.0f) };
        // Impulse at 200 ms, after the Bounce smoother has settled.
        const size_t t0 = (size_t) (0.2 * sr);
        for (size_t i = 0; i < 64; ++i) in.l[t0 + i] = in.r[t0 + i] = 0.5f * (i < 32 ? 1.0f : -1.0f);
        auto out = render (*p, in);

        const size_t d = (size_t) (0.240 * sr), w = (size_t) (0.04 * sr);
        auto win = [&] (const std::vector<float>& v, int k) { return energy (v, t0 + (size_t) k * d - w / 2, t0 + (size_t) k * d + w); };
        const double l1 = win (out.l, 1), r1 = win (out.r, 1), l2 = win (out.l, 2), r2 = win (out.r, 2);
        std::printf ("    echo1 L/R energy %.2e / %.2e   echo2 L/R %.2e / %.2e\n", l1, r1, l2, r2);
        check (l1 > 4.0 * r1, "echo 1 is predominantly left");
        check (r2 > 4.0 * l2, "echo 2 is predominantly right");
    }

    // Cloud level should not swing wildly with Grain Size.
    void testGrainLoudness()
    {
        std::printf ("Grain loudness vs Grain Size (Quiet Harbour)\n");
        const double sr = 44100.0;
        std::vector<double> levels;
        for (float gs : { 0.0f, 0.5f, 1.0f })
        {
            double acc = 0.0;
            const int runs = 3;
            for (int run = 0; run < runs; ++run)
            {
                auto p = makeProcessor (sr, 20);
                setParam (*p, "intensity", 1.0f);
                setParam (*p, "glitch", 0.0f);
                setParam (*p, "echoAmt", 0.0f);
                setParam (*p, "reverbAmt", 0.0f);
                setParam (*p, "grainSize", gs);
                auto in  = noise (sr, 25.0, 0.3f, 25.0, false, 10 + run);
                auto out = render (*p, in);
                // Remove the known dry path (Reverb dry gain = 1 - 0.3 * intensity) to leave grains only.
                std::vector<float> g (out.l.size());
                for (size_t i = 0; i < g.size(); ++i) g[i] = out.l[i] - 0.7f * in.l[i];
                acc += rms (g, (size_t) (5 * sr), g.size());
            }
            levels.push_back (acc / 3.0);
            std::printf ("    grainSize %.1f -> grain rms %.4f\n", gs, levels.back());
        }
        const double lo = *std::min_element (levels.begin(), levels.end());
        const double hi = *std::max_element (levels.begin(), levels.end());
        check (db (hi / lo) < 4.0, "grain level spread " + juce::String (db (hi / lo), 1) + " dB (want < 4)");
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    testUnityAtZeroIntensity();
    testPingPong();
    testGrainLoudness();
    testFreezeStability();
    testPresetSweep();
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
