#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Shapes.h"

namespace
{
    // Freeverb delay lengths (tuned for 44.1 kHz), scaled to the host sample rate
    const int combTuning[8]    = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    const int allpassTuning[4] = { 556, 441, 341, 225 };
    const int stereoSpread     = 23;

    constexpr float inputGain     = 0.015f;
    constexpr float wetScale      = 3.0f;
    constexpr float maxPreDelayMs = 250.0f;
    constexpr float sizeMin       = 0.4f;     // size knob 0..1 -> delay scale 0.4x .. 1.6x
    constexpr float sizeSpan      = 1.2f;
    constexpr float combModMaxMs  = 2.5f;
    constexpr float apModMaxMs    = 1.0f;

    // Raum: six early reflections per side, alternating polarity (times come from the Geometry)
    const float erGains[6]  = { 0.8f, -0.65f, 0.55f, -0.45f, 0.35f, -0.28f };

    // Geometry: every room shape (comb spacing + early reflections) lives in Shapes.h; Size scales it.
    constexpr float maxShapeFac = TarShapes::maxCombFactor;

    // The six reverbs and their starting characters (the parameter defaults)
    struct EngineDefaults
    {
        const char* prefix; const char* name;
        float size, decay, shimmer, mod, dark, mud, raum, pre, damp, lowcut, highcut, width, level;
        bool on;
        int shape;
    };
    const EngineDefaults engineDefaults[numEngines] =
    {
        // bright, airy, shimmering, long
        { "a", "Angelic", 0.65f, 8.0f,  0.6f, 0.45f, 0.0f,  0.0f,  0.15f, 30.0f, 0.15f, 120.0f, 16000.0f, 1.0f, 0.8f, true,  2 },   // Dome
        // dark, soft, muddy, heavily modulated
        { "h", "Hazy",    0.45f, 5.0f,  0.1f, 0.7f,  0.55f, 0.5f,  0.2f,  10.0f, 0.6f,  40.0f,  6000.0f,  0.8f, 0.8f, false, 0 },   // Box
        // huge, diffuse, slow
        { "c", "Cloudy",  0.95f, 12.0f, 0.2f, 0.35f, 0.3f,  0.25f, 0.05f, 60.0f, 0.4f,  80.0f,  9000.0f,  1.0f, 0.8f, false, 1 },   // Hall
        // monumental stone: strong early reflections, long distances, a still tail
        { "w", "Wonders", 0.85f, 9.0f,  0.15f, 0.2f, 0.2f,  0.15f, 0.5f,  40.0f, 0.3f,  60.0f,  12000.0f, 1.0f, 0.8f, false, 2 },   // Dome
        // the deepest point of the ocean: vast, crushing, almost no highs, a slow undertow
        { "d", "Deep Ocean", 1.0f, 16.0f, 0.0f, 0.25f, 0.85f, 0.65f, 0.1f, 80.0f, 0.6f, 25.0f, 2800.0f, 1.0f, 0.8f, false, 3 },  // Tunnel
        // melancholic night of January: cold and clear, a slight waver, sparse snowy reflections
        { "m", "M/N/O/J", 0.7f, 8.0f,  0.12f, 0.4f, 0.45f, 0.12f, 0.35f, 50.0f, 0.35f, 130.0f, 7500.0f, 1.0f, 0.8f, false, 10 }  // Sphere
    };
}

// =====================================================================
//  ReverbEngine
// =====================================================================

void ReverbEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    const float rateScale = (float) (sr / 44100.0);
    const float combMod = combModMaxMs * 0.001f * (float) sr;
    const float apMod   = apModMaxMs * 0.001f * (float) sr;

    for (int i = 0; i < numCombs; ++i)
    {
        combBaseL[(size_t) i] = (float) combTuning[i] * rateScale;
        combBaseR[(size_t) i] = (float) (combTuning[i] + stereoSpread) * rateScale;
        const int maxLen = (int) (combBaseR[(size_t) i] * (sizeMin + sizeSpan) * maxShapeFac + combMod + 8.0f);
        combL[(size_t) i].init (maxLen);
        combR[(size_t) i].init (maxLen);
    }
    for (int i = 0; i < numAllpasses; ++i)
    {
        apBaseL[(size_t) i] = (float) allpassTuning[i] * rateScale;
        apBaseR[(size_t) i] = (float) (allpassTuning[i] + stereoSpread) * rateScale;
        const int maxLen = (int) (apBaseR[(size_t) i] + apMod + 8.0f);
        apL[(size_t) i].init (maxLen);
        apR[(size_t) i].init (maxLen);
    }

    const int maxPre = (int) (sr * maxPreDelayMs * 0.001) + 8;
    preL.init (maxPre);
    preR.init (maxPre);
    erL.init ((int) (sr * 0.12) + 16);
    erR.init ((int) (sr * 0.12) + 16);
    shapeK = 1.0f - std::exp (-1.0f / (0.08f * (float) sr));   // shapes glide in two eased stages, ~160 ms in all
    ctrlK  = 1.0f - std::exp (-1.0f / (0.02f * (float) sr));   // tone and level controls glide over ~20 ms
    glidePrimed = false;

    shiftL.init (sr);
    shiftR.init (sr);
    lastShL = lastShR = 0.0f;
    hpL = hpR = lpL = lpR = mudL = mudR = OnePole();

    // Each delay unit gets its own slow LFO at a different rate/phase
    for (int k = 0; k < numLfos; ++k)
    {
        const float rate = 0.23f + 0.071f * (float) k;          // 0.23 .. 1.0 Hz
        const float w = juce::MathConstants<float>::twoPi * rate / (float) sr;
        const float phase = juce::MathConstants<float>::twoPi * 0.618f * (float) k;
        auto& L = lfo[(size_t) k];
        L.cd = std::cos (w);
        L.sd = std::sin (w);
        L.s = std::sin (phase);
        L.c = std::cos (phase);
    }

    sizeE.setTime (sr, 0.08);
    modE.setTime (sr, 0.08);
    preE.setTime (sr, 0.15);   // a slower glide keeps big Pre-Delay moves from warbling
    holdSmooth.reset (sr, 0.15);
    levelSmooth.reset (sr, 0.05);
    primed = false;
    idle = false;
}

void ReverbEngine::clearState()
{
    for (auto& c : combL) c.clear();
    for (auto& c : combR) c.clear();
    for (auto& a : apL) a.clear();
    for (auto& a : apR) a.clear();
    preL.clear(); preR.clear(); erL.clear(); erR.clear();
    shiftL.clear(); shiftR.clear();
    lastShL = lastShR = 0.0f;
    hpL = hpR = lpL = lpR = mudL = mudR = OnePole();
    glidePrimed = false;   // restart from silence at the new settings
}

void ReverbEngine::process (const float* inLp, const float* inRp, float* wetL, float* wetR, int n, const EngineParams& p)
{
    const float srf = (float) sr;
    const float targetLevel = p.on ? p.level : 0.0f;

    if (! primed)
    {
        sizeE.snap (sizeMin + p.size * sizeSpan);
        modE.snap (p.modulation);
        preE.snap (juce::jmax (1.0f, p.predelayMs * 0.001f * srf));
        holdSmooth.setCurrentAndTargetValue (p.hold ? 1.0f : 0.0f);
        levelSmooth.setCurrentAndTargetValue (targetLevel);
        const auto& s0 = TarShapes::shapes[juce::jlimit (0, TarShapes::numShapes - 1, p.shape)];
        for (int c = 0; c < numCombs; ++c) combFac[(size_t) c] = combFacA[(size_t) c] = s0.combFac[c];
        for (int t = 0; t < 6; ++t) { erTime[(size_t) t] = erTimeA[(size_t) t] = s0.erL[t]; erTime[(size_t) (6 + t)] = erTimeA[(size_t) (6 + t)] = s0.erR[t]; }
        primed = true;
    }

    levelSmooth.setTargetValue (targetLevel);

    // Switched off and faded out: skip all work (state is wiped once so it restarts clean)
    if (targetLevel <= 0.0f && ! levelSmooth.isSmoothing() && levelSmooth.getCurrentValue() < 1.0e-4f)
    {
        if (! idle)
        {
            clearState();
            idle = true;
        }
        return;
    }
    idle = false;

    const float sizeTarget = sizeMin + p.size * sizeSpan;
    const float modTarget  = p.modulation;
    const float preTarget  = juce::jmax (1.0f, p.predelayMs * 0.001f * srf);
    holdSmooth.setTargetValue (p.hold ? 1.0f : 0.0f);

    const auto& shape = TarShapes::shapes[juce::jlimit (0, TarShapes::numShapes - 1, p.shape)];
    // In-loop damping: highs fade faster than lows. Kept moderate so the Decay time stays accurate;
    // Darkness mostly works on the wet tone after the tank (highCutEff below).
    target.damp = juce::jlimit (0.0f, 0.8f, p.damping * 0.7f + p.darkness * 0.2f);
    const float combDepthMax = combModMaxMs * 0.001f * srf;
    const float apDepthMax   = apModMaxMs * 0.001f * srf;
    const float twoPiOverSr  = juce::MathConstants<float>::twoPi / srf;
    target.hpA = 1.0f - std::exp (-twoPiOverSr * p.lowCut);
    const float highCutEff = juce::jmax (200.0f, p.highCut * std::pow (0.04f, p.darkness));   // Darkness: up to 25x lower
    target.lpA = 1.0f - std::exp (-twoPiOverSr * highCutEff);
    const float mudA = 1.0f - std::exp (-twoPiOverSr * 300.0f);
    target.wet1 = 0.5f + p.width * 0.5f;
    target.wet2 = (1.0f - p.width) * 0.5f;

    // Per-comb feedback so every comb reaches -60 dB after "decay" seconds, whatever the size
    float g[numCombs];
    {
        const float s0 = sizeTarget;
        for (int c = 0; c < numCombs; ++c)
        {
            const float d = combBaseL[(size_t) c] * s0 * shape.combFac[c];   // keeps Decay accurate for every shape
            g[c] = juce::jlimit (0.0f, 0.995f, std::pow (10.0f, -3.0f * d / (p.decay * srf)));
        }
    }

    // Shimmer feedback is scaled with the tank's own gain so it can never run away
    float gMean = 0.0f;
    for (int c = 0; c < numCombs; ++c)
        gMean += g[c];
    gMean /= (float) numCombs;
    const float shimGain = p.shimmer * 0.12f * std::sqrt (juce::jmax (0.0f, 1.0f - gMean * gMean));
    target.raum = p.raum * 0.3f * shape.erGain;
    target.mud  = p.mud;

    if (! glidePrimed)   // first block (or restart): start exactly at the targets
    {
        now = target;
        for (int c = 0; c < numCombs; ++c) gNow[(size_t) c] = g[c];
        glidePrimed = true;
    }

    // keep the quadrature oscillators from drifting
    for (auto& L : lfo)
    {
        const float norm = 1.0f / std::sqrt (L.s * L.s + L.c * L.c);
        L.s *= norm;
        L.c *= norm;
    }

    for (int i = 0; i < n; ++i)
    {
        for (auto& L : lfo)
        {
            const float ns = L.s * L.cd + L.c * L.sd;
            const float nc = L.c * L.cd - L.s * L.sd;
            L.s = ns;
            L.c = nc;
        }

        const float scale = sizeE.next (sizeTarget);
        const float m     = modE.next (modTarget);
        const float preD  = preE.next (preTarget);
        const float h     = holdSmooth.getNextValue();    // 0 = normal, 1 = frozen
        const float lv    = levelSmooth.getNextValue();
        const float modC  = m * combDepthMax;
        const float modA  = m * apDepthMax;

        // Geometry glides toward the chosen shape so switching never clicks
        for (int c = 0; c < numCombs; ++c)
        {
            combFacA[(size_t) c] += (shape.combFac[c] - combFacA[(size_t) c]) * shapeK;
            combFac[(size_t) c]  += (combFacA[(size_t) c] - combFac[(size_t) c]) * shapeK;
            gNow[(size_t) c]    += (g[c] - gNow[(size_t) c]) * shapeK;   // feedback follows the same glide
        }
        now.damp += (target.damp - now.damp) * ctrlK;
        now.raum += (target.raum - now.raum) * ctrlK;
        now.mud  += (target.mud  - now.mud)  * ctrlK;
        now.wet1 += (target.wet1 - now.wet1) * ctrlK;
        now.wet2 += (target.wet2 - now.wet2) * ctrlK;
        now.hpA  += (target.hpA  - now.hpA)  * ctrlK;
        now.lpA  += (target.lpA  - now.lpA)  * ctrlK;
        const float damp = now.damp;
        for (int t = 0; t < 6; ++t)
        {
            erTimeA[(size_t) t]       += (shape.erL[t] - erTimeA[(size_t) t]) * shapeK;
            erTimeA[(size_t) (6 + t)] += (shape.erR[t] - erTimeA[(size_t) (6 + t)]) * shapeK;
            erTime[(size_t) t]        += (erTimeA[(size_t) t] - erTime[(size_t) t]) * shapeK;
            erTime[(size_t) (6 + t)]  += (erTimeA[(size_t) (6 + t)] - erTime[(size_t) (6 + t)]) * shapeK;
        }

        const float inL = inLp[i];
        const float inR = inRp[i];

        // pre-delay
        float pL = preL.read (preD);  preL.write (inL);
        float pR = preR.read (preD);  preR.write (inR);

        // low cut on the signal entering the tank
        pL -= hpL.lp (pL, now.hpA);
        pR -= hpR.lp (pR, now.hpA);

        // Raum: early reflections (they stretch with Size and mute while Hold is on)
        erL.write (pL);
        erR.write (pR);
        float eL = 0.0f, eR = 0.0f;
        for (int t = 0; t < 6; ++t)
        {
            eL += erGains[t] * erL.read (erTime[(size_t) t] * 0.001f * srf * scale);
            eR += erGains[t] * erR.read (erTime[(size_t) (6 + t)] * 0.001f * srf * scale);
        }
        eL *= now.raum * (1.0f - h);
        eR *= now.raum * (1.0f - h);

        // shimmer: +1 octave copy of the tank output, soft-clipped, fed back into the tank
        const float inj = (lastShL + lastShR) * shimGain;
        const float shimInject = inj / (1.0f + std::abs (inj));

        const float feed = (pL + pR + shimInject) * inputGain * (1.0f - h);

        float outL = 0.0f, outR = 0.0f;
        for (int c = 0; c < numCombs; ++c)
        {
            const float baseL = combBaseL[(size_t) c] * scale * combFac[(size_t) c];
            const float baseR = combBaseR[(size_t) c] * scale * combFac[(size_t) c];
            const auto& l = lfo[(size_t) c];
            const float gc = gNow[(size_t) c] + (0.99995f - gNow[(size_t) c]) * h;   // Hold pushes feedback to ~unity
            outL += combL[(size_t) c].process (feed, baseL + modC * l.s, gc, damp);
            outR += combR[(size_t) c].process (feed, baseR + modC * l.c, gc, damp);
        }
        for (int a = 0; a < numAllpasses; ++a)
        {
            const auto& l = lfo[(size_t) (numCombs + a)];
            outL = apL[(size_t) a].process (outL, apBaseL[(size_t) a] + modA * l.s);
            outR = apR[(size_t) a].process (outR, apBaseR[(size_t) a] + modA * l.c);
        }

        const float rawL = outL * wetScale;
        const float rawR = outR * wetScale;

        lastShL = shiftL.process (rawL);
        lastShR = shiftR.process (rawR);

        // high cut on the wet signal
        float wL = lpL.lp (rawL + eL, now.lpA);
        float wR = lpR.lp (rawR + eR, now.lpA);

        // Mud: boost the low-mids (~300 Hz and below), then trim level to compensate
        const float mudNorm = 1.0f / (1.0f + now.mud * 0.6f);
        wL = (wL + now.mud * 2.0f * mudL.lp (wL, mudA)) * mudNorm;
        wR = (wR + now.mud * 2.0f * mudR.lp (wR, mudA)) * mudNorm;

        // stereo width, soft-limit, per-reverb level
        wetL[i] += std::tanh (wL * now.wet1 + wR * now.wet2) * lv;
        wetR[i] += std::tanh (wR * now.wet1 + wL * now.wet2) * lv;
    }
}

// =====================================================================
//  Processor
// =====================================================================

SimpleVerbProcessor::SimpleVerbProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (size_t e = 0; e < (size_t) numEngines; ++e)
    {
        auto get = [this, e] (const char* key)
        {
            return apvts.getRawParameterValue (juce::String (engineDefaults[e].prefix) + "_" + key);
        };
        ptrs[e] = { get ("size"), get ("decay"), get ("shimmer"), get ("modulation"), get ("darkness"),
                    get ("mud"), get ("raum"), get ("predelay"), get ("damping"), get ("lowcut"),
                    get ("highcut"), get ("width"), get ("level"), get ("on"), get ("hold"), get ("shape") };
    }
    mixPtr = apvts.getRawParameterValue ("mix");
    blendPtr = apvts.getRawParameterValue ("blend");
    blendXPtr = apvts.getRawParameterValue ("blend_x");
    blendYPtr = apvts.getRawParameterValue ("blend_y");

    eqOnPtr = apvts.getRawParameterValue ("eq_on");
    for (int b = 0; b < TarEq::numBands; ++b)
    {
        eqFreqPtr[(size_t) b] = apvts.getRawParameterValue (TarEq::paramId (b, "freq"));
        eqGainPtr[(size_t) b] = apvts.getRawParameterValue (TarEq::paramId (b, "gain"));
        eqQPtr[(size_t) b]    = apvts.getRawParameterValue (TarEq::paramId (b, "q"));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout SimpleVerbProcessor::createLayout()
{
    using P = juce::AudioParameterFloat;
    using R = juce::NormalisableRange<float>;

    auto pct = []
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
            .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });
    };
    auto unit = [] (const juce::String& u, int decimals)
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([u, decimals] (float v, int) { return juce::String (v, decimals) + " " + u; })
            .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
    };

    juce::AudioProcessorValueTreeState::ParameterLayout l;

    juce::StringArray shapeNames;
    for (const auto& sh : TarShapes::shapes)
        shapeNames.add (sh.name);

    for (const auto& pr : engineDefaults)
    {
        auto id = [&pr] (const char* key) { return juce::ParameterID { juce::String (pr.prefix) + "_" + key, 1 }; };
        auto nm = [&pr] (const char* key) { return juce::String (pr.name) + " " + key; };

        l.add (std::make_unique<P> (id ("size"),       nm ("Size"),       R (0.0f, 1.0f, 0.001f), pr.size, pct()));
        l.add (std::make_unique<P> (id ("decay"),      nm ("Decay"),      R (0.2f, 20.0f, 0.01f, 0.4f), pr.decay, unit ("s", 2)));
        l.add (std::make_unique<P> (id ("shimmer"),    nm ("Shimmer"),    R (0.0f, 1.0f, 0.001f), pr.shimmer, pct()));
        l.add (std::make_unique<P> (id ("modulation"), nm ("Modulation"), R (0.0f, 1.0f, 0.001f), pr.mod, pct()));
        l.add (std::make_unique<P> (id ("darkness"),   nm ("Darkness"),   R (0.0f, 1.0f, 0.001f), pr.dark, pct()));
        l.add (std::make_unique<P> (id ("mud"),        nm ("Mud"),        R (0.0f, 1.0f, 0.001f), pr.mud, pct()));
        l.add (std::make_unique<P> (id ("raum"),       nm ("Raum"),       R (0.0f, 1.0f, 0.001f), pr.raum, pct()));
        l.add (std::make_unique<P> (id ("predelay"),   nm ("Pre-Delay"),  R (0.0f, maxPreDelayMs, 0.1f), pr.pre, unit ("ms", 1)));
        l.add (std::make_unique<P> (id ("damping"),    nm ("Damping"),    R (0.0f, 1.0f, 0.001f), pr.damp, pct()));
        l.add (std::make_unique<P> (id ("lowcut"),     nm ("Low Cut"),    R (20.0f, 1000.0f, 1.0f, 0.4f), pr.lowcut, unit ("Hz", 0)));
        l.add (std::make_unique<P> (id ("highcut"),    nm ("High Cut"),   R (1000.0f, 20000.0f, 1.0f, 0.4f), pr.highcut, unit ("Hz", 0)));
        l.add (std::make_unique<P> (id ("width"),      nm ("Width"),      R (0.0f, 1.0f, 0.001f), pr.width, pct()));
        l.add (std::make_unique<P> (id ("level"),      nm ("Level"),      R (0.0f, 1.0f, 0.001f), pr.level, pct()));
        l.add (std::make_unique<juce::AudioParameterBool> (id ("on"),   nm ("On"),   pr.on));
        l.add (std::make_unique<juce::AudioParameterBool> (id ("hold"), nm ("Hold"), false));
        l.add (std::make_unique<juce::AudioParameterChoice> (id ("shape"), nm ("Geometry"), shapeNames, pr.shape));
    }

    l.add (std::make_unique<P> (juce::ParameterID { "mix", 1 }, "Mix", R (0.0f, 1.0f, 0.001f), 0.4f, pct()));

    // Blend: a point on the pad; the six reverbs sit on the corners of a hexagon (see blendWeights)
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "blend", 1 }, "Blend", false));
    l.add (std::make_unique<P> (juce::ParameterID { "blend_x", 1 }, "Blend X", R (0.0f, 1.0f, 0.001f), 0.5f));
    l.add (std::make_unique<P> (juce::ParameterID { "blend_y", 1 }, "Blend Y", R (0.0f, 1.0f, 0.001f), 0.5f));

    // reverb EQ: on/off and five bands (frequency, gain, Q); all bands start flat
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "eq_on", 1 }, "EQ On", true));
    for (int b = 0; b < TarEq::numBands; ++b)
    {
        const juce::String name = "EQ " + juce::String (b + 1) + " ";
        auto freqRange = R (TarEq::minFreq, TarEq::maxFreq, 0.1f);
        freqRange.setSkewForCentre (632.0f);   // even spacing on a log scale (sqrt of 20 x 20000)
        l.add (std::make_unique<P> (juce::ParameterID { TarEq::paramId (b, "freq"), 1 }, name + "Freq", freqRange, TarEq::defaultFreq[b],
                                    juce::AudioParameterFloatAttributes().withLabel ("Hz")
                                        .withStringFromValueFunction ([] (float v, int) { return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; })));
        l.add (std::make_unique<P> (juce::ParameterID { TarEq::paramId (b, "gain"), 1 }, name + "Gain",
                                    R (-TarEq::maxGainDb, TarEq::maxGainDb, 0.01f), 0.0f,
                                    juce::AudioParameterFloatAttributes().withLabel ("dB")
                                        .withStringFromValueFunction ([] (float v, int) { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; })));
        auto qRange = R (TarEq::minQ, TarEq::maxQ, 0.001f);
        qRange.setSkewForCentre (1.0f);
        l.add (std::make_unique<P> (juce::ParameterID { TarEq::paramId (b, "q"), 1 }, name + "Q", qRange, TarEq::defaultQ[b],
                                    juce::AudioParameterFloatAttributes()
                                        .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2); })));
    }
    return l;
}

bool SimpleVerbProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void SimpleVerbProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (auto& e : engines)
        e.prepare (sampleRate);

    // scratch buffers are sized once here; processBlock works in chunks of this size,
    // so a host block bigger than announced never allocates memory on the audio thread
    wetL.assign ((size_t) juce::jmax (samplesPerBlock, 2048), 0.0f);
    wetR.assign ((size_t) juce::jmax (samplesPerBlock, 2048), 0.0f);

    mixSmooth.reset (sampleRate, 0.03);
    mixSmooth.setCurrentAndTargetValue (mixPtr->load());

    eq.prepare (sampleRate);
}

void SimpleVerbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = buffer.getNumChannels();
    const int n = buffer.getNumSamples();
    for (int c = getTotalNumInputChannels(); c < numCh; ++c)
        buffer.clear (c, 0, n);

    if (numCh == 0 || n == 0 || wetL.empty())   // nothing to do (or not prepared yet)
        return;

    auto* left  = buffer.getWritePointer (0);
    auto* right = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
    const float* inL = left;
    const float* inR = right != nullptr ? right : left;

    // Blend: when on, the pad position sets how much of each reverb is heard (equal-power),
    // and the individual On switches are ignored
    const bool blendOn = blendPtr->load() > 0.5f;
    float blendGain[numEngines];
    std::fill (std::begin (blendGain), std::end (blendGain), 1.0f);
    if (blendOn)
    {
        const auto w = blendWeights (blendXPtr->load(), blendYPtr->load());
        for (size_t e = 0; e < (size_t) numEngines; ++e)
            blendGain[e] = std::sqrt (w[e]);   // equal-power: the overall level stays steady
    }

    // read every parameter once per block
    EngineParams params[numEngines];
    for (size_t e = 0; e < (size_t) numEngines; ++e)
    {
        const auto& q = ptrs[e];
        auto& p = params[e];
        p.size = q.size->load();           p.decay = q.decay->load();
        p.shimmer = q.shimmer->load();     p.modulation = q.modulation->load();
        p.darkness = q.darkness->load();   p.mud = q.mud->load();
        p.raum = q.raum->load();           p.predelayMs = q.predelay->load();
        p.damping = q.damping->load();     p.lowCut = q.lowcut->load();
        p.highCut = q.highcut->load();     p.width = q.width->load();
        p.level = q.level->load() * blendGain[e];
        p.on = blendOn || q.on->load() > 0.5f;
        p.hold = q.hold->load() > 0.5f;
        p.shape = juce::jlimit (0, TarShapes::numShapes - 1, juce::roundToInt (q.shape->load()));
    }

    mixSmooth.setTargetValue (mixPtr->load());

    std::array<TarEq::BandSettings, TarEq::numBands> eqSettings;
    for (size_t b = 0; b < (size_t) TarEq::numBands; ++b)
        eqSettings[b] = { eqFreqPtr[b]->load(), eqGainPtr[b]->load(), eqQPtr[b]->load() };
    eq.setTargets (eqOnPtr->load() > 0.5f, eqSettings);

    // work through the block in chunks that fit the scratch buffers
    const int maxChunk = (int) wetL.size();
    for (int start = 0; start < n; start += maxChunk)
    {
        const int len = juce::jmin (maxChunk, n - start);
        std::fill (wetL.begin(), wetL.begin() + len, 0.0f);
        std::fill (wetR.begin(), wetR.begin() + len, 0.0f);

        // run the six reverbs; each adds its own wet signal
        for (size_t e = 0; e < (size_t) numEngines; ++e)
            engines[e].process (inL + start, inR + start, wetL.data(), wetR.data(), len, params[e]);

        // reverb EQ on the summed reverbs, before the soft limiter (so big boosts are still caught).
        // Both wet channels always go through it: a mono insert hears the average of the two.
        eq.process (wetL.data(), wetR.data(), len);
        pushAnalyser (wetL.data(), wetR.data(), len);

        for (int i = 0; i < len; ++i)
        {
            const float mix = mixSmooth.getNextValue();
            const float dry = 1.0f - mix;
            const float wl = std::tanh (wetL[(size_t) i]);   // soft-limit the summed reverbs
            const float wr = std::tanh (wetR[(size_t) i]);
            const int k = start + i;

            if (right != nullptr)
            {
                const float a = left[k], b = right[k];
                left[k]  = a * dry + wl * mix;
                right[k] = b * dry + wr * mix;
            }
            else
            {
                const float a = left[k];
                left[k] = a * dry + 0.5f * (wl + wr) * mix;
            }
        }
    }
}

juce::AudioProcessorEditor* SimpleVerbProcessor::createEditor()
{
    return new SimpleVerbEditor (*this);
}

void SimpleVerbProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void SimpleVerbProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimpleVerbProcessor();
}

void SimpleVerbProcessor::pushAnalyser (const float* l, const float* r, int n)
{
    const auto w = analyserFifo.write (juce::jmin (n, analyserFifo.getFreeSpace()));
    auto put = [&] (int start, int size, int offset)
    {
        for (int i = 0; i < size; ++i)
        {
            const int k = offset + i;
            analyserBuffer[(size_t) (start + i)] = std::tanh (r != nullptr ? 0.5f * (l[k] + r[k]) : l[k]);
        }
    };
    put (w.startIndex1, w.blockSize1, 0);
    put (w.startIndex2, w.blockSize2, w.blockSize1);
}

int SimpleVerbProcessor::readAnalyser (float* dest, int maxSamples)
{
    const auto rd = analyserFifo.read (juce::jmin (maxSamples, analyserFifo.getNumReady()));
    std::copy_n (analyserBuffer.data() + rd.startIndex1, rd.blockSize1, dest);
    std::copy_n (analyserBuffer.data() + rd.startIndex2, rd.blockSize2, dest + rd.blockSize1);
    return rd.blockSize1 + rd.blockSize2;
}
