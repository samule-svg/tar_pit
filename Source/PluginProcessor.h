#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>
#include <cmath>
#include "Equalizer.h"

// ---------------- DSP building blocks ----------------

// Circular buffer with linearly interpolated fractional read.
// read(d) returns the sample written d writes ago (call before write() for loops).
struct FracDelay
{
    std::vector<float> buf;
    int w = 0;

    void init (int n) { buf.assign ((size_t) juce::jmax (4, n), 0.0f); w = 0; }
    void clear()      { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }

    inline float read (float delay) const
    {
        const int n = (int) buf.size();
        float rp = (float) w - delay;
        if (rp < 0.0f) rp += (float) n;
        int i0 = (int) rp;
        const float f = rp - (float) i0;
        if (i0 >= n) i0 -= n;
        int i1 = i0 + 1;
        if (i1 >= n) i1 = 0;
        return buf[(size_t) i0] + f * (buf[(size_t) i1] - buf[(size_t) i0]);
    }

    inline void write (float v)
    {
        buf[(size_t) w] = v;
        if (++w >= (int) buf.size()) w = 0;
    }
};

struct ModComb
{
    FracDelay d;
    float store = 0.0f;

    void init (int n) { d.init (n); store = 0.0f; }
    void clear()      { d.clear(); store = 0.0f; }

    inline float process (float in, float delaySamples, float feedback, float damp)
    {
        const float out = d.read (delaySamples);
        store = out * (1.0f - damp) + store * damp;      // damping lowpass inside the loop
        d.write (in + store * feedback);
        return out;
    }
};

struct ModAllpass
{
    FracDelay d;

    void init (int n) { d.init (n); }
    void clear()      { d.clear(); }

    inline float process (float in, float delaySamples)
    {
        const float b = d.read (delaySamples);
        const float out = -in + b;
        d.write (in + b * 0.5f);
        return out;
    }
};

struct OnePole
{
    float z = 0.0f;
    inline float lp (float x, float a) { z += a * (x - z); return z; }
};

// +1 octave granular pitch shifter (two crossfaded taps) used in the shimmer feedback path
struct PitchShifterUp
{
    FracDelay d;
    float phase = 0.0f;
    float len = 1000.0f;

    void init (double sampleRate)
    {
        len = (float) (0.05 * sampleRate);
        d.init ((int) len + 8);
        phase = 0.0f;
    }
    void clear() { d.clear(); phase = 0.0f; }

    inline float process (float in)
    {
        d.write (in);
        float out = 0.0f;
        for (int k = 0; k < 2; ++k)
        {
            float p = phase + 0.5f * (float) k;
            if (p >= 1.0f) p -= 1.0f;
            const float delay = 2.0f + len * (1.0f - p);   // delay shrinks 1 sample/sample => 2x speed
            const float g = std::sin (juce::MathConstants<float>::pi * p);
            out += g * g * d.read (delay);
        }
        phase += 1.0f / len;
        if (phase >= 1.0f) phase -= 1.0f;
        return out;
    }
};

// Two one-pole stages in a row: the glide eases in and eases out, so a moving delay time
// bends pitch smoothly instead of starting and stopping with a jolt.
struct Ease
{
    float a = 0.0f, b = 0.0f, k = 0.01f;
    void setTime (double sampleRate, double seconds) { k = (float) (1.0 - std::exp (-1.0 / (seconds * sampleRate))); }
    void snap (float v) { a = b = v; }
    inline float next (float target) { a += (target - a) * k; b += (a - b) * k; return b; }
};

struct Lfo
{
    float s = 0.0f, c = 1.0f, cd = 1.0f, sd = 0.0f;   // quadrature oscillator state + rotation
};

// ---------------- One complete reverb (Angelic, Hazy or Cloudy) ----------------

struct EngineParams
{
    float size = 0.5f, decay = 3.0f, shimmer = 0.0f, modulation = 0.3f, darkness = 0.0f, mud = 0.0f,
          raum = 0.0f, predelayMs = 0.0f, damping = 0.4f, lowCut = 20.0f, highCut = 12000.0f,
          width = 1.0f, level = 0.8f;
    int shape = 0;                 // Geometry: 0 Box, 1 Hall, 2 Dome, 3 Tunnel
    bool on = true, hold = false;
};

class ReverbEngine
{
public:
    void prepare (double sampleRate);
    // Adds this reverb's wet signal into wetL / wetR (does nothing when the engine is off)
    void process (const float* inL, const float* inR, float* wetL, float* wetR, int n, const EngineParams& p);

private:
    void clearState();

    static constexpr int numCombs = 8;
    static constexpr int numAllpasses = 4;
    static constexpr int numLfos = numCombs + numAllpasses;

    std::array<ModComb, numCombs> combL, combR;
    std::array<ModAllpass, numAllpasses> apL, apR;
    std::array<float, numCombs> combBaseL {}, combBaseR {};
    std::array<float, numAllpasses> apBaseL {}, apBaseR {};
    std::array<Lfo, numLfos> lfo;

    // Geometry: current (gliding) comb-length factors and early-reflection times in ms
    std::array<float, numCombs> combFac {}, combFacA {};   // A = first stage of the two-stage glide
    std::array<float, 12> erTime {}, erTimeA {};
    float shapeK = 0.001f;

    // Every control that shapes the sound glides to its new value instead of jumping,
    // so turning a knob, automating it or switching shape never clicks.
    struct Glide { float damp = 0, raum = 0, mud = 0, wet1 = 1, wet2 = 0, hpA = 0, lpA = 1; };
    Glide now, target;
    std::array<float, numCombs> gNow {};   // comb feedback (set by Decay, Size and Geometry)
    float ctrlK = 0.01f;                   // ~20 ms glide for tone and level controls
    bool glidePrimed = false;

    FracDelay preL, preR, erL, erR;   // pre-delay + early reflections (Raum)
    OnePole hpL, hpR, lpL, lpR, mudL, mudR;
    PitchShifterUp shiftL, shiftR;
    float lastShL = 0.0f, lastShR = 0.0f;

    Ease sizeE, modE, preE;   // delay-time controls ease in and out
    juce::SmoothedValue<float> holdSmooth, levelSmooth;
    double sr = 44100.0;
    bool primed = false, idle = false;
};

// ---------------- Processor ----------------

// Angelic, Hazy, Cloudy, Wonders of the World, Deepest Point of the Ocean, Melancholic Night of January (M/N/O/J)
constexpr int numEngines = 6;

// Blend pad: the six reverbs sit on the corners of a hexagon inside the square pad (x, y in 0..1, y down).
// Angelic at the top, then clockwise: Cloudy, Wonders, Deep Ocean at the bottom, M/N/O/J, Hazy.
// Listed in engine order: Angelic, Hazy, Cloudy, Wonders, Deep Ocean, M/N/O/J.
inline constexpr float blendVertexX[numEngines] = { 0.5f, 0.0670f, 0.9330f, 0.9330f, 0.5f, 0.0670f };
inline constexpr float blendVertexY[numEngines] = { 0.0f, 0.25f,   0.25f,   0.75f,   1.0f, 0.75f   };

// Blend weights (sum to 1) for a point on the pad. Each reverb's share falls off with the 4th power of the
// distance to its corner: on a corner you hear only that reverb, halfway along an edge mostly the two
// neighbours, and in the centre all six equally.
inline std::array<float, numEngines> blendWeights (float x, float y)
{
    x = juce::jlimit (0.0f, 1.0f, x);
    y = juce::jlimit (0.0f, 1.0f, y);

    std::array<float, numEngines> w {};
    for (int i = 0; i < numEngines; ++i)
    {
        const float dx = x - blendVertexX[i], dy = y - blendVertexY[i];
        const float d2 = dx * dx + dy * dy;
        if (d2 < 1.0e-8f)   // exactly on a corner: that reverb alone
        {
            w.fill (0.0f);
            w[(size_t) i] = 1.0f;
            return w;
        }
        w[(size_t) i] = 1.0f / (d2 * d2);
    }
    float sum = 0.0f;
    for (auto v : w) sum += v;
    for (auto& v : w) v /= sum;
    return w;
}

class SimpleVerbProcessor : public juce::AudioProcessor
{
public:
    SimpleVerbProcessor();
    ~SimpleVerbProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;   // the double-precision version stays JUCE's default

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SimpleVerb"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Spectrum feed for the editor's graph: the reverb signal after the EQ (mono).
    // The audio thread writes, the editor reads; lock-free, and if the editor is closed the
    // oldest samples are simply not written (nothing blocks or allocates).
    int readAnalyser (float* dest, int maxSamples);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct EnginePtrs
    {
        std::atomic<float> *size, *decay, *shimmer, *modulation, *darkness, *mud, *raum, *predelay,
                           *damping, *lowcut, *highcut, *width, *level, *on, *hold, *shape;
    };

    std::array<EnginePtrs, numEngines> ptrs {};
    std::array<ReverbEngine, numEngines> engines;
    std::atomic<float>* mixPtr = nullptr;
    std::atomic<float> *blendPtr = nullptr, *blendXPtr = nullptr, *blendYPtr = nullptr;

    std::vector<float> wetL, wetR;
    juce::SmoothedValue<float> mixSmooth;

    // reverb EQ (five bands on the wet signal)
    TarEq::Equalizer eq;
    std::atomic<float>* eqOnPtr = nullptr;
    std::array<std::atomic<float>*, TarEq::numBands> eqFreqPtr {}, eqGainPtr {}, eqQPtr {};

    juce::AbstractFifo analyserFifo { 16384 };
    std::vector<float> analyserBuffer = std::vector<float> (16384, 0.0f);
    void pushAnalyser (const float* left, const float* right, int n);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimpleVerbProcessor)
};
