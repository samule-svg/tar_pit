// TAR PIT test program: stress tests for the reverb engine, and a host-style check of the built VST3.
// Usage: TarPitTests ["path/to/TAR PIT.vst3"] [snapshot.png]
// Exit code 0 = every test passed.

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "Shapes.h"
#include <chrono>
#include <set>

namespace
{
    int failures = 0, checks = 0;

    void check (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++failures;
            std::cout << "  FAIL: " << what << std::endl;
        }
    }

    // Two values of one parameter mean the same setting when they read the same to the user, or are within
    // one step of each other (a host may write a raw in-between value that the parameter then snaps).
    bool sameSetting (juce::AudioProcessorParameter& a, juce::AudioProcessorParameter& b)
    {
        const float va = a.getValue(), vb = b.getValue();
        return std::abs (va - vb) < 1.0e-3f || a.getText (va, 64) == b.getText (vb, 64);
    }

    void section (const juce::String& name) { std::cout << "\n== " << name << std::endl; }

    struct Stats
    {
        float peak = 0.0f;
        double sumSq = 0.0;
        long long count = 0;
        bool finite = true;
        double rms() const { return count > 0 ? std::sqrt (sumSq / (double) count) : 0.0; }
        void add (const juce::AudioBuffer<float>& b, int n)
        {
            for (int c = 0; c < b.getNumChannels(); ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float v = b.getSample (c, i);
                    if (! std::isfinite (v)) finite = false;
                    peak = juce::jmax (peak, std::abs (v));
                    sumSq += (double) v * v;
                    ++count;
                }
        }
    };

    // Runs 'seconds' of audio in blocks of 'block' samples. Input: white noise while noiseSeconds > t, then silence.
    Stats run (juce::AudioProcessor& p, int channels, double sr, int block, double seconds, double noiseSeconds,
               juce::Random& rng, std::function<void (int)> perBlock = {})
    {
        Stats s;
        juce::AudioBuffer<float> buf (channels, block);
        juce::MidiBuffer midi;
        const long long total = (long long) (seconds * sr), noiseEnd = (long long) (noiseSeconds * sr);
        int blockIndex = 0;
        for (long long pos = 0; pos < total; pos += block, ++blockIndex)
        {
            const int n = (int) juce::jmin ((long long) block, total - pos);
            buf.setSize (channels, n, false, false, true);
            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < n; ++i)
                    buf.setSample (c, i, pos + i < noiseEnd ? (rng.nextFloat() * 2.0f - 1.0f) * 0.5f : 0.0f);
            if (perBlock) perBlock (blockIndex);
            p.processBlock (buf, midi);
            s.add (buf, n);
        }
        return s;
    }

    void setParam (juce::AudioProcessorValueTreeState& s, const juce::String& id, float value)
    {
        if (auto* p = s.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (value));
        else
            check (false, "missing parameter " + id);
    }

    const char* prefixes[numEngines] = { "a", "h", "c", "w", "d", "m" };

    std::unique_ptr<SimpleVerbProcessor> makeProcessor (int channels, double sr, int block)
    {
        auto p = std::make_unique<SimpleVerbProcessor>();
        const auto set = channels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (set);
        layout.outputBuses.add (set);
        check (p->setBusesLayout (layout), "bus layout " + juce::String (channels) + " ch accepted");
        p->setRateAndBufferSizeDetails (sr, block);
        p->prepareToPlay (sr, block);
        return p;
    }

    // ------------------------------------------------------------------
    void testParameters()
    {
        section ("Parameters");
        SimpleVerbProcessor p;
        const auto& params = p.getParameters();
        std::set<juce::String> ids;
        for (auto* prm : params)
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
                ids.insert (r->getParameterID());
        std::cout << "  " << params.size() << " parameters" << std::endl;
        check (params.size() == numEngines * 16 + 1 + 3 + 1 + TarEq::numBands * 3, "parameter count");
        check ((int) ids.size() == params.size(), "parameter IDs are unique");
        for (auto* prm : params)
        {
            const float d = prm->getDefaultValue();
            check (d >= 0.0f && d <= 1.0f, "default in range: " + prm->getName (64));
            // text round trip (what FL shows when you hover / type a value)
            const auto text = prm->getText (prm->getValue(), 64);
            check (text.isNotEmpty(), "has display text: " + prm->getName (64));
        }
        check (TarShapes::numShapes == 29, "29 shapes");
        check (TarPresets::numPresets == 130, "130 presets");
    }

    // ------------------------------------------------------------------
    void testRatesAndBlocks()
    {
        section ("Sample rates, block sizes, mono and stereo");
        juce::Random rng (1);
        for (int channels : { 2, 1 })
            for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
                for (int block : { 1, 17, 64, 512, 3000, 8192 })
                {
                    if (block == 1 && sr > 48000.0) continue;   // slow; covered at the lower rates
                    auto p = makeProcessor (channels, sr, 512);   // host announces 512, then may send other sizes
                    setParam (p->apvts, "mix", 1.0f);
                    const auto s = run (*p, channels, sr, block, 1.5, 0.5, rng);
                    const juce::String tag = juce::String (channels) + "ch " + juce::String (sr) + " Hz block " + juce::String (block);
                    check (s.finite, "finite output, " + tag);
                    check (s.peak <= 1.0001f, "bounded output (peak " + juce::String (s.peak) + "), " + tag);
                    check (s.rms() > 1.0e-3, "reverb is audible (rms " + juce::String (s.rms()) + "), " + tag);
                    p->releaseResources();
                }
    }

    // ------------------------------------------------------------------
    void testEqOnMono()
    {
        section ("Reverb EQ works on mono and stereo inserts");
        for (int channels : { 2, 1 })
        {
            double level[2] {};
            for (int pass = 0; pass < 2; ++pass)
            {
                juce::Random rng (9);
                auto p = makeProcessor (channels, 48000.0, 512);
                setParam (p->apvts, "mix", 1.0f);
                for (int b = 0; b < TarEq::numBands; ++b)
                    setParam (p->apvts, TarEq::paramId (b, "gain"), pass == 0 ? 0.0f : -18.0f);
                level[pass] = run (*p, channels, 48000.0, 512, 2.0, 1.0, rng).rms();
            }
            const double ratio = level[1] / juce::jmax (1.0e-9, level[0]);
            std::cout << "  " << channels << " ch: every band at -18 dB leaves " << ratio * 100.0 << " % of the level" << std::endl;
            check (ratio < 0.3, "EQ cut is heard, " + juce::String (channels) + " ch");
        }
    }

    // ------------------------------------------------------------------
    void testPresets()
    {
        section ("All 130 presets");
        juce::Random rng (2);
        auto p = makeProcessor (2, 48000.0, 512);
        int quiet = 0;
        for (int i = 0; i < TarPresets::numPresets; ++i)
        {
            TarPresets::apply (p->apvts, i);
            check ((int) p->apvts.state.getProperty ("presetIndex", -1) == i, "preset index stored " + juce::String (i));
            setParam (p->apvts, "mix", 1.0f);   // listen to the reverb only
            const auto s = run (*p, 2, 48000.0, 512, 2.0, 0.5, rng);
            const auto name = TarPresets::nameOf (i);
            check (name.isNotEmpty(), "preset has a name");
            check (s.finite, "finite output, preset " + name);
            check (s.peak <= 1.0001f, "bounded output, preset " + name);
            if (s.rms() < 1.0e-3) { ++quiet; std::cout << "  note: preset " << name << " is very quiet (rms " << s.rms() << ")" << std::endl; }
        }
        check (quiet == 0, "every preset produces reverb");
    }

    // ------------------------------------------------------------------
    void testWorstCase()
    {
        section ("Worst case: all six reverbs, max size/decay/shimmer, Hold, every shape");
        juce::Random rng (3);
        auto p = makeProcessor (2, 48000.0, 256);
        auto& s = p->apvts;
        for (auto* pre : prefixes)
        {
            const juce::String x (pre);
            setParam (s, x + "_on", 1.0f);
            setParam (s, x + "_size", 1.0f);
            setParam (s, x + "_decay", 20.0f);
            setParam (s, x + "_shimmer", 1.0f);
            setParam (s, x + "_modulation", 1.0f);
            setParam (s, x + "_raum", 1.0f);
            setParam (s, x + "_damping", 0.0f);
            setParam (s, x + "_mud", 1.0f);
            setParam (s, x + "_level", 1.0f);
            setParam (s, x + "_highcut", 20000.0f);
            setParam (s, x + "_lowcut", 20.0f);
        }
        setParam (s, "mix", 1.0f);
        for (int b = 0; b < TarEq::numBands; ++b) setParam (s, TarEq::paramId (b, "gain"), 18.0f);

        auto st = run (*p, 2, 48000.0, 256, 20.0, 20.0, rng);
        check (st.finite && st.peak <= 1.0001f, "20 s of noise into everything at max");

        for (auto* pre : prefixes) setParam (s, juce::String (pre) + "_hold", 1.0f);
        st = run (*p, 2, 48000.0, 256, 30.0, 5.0, rng);
        check (st.finite && st.peak <= 1.0001f, "30 s with Hold on every reverb");
        check (st.rms() > 1.0e-3, "Hold keeps the tail ringing");

        for (auto* pre : prefixes) setParam (s, juce::String (pre) + "_hold", 0.0f);
        for (int shape = 0; shape < TarShapes::numShapes; ++shape)
        {
            for (auto* pre : prefixes) setParam (s, juce::String (pre) + "_shape", (float) shape);
            st = run (*p, 2, 48000.0, 256, 1.0, 0.5, rng);
            check (st.finite && st.peak <= 1.0001f, "shape " + juce::String (TarShapes::shapes[shape].name));
        }

        setParam (s, "blend", 1.0f);
        for (float bx : { 0.0f, 0.5f, 1.0f })
            for (float by : { 0.0f, 0.25f, 0.5f, 1.0f })
            {
                setParam (s, "blend_x", bx);
                setParam (s, "blend_y", by);
                st = run (*p, 2, 48000.0, 256, 0.5, 0.5, rng);
                check (st.finite && st.peak <= 1.0001f, "blend pad at " + juce::String (bx) + "," + juce::String (by));
            }
    }

    // ------------------------------------------------------------------
    void testAutomationFuzz()
    {
        section ("Automation fuzz: every parameter randomised while audio runs");
        juce::Random rng (4);
        for (int channels : { 2, 1 })
        {
            auto p = makeProcessor (channels, 44100.0, 1024);
            const auto& params = p->getParameters();
            juce::AudioBuffer<float> buf (channels, 4096);
            juce::MidiBuffer midi;
            Stats st;
            for (int blk = 0; blk < 3000; ++blk)
            {
                const int changes = rng.nextInt (6);
                for (int k = 0; k < changes; ++k)
                    params[rng.nextInt (params.size())]->setValueNotifyingHost (rng.nextFloat());
                if (blk % 400 == 0)   // occasionally a full preset jump
                    TarPresets::apply (p->apvts, rng.nextInt (TarPresets::numPresets));
                const int n = 1 + rng.nextInt (4096);
                buf.setSize (channels, n, false, false, true);
                for (int c = 0; c < channels; ++c)
                    for (int i = 0; i < n; ++i)
                        buf.setSample (c, i, (rng.nextFloat() * 2.0f - 1.0f) * 0.7f);
                p->processBlock (buf, midi);
                st.add (buf, n);
            }
            check (st.finite, "finite under random automation, " + juce::String (channels) + " ch");
            check (st.peak <= 1.0001f + 0.7f, "bounded under random automation, " + juce::String (channels) + " ch");
        }
    }

    // ------------------------------------------------------------------
    void testSilenceAndCpu()
    {
        section ("Silence in, silence out; tail dies away; CPU");
        juce::Random rng (5);
        auto p = makeProcessor (2, 48000.0, 512);
        setParam (p->apvts, "mix", 1.0f);
        auto st = run (*p, 2, 48000.0, 512, 5.0, 0.0, rng);
        check (st.peak <= 0.0f, "pure silence in gives pure silence out (peak " + juce::String (st.peak) + ")");

        // default Angelic: 8 s decay. After a short burst, 40 s later the tail must be gone.
        run (*p, 2, 48000.0, 512, 0.5, 0.5, rng);
        run (*p, 2, 48000.0, 512, 40.0, 0.0, rng);
        st = run (*p, 2, 48000.0, 512, 1.0, 0.0, rng);
        check (st.peak < 1.0e-4f, "tail decays (peak after 40 s: " + juce::String (st.peak) + ")");

        // CPU: all six reverbs + EQ at 48 kHz
        for (auto* pre : prefixes) setParam (p->apvts, juce::String (pre) + "_on", 1.0f);
        setParam (p->apvts, "eq2_gain", 6.0f);
        const auto t0 = std::chrono::steady_clock::now();
        run (*p, 2, 48000.0, 512, 10.0, 10.0, rng);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::cout << "  10 s of audio, all six reverbs on: " << secs << " s to compute (" << 10.0 / secs << "x real time)" << std::endl;
        check (secs < 10.0, "runs faster than real time with every reverb on");
    }

    // ------------------------------------------------------------------
    void testState()
    {
        section ("Save and recall (what FL does with projects and presets)");
        juce::Random rng (6);
        SimpleVerbProcessor a;
        for (auto* prm : a.getParameters())
            prm->setValueNotifyingHost (rng.nextFloat());
        TarPresets::apply (a.apvts, 42);
        a.getParameters()[3]->setValueNotifyingHost (0.123f);

        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        check (mb.getSize() > 0, "state is saved");

        SimpleVerbProcessor b;
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        int diffs = 0;
        for (int i = 0; i < a.getParameters().size(); ++i)
            if (! sameSetting (*a.getParameters()[i], *b.getParameters()[i]))
            {
                ++diffs;
                auto* pa = a.getParameters()[i];
                std::cout << "  differs: " << pa->getName (64) << "  saved " << pa->getValue() << " (" << pa->getText (pa->getValue(), 64)
                          << ")  restored " << b.getParameters()[i]->getValue() << std::endl;
            }
        check (diffs == 0, "every parameter restored (" + juce::String (diffs) + " differ)");
        check ((int) b.apvts.state.getProperty ("presetIndex", -1) == 42, "preset choice restored");

        // garbage must not crash
        const char junk[] = "not a valid state";
        b.setStateInformation (junk, (int) sizeof (junk));
        b.setStateInformation (nullptr, 0);
        check (true, "invalid state ignored");
    }

    // ------------------------------------------------------------------
    void testEditor (const juce::File& snapshot)
    {
        section ("Editor");
        auto p = makeProcessor (2, 48000.0, 512);
        for (int round = 0; round < 3; ++round)
        {
            std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
            check (ed != nullptr, "editor created");
            check (ed->getWidth() == 1160 && ed->getHeight() == 620, "editor size 1160 x 620");
            // presets while the window is open (the editor's attachments must follow)
            TarPresets::apply (p->apvts, 80 + round);
            juce::Random rng (7);
            run (*p, 2, 48000.0, 512, 1.0, 0.5, rng);
            for (int i = 0; i < 5; ++i)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (40);
            auto img = ed->createComponentSnapshot (ed->getLocalBounds());
            check (img.isValid(), "editor paints");
            if (round == 2 && snapshot != juce::File())
            {
                snapshot.deleteFile();
                juce::FileOutputStream out (snapshot);
                juce::PNGImageFormat().writeImageToStream (img, out);
                std::cout << "  snapshot: " << snapshot.getFullPathName() << std::endl;
            }
        }
    }

    // ------------------------------------------------------------------
    void testHostedVst3 (const juce::File& file)
    {
        section ("Hosted VST3: " + file.getFullPathName());
        juce::VST3PluginFormat format;
        juce::OwnedArray<juce::PluginDescription> types;
        format.findAllTypesForFile (types, file.getFullPathName());
        check (types.size() == 1, "VST3 scan finds exactly one plugin");
        if (types.isEmpty()) return;

        const auto& d = *types[0];
        std::cout << "  name: " << d.name << "  maker: " << d.manufacturerName << "  category: " << d.category
                  << "  version: " << d.version << "  instrument: " << (d.isInstrument ? "yes" : "no")
                  << "  ins/outs: " << d.numInputChannels << "/" << d.numOutputChannels << std::endl;
        check (! d.isInstrument, "registered as an effect");
        check (d.name == "TAR PIT", "plugin name is TAR PIT");
        check (d.manufacturerName == "V/O/I/D", "company name is V/O/I/D");
        check (d.category.containsIgnoreCase ("Reverb"), "category contains Reverb");

        juce::String error;
        auto inst = format.createInstanceFromDescription (d, 48000.0, 512, error);
        check (inst != nullptr, "instance created " + error);
        if (inst == nullptr) return;

        std::cout << "  " << inst->getParameters().size() << " parameters visible to the host" << std::endl;
        check (inst->getParameters().size() >= numEngines * 16 + 1 + 3 + 1 + TarEq::numBands * 3, "host sees all parameters");
        check (inst->getTailLengthSeconds() > 1.0, "reports a reverb tail");

        juce::Random rng (8);
        for (double sr : { 44100.0, 48000.0, 96000.0 })
        {
            inst->setRateAndBufferSizeDetails (sr, 512);
            inst->prepareToPlay (sr, 512);
            auto st = run (*inst, 2, sr, 512, 2.0, 0.5, rng, [&] (int blk)
            {
                if (blk % 7 == 0)   // automation through the host
                    inst->getParameters()[rng.nextInt (inst->getParameters().size())]->setValueNotifyingHost (rng.nextFloat());
            });
            check (st.finite && st.peak <= 1.7f, "hosted processing at " + juce::String (sr) + " Hz");
            // smaller blocks than announced (FL does this around loop points)
            st = run (*inst, 2, sr, 100, 0.5, 0.5, rng);
            check (st.finite, "hosted processing with odd block sizes");
            inst->releaseResources();
        }

        juce::MemoryBlock mb;
        inst->getStateInformation (mb);
        check (mb.getSize() > 0, "hosted state saved");
        auto inst2 = format.createInstanceFromDescription (d, 48000.0, 512, error);
        if (inst2 != nullptr)
        {
            inst2->setStateInformation (mb.getData(), (int) mb.getSize());
            int diffs = 0;
            for (int i = 0; i < juce::jmin (inst->getParameters().size(), inst2->getParameters().size()); ++i)
                if (! sameSetting (*inst->getParameters()[i], *inst2->getParameters()[i]))
                {
                    if (++diffs <= 8)
                        std::cout << "  differs: " << inst->getParameters()[i]->getName (64) << "  saved " << inst->getParameters()[i]->getValue()
                                  << "  restored " << inst2->getParameters()[i]->getValue() << std::endl;
                }
            check (diffs == 0, "hosted state restored (" + juce::String (diffs) + " differ)");
        }

        // mono insert
        juce::AudioProcessor::BusesLayout mono;
        mono.inputBuses.add (juce::AudioChannelSet::mono());
        mono.outputBuses.add (juce::AudioChannelSet::mono());
        if (inst->setBusesLayout (mono))
        {
            inst->prepareToPlay (48000.0, 512);
            auto st = run (*inst, 1, 48000.0, 512, 1.0, 0.5, rng);
            check (st.finite, "hosted mono processing");
            inst->releaseResources();
        }

        {
            std::unique_ptr<juce::AudioProcessorEditor> ed (inst->createEditorIfNeeded());
            check (ed != nullptr, "hosted editor opens");
            if (ed != nullptr)
            {
                std::cout << "  hosted editor size " << ed->getWidth() << " x " << ed->getHeight() << std::endl;
                juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
            }
        }
        inst.reset();
        inst2.reset();
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;

    // TARPIT_QUICK=1 skips the long audio tests (handy while working on state or the editor)
    const bool quick = juce::SystemStats::getEnvironmentVariable ("TARPIT_QUICK", {}).isNotEmpty();

    testParameters();
    if (! quick)
    {
        testRatesAndBlocks();
        testEqOnMono();
        testPresets();
        testWorstCase();
        testAutomationFuzz();
        testSilenceAndCpu();
    }
    testState();
    testEditor (argc > 2 ? juce::File (argv[2]) : juce::File());
    if (argc > 1)
        testHostedVst3 (juce::File (argv[1]));

    std::cout << "\n" << checks << " checks, " << failures << " failed" << std::endl;
    return failures == 0 ? 0 : 1;
}
