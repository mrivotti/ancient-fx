// Offline render tests for AncientFx. Renders audio through the processor without a host
// and checks level, stability, stereo behaviour and loudness consistency.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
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
    // ---- Fixes after the first review round ------------------------------------------------

    struct TestPlayHead : juce::AudioPlayHead
    {
        double bpm = 120.0;
        bool playing = false;
        double ppq = 0.0;

        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            info.setIsPlaying (playing);
            info.setPpqPosition (ppq);
            return info;
        }
    };

    Audio silence (double sr, double seconds)
    {
        const size_t n = (size_t) (seconds * sr);
        return { std::vector<float> (n, 0.0f), std::vector<float> (n, 0.0f) };
    }

    Audio sine (double sr, double seconds, float freq, float amp)
    {
        auto a = silence (sr, seconds);
        for (size_t i = 0; i < a.l.size(); ++i)
            a.l[i] = a.r[i] = amp * std::sin (juce::MathConstants<float>::twoPi * freq * (float) i / (float) sr);
        return a;
    }

    // Mix 0 must return the input untouched, whatever the other controls are doing.
    void testMixBypass()
    {
        std::printf ("Mix 0 is a clean bypass\n");
        auto p = makeProcessor (44100.0, 2);
        setParam (*p, "mix", 0.0f);
        setParam (*p, "width", 2.0f);
        setParam (*p, "autoPan", 1.0f);
        setParam (*p, "rhythmDepth", 1.0f);
        setParam (*p, "glitch", 1.0f);
        setParam (*p, "intensity", 1.0f);
        auto in  = noise (44100.0, 3.0, 0.95f, 3.0, false);
        auto out = render (*p, in);
        double worst = 0.0;
        for (size_t i = 44100 / 5; i < in.l.size(); ++i)
            worst = std::max ({ worst, (double) std::abs (out.l[i] - in.l[i]), (double) std::abs (out.r[i] - in.r[i]) });
        check (worst < 1.0e-6, "max difference from input " + juce::String (worst, 8) + " (input peaks at 0.95)");
    }

    // Freeze should hold the loop at constant level, and Glitch (gate) must not wear it away.
    void testFreezeHold()
    {
        std::printf ("Freeze holds the loop (Velvet Cave)\n");
        const double sr = 44100.0;
        auto p = makeProcessor (sr, 4);
        setParam (*p, "intensity", 1.0f);
        setParam (*p, "glitch", 0.0f);
        setParam (*p, "reverbAmt", 0.0f);
        setParam (*p, "cloudAmt", 0.0f);

        render (*p, noise (sr, 1.0, 0.5f, 1.0, false));
        setParam (*p, "freeze", 1.0f);
        auto early = render (*p, silence (sr, 3.0));

        setParam (*p, "glitch", 1.0f);          // gate dropouts for six seconds
        setParam (*p, "stutterAmt", 0.0f);
        setParam (*p, "crushAmt", 0.0f);
        render (*p, silence (sr, 6.0));

        setParam (*p, "glitch", 0.0f);
        auto late = render (*p, silence (sr, 2.0));

        const double e = rms (early.l, (size_t) sr, (size_t) (2 * sr));
        const double l = rms (late.l, (size_t) (0.5 * sr), (size_t) (1.5 * sr));
        std::printf ("    level just after freezing %.4f, after 6 s of gate glitching %.4f\n", e, l);
        check (e > 0.01, "frozen loop is audible");
        check (std::abs (db (l / e)) < 1.0, "level change " + juce::String (db (l / e), 2) + " dB (want within 1)");
    }

    // Crush should come in bursts, not run all the time at the default Glitch setting.
    void testCrushBursts()
    {
        std::printf ("Crush happens in bursts\n");
        const double sr = 44100.0;
        auto p = makeProcessor (sr, 0);
        setParam (*p, "intensity", 0.0f);   // unity, so any difference from the input is crush
        setParam (*p, "stutterAmt", 0.0f);
        setParam (*p, "gateAmt", 0.0f);
        auto in  = sine (sr, 30.0, 1000.0f, 0.5f);
        auto out = render (*p, in);

        const size_t win = (size_t) (0.05 * sr);
        int crushed = 0, total = 0;
        for (size_t s0 = win; s0 + win < in.l.size(); s0 += win, ++total)
        {
            float d = 0.0f;
            for (size_t i = s0; i < s0 + win; ++i) d = std::max (d, std::abs (out.l[i] - in.l[i]));
            if (d > 1.0e-3f) ++crushed;
        }
        const double frac = (double) crushed / total;
        std::printf ("    %.0f%% of 50 ms windows were crushed\n", 100.0 * frac);
        check (frac > 0.02 && frac < 0.5, "crushed fraction between 2% and 50%");
    }

    // With the transport stopped the host's position is frozen; the rhythm gate must keep running.
    void testRhythmGateWhenStopped()
    {
        std::printf ("Rhythm gate runs while the transport is stopped\n");
        const double sr = 44100.0;
        TestPlayHead host;
        auto p = makeProcessor (sr, 0);
        p->setPlayHead (&host);
        setParam (*p, "intensity", 0.0f);
        setParam (*p, "glitch", 0.0f);
        setParam (*p, "rhythmDepth", 1.0f);
        setParam (*p, "rhythmPattern", 0.0f);   // Pump: open on each beat only
        auto out = render (*p, noise (sr, 4.0, 0.3f, 4.0, false));

        std::vector<double> levels;
        for (int k = 4; k < 30; ++k)            // 125 ms sixteenth-notes at 120 BPM, skipping the edges
            levels.push_back (rms (out.l, (size_t) ((k * 0.125 + 0.02) * sr), (size_t) ((k * 0.125 + 0.105) * sr)));
        const double open = *std::max_element (levels.begin(), levels.end());
        int closed = 0;
        for (double v : levels) if (v < 0.2 * open) ++closed;
        std::printf ("    %d of %d steps closed (pattern closes 3 of every 4)\n", closed, (int) levels.size());
        check (closed >= (int) levels.size() / 2, "gate is shaping the signal");
        p->setPlayHead (nullptr);
    }

    // At a tempo where the chosen note is longer than the delay line, the echo falls back to a shorter note.
    void testTempoSyncFallback()
    {
        std::printf ("Tempo Sync falls back when the note is longer than the delay line\n");
        const double sr = 44100.0;
        TestPlayHead host;
        host.bpm = 40.0;     // one bar = 6 s, longer than the 4 s delay line
        host.playing = true;
        auto p = makeProcessor (sr, 1);
        p->setPlayHead (&host);
        setParam (*p, "glitch", 0.0f);
        setParam (*p, "reverbAmt", 0.0f);
        setParam (*p, "intensity", 1.0f);
        setParam (*p, "tempoSync", 1.0f);
        setParam (*p, "division", 5.0f);

        Audio in = silence (sr, 8.0);
        const size_t t0 = (size_t) (0.3 * sr);
        for (size_t i = 0; i < 64; ++i) in.l[t0 + i] = in.r[t0 + i] = 0.5f * (i < 32 ? 1.0f : -1.0f);
        auto out = render (*p, in);

        auto at = [&] (double sec)
        {
            const size_t a = t0 + (size_t) ((sec - 0.05) * sr), b = t0 + (size_t) ((sec + 0.05) * sr);
            return energy (out.l, a, b) + energy (out.r, a, b);
        };
        const double half = at (3.0), clamped = at (4.0);
        std::printf ("    energy at 3.0 s (half a bar) %.2e, at 4.0 s (clamped) %.2e\n", half, clamped);
        check (half > 1.0e-3, "echo lands at half a bar (3.0 s)");
        check (clamped < 1.0e-3 * half, "nothing at the old clamped 4.0 s");
        p->setPlayHead (nullptr);
    }

    // The pitch shifter delays each repeat; the loop is compensated so repeats stay on the tempo grid.
    void testPitchLatencyCompensation()
    {
        std::printf ("Repeats stay on the grid with pitch shifting (Soft Lamplight, synced 1/4)\n");
        const double sr = 44100.0;
        TestPlayHead host;
        host.playing = true;
        auto p = makeProcessor (sr, 21);
        p->setPlayHead (&host);
        setParam (*p, "glitch", 0.0f);
        setParam (*p, "reverbAmt", 0.0f);
        setParam (*p, "intensity", 1.0f);
        setParam (*p, "tempoSync", 1.0f);
        setParam (*p, "division", 3.0f);        // 0.5 s at 120 BPM
        setParam (*p, "pitchAmt", 0.0143f);     // ~0.1 semitone: pitch path on, impulse stays an impulse

        Audio in = silence (sr, 2.5);
        const size_t t0 = (size_t) (0.3 * sr);
        for (size_t i = 0; i < 64; ++i) in.l[t0 + i] = in.r[t0 + i] = 0.5f * (i < 32 ? 1.0f : -1.0f);
        auto out = render (*p, in);

        // Amplitude-weighted centre of the second repeat, in seconds after the grid time 2 * 0.5 s.
        const size_t a = t0 + (size_t) (0.88 * sr), b = t0 + (size_t) (1.12 * sr);
        double wsum = 0.0, tsum = 0.0;
        for (size_t i = a; i < b; ++i)
        {
            const double w = std::abs (out.l[i]) + std::abs (out.r[i]);
            wsum += w;
            tsum += w * (double) (i - t0) / sr;
        }
        const double centre = wsum > 0.0 ? tsum / wsum : 0.0;
        const double errMs = 1000.0 * (centre - 1.0);
        std::printf ("    second repeat centred %.1f ms from the grid\n", errMs);
        check (wsum > 0.0 && std::abs (errMs) < 8.0, "within 8 ms of the grid (uncompensated would be about +27 ms)");
        p->setPlayHead (nullptr);
    }

    // Reverse with a long delay and Spread must stay inside the delay line.
    void testReverseLongDelay()
    {
        std::printf ("Reverse with a 2 s delay and Spread (Quiet Harbour)\n");
        auto p = makeProcessor (44100.0, 20);
        setParam (*p, "intensity", 1.0f);
        setParam (*p, "reverseAmt", 1.0f);
        setParam (*p, "spread", 1.0f);
        auto out = render (*p, noise (44100.0, 10.0, 0.5f, 2.0, false));
        check (allFinite (out) && peak (out) <= 1.0f, "finite and bounded, peak " + juce::String (peak (out), 3));
        check (rms (out.l, (size_t) (6 * 44100), out.l.size()) > 0.0, "reverse echo present");
    }

    // Switching presets while audio plays should not produce a step in the output.
    void testPresetSwitching()
    {
        std::printf ("Preset switching while playing\n");
        const double sr = 44100.0;
        auto p = makeProcessor (sr, 0);
        setParam (*p, "glitch", 0.0f);
        auto in = sine (sr, 8.0, 200.0f, 0.3f);
        Audio out = silence (sr, 8.0);
        juce::MidiBuffer midi;
        const int block = 512;
        for (size_t start = 0; start + block <= in.l.size(); start += block)
        {
            if ((start / (size_t) (0.3 * sr)) != ((start + block) / (size_t) (0.3 * sr)) || start == 0)
                setParam (*p, "preset", (float) ((start / (size_t) (0.3 * sr)) % DelayReverbProcessor::numPresets));
            juce::AudioBuffer<float> b (2, block);
            b.copyFrom (0, 0, in.l.data() + start, block);
            b.copyFrom (1, 0, in.r.data() + start, block);
            p->processBlock (b, midi);
            std::copy (b.getReadPointer (0), b.getReadPointer (0) + block, out.l.begin() + (long) start);
        }
        float maxStep = 0.0f;
        size_t at = 0;
        const size_t rendered = (out.l.size() / (size_t) block) * (size_t) block;   // the last partial block isn't processed
        for (size_t i = 1; i < rendered; ++i)
            if (std::abs (out.l[i] - out.l[i - 1]) > maxStep) { maxStep = std::abs (out.l[i] - out.l[i - 1]); at = i; }
        std::printf ("    largest sample-to-sample step %.4f at %.3f s (preset segment %d; input sine's own step is 0.0085)\n",
                     maxStep, (double) at / sr, (int) ((double) at / sr / 0.3));
        check (maxStep < 0.1f, "no large steps in the output");
    }

    void testTailLength()
    {
        std::printf ("Reported tail length\n");
        auto p = makeProcessor (44100.0, 4);
        render (*p, noise (44100.0, 0.5, 0.3f, 0.5, false));
        const double t = p->getTailLengthSeconds();
        check (t > 0.5 && t <= 30.0, "tail " + juce::String (t, 1) + " s is plausible");
        setParam (*p, "freeze", 1.0f);
        render (*p, silence (44100.0, 0.2));
        check (p->getTailLengthSeconds() >= 30.0, "Freeze reports the maximum tail");
    }
}

// Draws the editor to a PNG, to check the layout without a host: --snapshot=file.png [--skin=N]
int runSnapshot (const juce::File& file, int skin)
{
    ancient::theme::applySkin (skin);
    DelayReverbProcessor proc;
    std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
    juce::MessageManager::getInstance()->runDispatchLoopUntil (100);

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
    file.deleteFile();
    juce::PNGImageFormat png;
    std::unique_ptr<juce::FileOutputStream> out (file.createOutputStream());
    return out != nullptr && png.writeImageToStream (image, *out) ? 0 : 1;
}

// Renders the website's audio examples: a recording run through four presets, knobs at their defaults.
// --render=in.wav --out=dir
static int runExamples (const juce::File& input, const juce::File& folder)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (input));

    if (reader == nullptr || folder.createDirectory().failed())
    {
        std::printf ("Cannot read %s or create the output folder\n", input.getFullPathName().toRawUTF8());
        return 1;
    }

    const double sr = reader->sampleRate;
    const int inputLength = (int) reader->lengthInSamples;
    const int total = inputLength + (int) (4.0 * sr);   // room for the echoes to ring on
    juce::AudioBuffer<float> source (2, total);
    source.clear();
    reader->read (&source, 0, inputLength, 0, true, true);

    Audio in { { source.getReadPointer (0), source.getReadPointer (0) + total },
               { source.getReadPointer (1), source.getReadPointer (1) + total } };

    for (const juce::String name : { "Glass Ping", "Midnight Tape", "Neon Rain", "Dust Radio" })
    {
        int preset = 0;
        while (preset < (int) DelayReverbProcessor::numPresets && name != DelayReverbProcessor::presets[(size_t) preset].name)
            ++preset;

        if (preset == (int) DelayReverbProcessor::numPresets)
            return 1;

        auto p = makeProcessor (sr, preset);
        auto out = render (*p, in);

        // The tail is cut off here, so fade out over the last 1.5 s.
        const int fade = (int) (1.5 * sr);
        for (int i = 0; i < fade; ++i)
        {
            const float gain = (float) (fade - 1 - i) / (float) fade;
            out.l[(size_t) (total - fade + i)] *= gain;
            out.r[(size_t) (total - fade + i)] *= gain;
        }

        const auto file = folder.getChildFile (name.toLowerCase().replaceCharacter (' ', '-') + ".wav");
        file.deleteFile();
        auto stream = file.createOutputStream();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> writer (
            stream != nullptr ? wav.createWriterFor (stream.get(), sr, 2, 24, {}, 0) : nullptr);

        if (writer != nullptr)
            stream.release();   // the writer owns it now

        const float* channels[] { out.l.data(), out.r.data() };

        if (writer == nullptr || ! writer->writeFromFloatArrays (channels, 2, total))
            return 1;

        std::printf ("%s  peak %.3f\n", file.getFileName().toRawUTF8(), peak (out));
    }

    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    juce::String snapshot, recording, folder;
    int skin = 0;
    for (int i = 1; i < argc; ++i)
    {
        const juce::String arg (argv[i]);
        if (arg.startsWith ("--snapshot="))
            snapshot = arg.fromFirstOccurrenceOf ("=", false, false);
        else if (arg.startsWith ("--render="))
            recording = arg.fromFirstOccurrenceOf ("=", false, false);
        else if (arg.startsWith ("--out="))
            folder = arg.fromFirstOccurrenceOf ("=", false, false);
        else if (arg.startsWith ("--skin="))
            skin = arg.fromFirstOccurrenceOf ("=", false, false).getIntValue();
    }
    if (snapshot.isNotEmpty())
        return runSnapshot (juce::File::getCurrentWorkingDirectory().getChildFile (snapshot), skin);

    if (recording.isNotEmpty())
    {
        const auto cwd = juce::File::getCurrentWorkingDirectory();
        return runExamples (cwd.getChildFile (recording), cwd.getChildFile (folder.isNotEmpty() ? folder : "examples"));
    }

    testUnityAtZeroIntensity();
    testPingPong();
    testGrainLoudness();
    testFreezeStability();
    testMixBypass();
    testFreezeHold();
    testCrushBursts();
    testRhythmGateWhenStopped();
    testTempoSyncFallback();
    testPitchLatencyCompensation();
    testReverseLongDelay();
    testPresetSwitching();
    testTailLength();
    testPresetSweep();
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
