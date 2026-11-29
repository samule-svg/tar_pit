#pragma once
// TAR PIT presets: 20 per reverb (Angelic, Hazy, Cloudy, Wonders of the World, Deepest Point of the Ocean,
// Melancholic Night of January) + 10 experimental.
// Generated from presets.py - edit there and regenerate so the plugin and the preview stay in sync.
#include <juce_audio_processors/juce_audio_processors.h>

namespace TarPresets
{
    // size, decay(s), shimmer, modulation, darkness, mud, raum, predelay(ms), damping, lowcut(Hz), highcut(Hz), width, level, shape
    struct EngineValues { float v[13]; int shape; };
    struct ModePreset   { const char* name; EngineValues e; };
    constexpr int numEngines = 6;
    struct FullPreset   { const char* name; EngineValues e[numEngines]; bool on[numEngines]; bool blendOn; float blendX, blendY, mix; };

    // parameter id suffixes, in the same order as EngineValues::v
    inline const char* const paramKeys[13] = { "size", "decay", "shimmer", "modulation", "darkness", "mud", "raum",
                                               "predelay", "damping", "lowcut", "highcut", "width", "level" };
    inline const char* const prefixes[numEngines] = { "a", "h", "c", "w", "d", "m" };
    inline const char* const categoryNames[numEngines + 1] = { "ANGELIC", "HAZY", "CLOUDY", "WONDERS OF THE WORLD", "DEEPEST POINT OF THE OCEAN", "MELANCHOLIC NIGHT OF JANUARY", "EXPERIMENTAL" };

    inline const ModePreset angelic[20] =
    {
        { "Choir Loft", { { 0.6f, 6.0f, 0.4f, 0.35f, 0.0f, 0.0f, 0.25f, 25.0f, 0.2f, 150.0f, 15000.0f, 1.0f, 0.8f }, 2 } },
        { "Halo", { { 0.7f, 9.0f, 0.65f, 0.45f, 0.0f, 0.0f, 0.1f, 40.0f, 0.15f, 200.0f, 16000.0f, 1.0f, 0.8f }, 2 } },
        { "Seraph", { { 0.8f, 12.0f, 0.85f, 0.5f, 0.0f, 0.0f, 0.05f, 60.0f, 0.1f, 250.0f, 18000.0f, 1.0f, 0.75f }, 1 } },
        { "Cathedral Light", { { 0.9f, 10.0f, 0.3f, 0.3f, 0.05f, 0.0f, 0.35f, 50.0f, 0.25f, 120.0f, 14000.0f, 1.0f, 0.8f }, 1 } },
        { "Glass Wings", { { 0.55f, 7.0f, 0.7f, 0.6f, 0.0f, 0.0f, 0.15f, 20.0f, 0.05f, 300.0f, 19000.0f, 1.0f, 0.75f }, 2 } },
        { "Heaven's Gate", { { 1.0f, 16.0f, 0.5f, 0.4f, 0.0f, 0.0f, 0.2f, 80.0f, 0.2f, 180.0f, 16000.0f, 1.0f, 0.8f }, 1 } },
        { "Ascension", { { 0.75f, 14.0f, 1.0f, 0.55f, 0.0f, 0.0f, 0.1f, 45.0f, 0.1f, 220.0f, 18000.0f, 1.0f, 0.7f }, 2 } },
        { "Ether Pad", { { 0.85f, 18.0f, 0.6f, 0.7f, 0.1f, 0.0f, 0.05f, 30.0f, 0.3f, 150.0f, 12000.0f, 1.0f, 0.8f }, 1 } },
        { "Crystal Nave", { { 0.65f, 8.0f, 0.45f, 0.25f, 0.0f, 0.0f, 0.4f, 35.0f, 0.15f, 160.0f, 17000.0f, 0.9f, 0.8f }, 0 } },
        { "Gilded Air", { { 0.5f, 5.0f, 0.35f, 0.4f, 0.0f, 0.0f, 0.3f, 15.0f, 0.2f, 200.0f, 16000.0f, 1.0f, 0.85f }, 0 } },
        { "Psalm", { { 0.7f, 7.0f, 0.25f, 0.3f, 0.1f, 0.0f, 0.45f, 40.0f, 0.3f, 100.0f, 12000.0f, 0.9f, 0.8f }, 2 } },
        { "Morning Star", { { 0.6f, 6.0f, 0.55f, 0.5f, 0.0f, 0.0f, 0.2f, 10.0f, 0.1f, 250.0f, 20000.0f, 1.0f, 0.8f }, 2 } },
        { "Celestial Hall", { { 0.95f, 11.0f, 0.4f, 0.35f, 0.05f, 0.0f, 0.3f, 70.0f, 0.2f, 120.0f, 15000.0f, 1.0f, 0.8f }, 1 } },
        { "Feather Fall", { { 0.45f, 4.0f, 0.3f, 0.65f, 0.0f, 0.0f, 0.25f, 20.0f, 0.25f, 180.0f, 15000.0f, 1.0f, 0.85f }, 0 } },
        { "Harp Bloom", { { 0.55f, 6.0f, 0.75f, 0.45f, 0.0f, 0.0f, 0.15f, 50.0f, 0.1f, 280.0f, 18000.0f, 1.0f, 0.75f }, 2 } },
        { "Holy Tunnel", { { 0.7f, 8.0f, 0.45f, 0.3f, 0.0f, 0.0f, 0.55f, 30.0f, 0.15f, 150.0f, 16000.0f, 0.8f, 0.8f }, 3 } },
        { "Lumen", { { 0.65f, 9.0f, 0.5f, 0.4f, 0.0f, 0.0f, 0.1f, 25.0f, 0.05f, 300.0f, 20000.0f, 1.0f, 0.8f }, 1 } },
        { "Choral Wash", { { 0.85f, 13.0f, 0.35f, 0.75f, 0.1f, 0.0f, 0.15f, 55.0f, 0.3f, 120.0f, 13000.0f, 1.0f, 0.8f }, 1 } },
        { "Prism Rise", { { 0.6f, 10.0f, 0.9f, 0.35f, 0.0f, 0.0f, 0.2f, 35.0f, 0.15f, 350.0f, 19000.0f, 1.0f, 0.7f }, 2 } },
        { "Eternal Hymn", { { 1.0f, 20.0f, 0.55f, 0.45f, 0.05f, 0.0f, 0.1f, 100.0f, 0.2f, 150.0f, 15000.0f, 1.0f, 0.75f }, 1 } }
    };

    inline const ModePreset hazy[20] =
    {
        { "Tar Pit", { { 0.55f, 6.0f, 0.05f, 0.6f, 0.7f, 0.7f, 0.2f, 15.0f, 0.7f, 30.0f, 5000.0f, 0.8f, 0.85f }, 0 } },
        { "Smoke Room", { { 0.4f, 3.5f, 0.0f, 0.7f, 0.5f, 0.4f, 0.35f, 10.0f, 0.6f, 60.0f, 7000.0f, 0.9f, 0.85f }, 0 } },
        { "Wet Basement", { { 0.35f, 2.5f, 0.0f, 0.4f, 0.55f, 0.6f, 0.55f, 5.0f, 0.65f, 40.0f, 6000.0f, 0.7f, 0.9f }, 0 } },
        { "Velvet Fog", { { 0.6f, 7.0f, 0.1f, 0.8f, 0.45f, 0.45f, 0.15f, 25.0f, 0.55f, 50.0f, 8000.0f, 1.0f, 0.8f }, 1 } },
        { "Lo-Fi Haze", { { 0.45f, 4.0f, 0.05f, 0.9f, 0.6f, 0.5f, 0.25f, 20.0f, 0.6f, 120.0f, 4500.0f, 0.6f, 0.85f }, 0 } },
        { "Molasses", { { 0.7f, 10.0f, 0.0f, 0.55f, 0.75f, 0.8f, 0.1f, 40.0f, 0.75f, 25.0f, 4000.0f, 0.9f, 0.8f }, 1 } },
        { "Ember Glow", { { 0.5f, 5.0f, 0.2f, 0.6f, 0.4f, 0.55f, 0.25f, 15.0f, 0.5f, 60.0f, 9000.0f, 1.0f, 0.85f }, 2 } },
        { "Murk", { { 0.65f, 8.0f, 0.0f, 0.65f, 0.85f, 0.7f, 0.15f, 30.0f, 0.8f, 20.0f, 3500.0f, 0.8f, 0.8f }, 0 } },
        { "Opium Den", { { 0.55f, 7.0f, 0.15f, 0.85f, 0.55f, 0.5f, 0.3f, 35.0f, 0.6f, 70.0f, 6500.0f, 1.0f, 0.8f }, 2 } },
        { "Dusty Tape", { { 0.4f, 3.0f, 0.0f, 1.0f, 0.5f, 0.4f, 0.3f, 10.0f, 0.55f, 150.0f, 5000.0f, 0.5f, 0.85f }, 0 } },
        { "Swamp", { { 0.6f, 6.0f, 0.0f, 0.75f, 0.65f, 0.85f, 0.35f, 20.0f, 0.7f, 30.0f, 4500.0f, 0.9f, 0.8f }, 3 } },
        { "Brown Note", { { 0.5f, 5.0f, 0.0f, 0.5f, 0.8f, 1.0f, 0.2f, 10.0f, 0.75f, 20.0f, 3000.0f, 0.7f, 0.8f }, 0 } },
        { "Late Night", { { 0.55f, 5.5f, 0.1f, 0.7f, 0.45f, 0.35f, 0.25f, 30.0f, 0.55f, 80.0f, 8000.0f, 1.0f, 0.85f }, 1 } },
        { "Cellar Door", { { 0.3f, 2.0f, 0.0f, 0.45f, 0.6f, 0.6f, 0.7f, 5.0f, 0.65f, 50.0f, 6000.0f, 0.6f, 0.9f }, 3 } },
        { "Warm Ash", { { 0.5f, 4.5f, 0.15f, 0.55f, 0.5f, 0.65f, 0.2f, 20.0f, 0.6f, 40.0f, 7000.0f, 0.9f, 0.85f }, 2 } },
        { "Sludge Hall", { { 0.85f, 12.0f, 0.0f, 0.6f, 0.7f, 0.75f, 0.1f, 50.0f, 0.7f, 30.0f, 5000.0f, 1.0f, 0.75f }, 1 } },
        { "Bayou", { { 0.65f, 8.0f, 0.05f, 0.8f, 0.6f, 0.7f, 0.3f, 25.0f, 0.65f, 35.0f, 5500.0f, 1.0f, 0.8f }, 3 } },
        { "Nicotine", { { 0.45f, 4.0f, 0.0f, 0.65f, 0.65f, 0.45f, 0.4f, 15.0f, 0.7f, 90.0f, 5000.0f, 0.7f, 0.85f }, 0 } },
        { "Faded Polaroid", { { 0.5f, 6.0f, 0.25f, 0.95f, 0.55f, 0.4f, 0.2f, 30.0f, 0.55f, 100.0f, 6000.0f, 0.8f, 0.8f }, 2 } },
        { "Deep Tar", { { 0.75f, 15.0f, 0.05f, 0.7f, 0.9f, 0.9f, 0.1f, 45.0f, 0.85f, 20.0f, 3000.0f, 0.9f, 0.75f }, 1 } }
    };

    inline const ModePreset cloudy[20] =
    {
        { "Cumulus", { { 0.9f, 10.0f, 0.15f, 0.35f, 0.25f, 0.2f, 0.05f, 60.0f, 0.4f, 80.0f, 10000.0f, 1.0f, 0.8f }, 1 } },
        { "Stratosphere", { { 1.0f, 18.0f, 0.3f, 0.3f, 0.2f, 0.1f, 0.0f, 100.0f, 0.3f, 120.0f, 12000.0f, 1.0f, 0.75f }, 1 } },
        { "Nimbus", { { 0.85f, 9.0f, 0.1f, 0.45f, 0.4f, 0.35f, 0.1f, 50.0f, 0.5f, 60.0f, 8000.0f, 1.0f, 0.8f }, 2 } },
        { "Sky Dome", { { 0.95f, 12.0f, 0.25f, 0.3f, 0.25f, 0.15f, 0.15f, 70.0f, 0.35f, 100.0f, 11000.0f, 1.0f, 0.8f }, 2 } },
        { "Endless Plain", { { 1.0f, 20.0f, 0.2f, 0.4f, 0.3f, 0.2f, 0.0f, 120.0f, 0.4f, 90.0f, 9000.0f, 1.0f, 0.7f }, 1 } },
        { "Fog Bank", { { 0.8f, 11.0f, 0.0f, 0.5f, 0.45f, 0.4f, 0.05f, 40.0f, 0.55f, 50.0f, 7000.0f, 1.0f, 0.8f }, 0 } },
        { "Cloud Nine", { { 0.9f, 14.0f, 0.45f, 0.35f, 0.15f, 0.1f, 0.05f, 80.0f, 0.3f, 150.0f, 13000.0f, 1.0f, 0.75f }, 2 } },
        { "Thunderhead", { { 1.0f, 16.0f, 0.05f, 0.3f, 0.5f, 0.55f, 0.1f, 90.0f, 0.55f, 30.0f, 6000.0f, 1.0f, 0.75f }, 1 } },
        { "Jet Stream", { { 0.85f, 10.0f, 0.2f, 0.6f, 0.25f, 0.15f, 0.05f, 150.0f, 0.35f, 200.0f, 12000.0f, 1.0f, 0.8f }, 3 } },
        { "Overcast", { { 0.8f, 8.0f, 0.05f, 0.3f, 0.35f, 0.3f, 0.1f, 45.0f, 0.45f, 70.0f, 8500.0f, 1.0f, 0.85f }, 0 } },
        { "Drift", { { 0.9f, 13.0f, 0.25f, 0.55f, 0.3f, 0.2f, 0.0f, 75.0f, 0.4f, 100.0f, 10000.0f, 1.0f, 0.8f }, 1 } },
        { "Horizon", { { 1.0f, 17.0f, 0.15f, 0.25f, 0.2f, 0.15f, 0.05f, 130.0f, 0.3f, 120.0f, 12000.0f, 1.0f, 0.75f }, 1 } },
        { "Altitude", { { 0.95f, 15.0f, 0.4f, 0.4f, 0.15f, 0.05f, 0.0f, 110.0f, 0.25f, 180.0f, 14000.0f, 1.0f, 0.75f }, 2 } },
        { "Mist Valley", { { 0.85f, 12.0f, 0.1f, 0.45f, 0.35f, 0.3f, 0.15f, 60.0f, 0.45f, 60.0f, 8000.0f, 1.0f, 0.8f }, 0 } },
        { "Weather Front", { { 0.9f, 9.0f, 0.05f, 0.65f, 0.4f, 0.35f, 0.1f, 55.0f, 0.5f, 50.0f, 7500.0f, 1.0f, 0.8f }, 3 } },
        { "Monsoon", { { 1.0f, 14.0f, 0.0f, 0.5f, 0.45f, 0.5f, 0.2f, 40.0f, 0.55f, 40.0f, 7000.0f, 1.0f, 0.75f }, 1 } },
        { "Vapor Trail", { { 0.8f, 11.0f, 0.35f, 0.5f, 0.2f, 0.1f, 0.05f, 140.0f, 0.3f, 220.0f, 13000.0f, 1.0f, 0.75f }, 3 } },
        { "Sea of Clouds", { { 1.0f, 19.0f, 0.2f, 0.35f, 0.25f, 0.2f, 0.0f, 90.0f, 0.35f, 90.0f, 10000.0f, 1.0f, 0.7f }, 2 } },
        { "Silver Lining", { { 0.85f, 10.0f, 0.55f, 0.35f, 0.1f, 0.05f, 0.05f, 65.0f, 0.25f, 160.0f, 15000.0f, 1.0f, 0.8f }, 2 } },
        { "Infinite Sky", { { 1.0f, 20.0f, 0.35f, 0.3f, 0.2f, 0.1f, 0.0f, 150.0f, 0.3f, 110.0f, 12000.0f, 1.0f, 0.7f }, 1 } }
    };

    inline const ModePreset wonders[20] =
    {
        { "Great Pyramid", { { 0.55f, 6.0f, 0.0f, 0.05f, 0.35f, 0.45f, 0.8f, 15.0f, 0.35f, 40.0f, 9000.0f, 0.8f, 0.8f }, 0 } },
        { "Taj Mahal", { { 1.0f, 20.0f, 0.15f, 0.1f, 0.1f, 0.1f, 0.4f, 60.0f, 0.2f, 80.0f, 14000.0f, 1.0f, 0.75f }, 2 } },
        { "Hagia Sophia", { { 0.95f, 11.0f, 0.2f, 0.15f, 0.2f, 0.15f, 0.45f, 50.0f, 0.3f, 60.0f, 12000.0f, 1.0f, 0.8f }, 2 } },
        { "Colosseum", { { 0.9f, 2.5f, 0.0f, 0.1f, 0.15f, 0.1f, 0.9f, 30.0f, 0.4f, 100.0f, 14000.0f, 1.0f, 0.85f }, 1 } },
        { "Great Wall", { { 1.0f, 7.0f, 0.05f, 0.15f, 0.25f, 0.1f, 0.85f, 180.0f, 0.35f, 120.0f, 11000.0f, 1.0f, 0.8f }, 3 } },
        { "Petra Siq", { { 0.7f, 5.0f, 0.0f, 0.1f, 0.3f, 0.25f, 1.0f, 40.0f, 0.4f, 80.0f, 10000.0f, 0.9f, 0.8f }, 3 } },
        { "Chichen Itza", { { 0.35f, 3.0f, 0.2f, 0.0f, 0.0f, 0.0f, 1.0f, 20.0f, 0.1f, 400.0f, 18000.0f, 0.9f, 0.8f }, 3 } },
        { "Machu Picchu", { { 0.8f, 4.0f, 0.1f, 0.2f, 0.1f, 0.0f, 0.6f, 90.0f, 0.25f, 200.0f, 15000.0f, 1.0f, 0.8f }, 1 } },
        { "Stonehenge", { { 0.6f, 1.8f, 0.0f, 0.1f, 0.1f, 0.0f, 0.95f, 10.0f, 0.3f, 150.0f, 16000.0f, 1.0f, 0.85f }, 0 } },
        { "Angkor Wat", { { 0.9f, 9.0f, 0.1f, 0.35f, 0.35f, 0.35f, 0.5f, 45.0f, 0.45f, 50.0f, 9000.0f, 1.0f, 0.8f }, 1 } },
        { "Christ the Redeemer", { { 0.85f, 8.0f, 0.5f, 0.3f, 0.0f, 0.0f, 0.2f, 80.0f, 0.15f, 250.0f, 18000.0f, 1.0f, 0.75f }, 2 } },
        { "Hanging Gardens", { { 0.7f, 6.0f, 0.25f, 0.6f, 0.2f, 0.2f, 0.3f, 35.0f, 0.35f, 120.0f, 13000.0f, 1.0f, 0.8f }, 1 } },
        { "Lighthouse of Alexandria", { { 0.85f, 8.0f, 0.15f, 0.2f, 0.2f, 0.2f, 0.6f, 70.0f, 0.3f, 90.0f, 12000.0f, 0.8f, 0.8f }, 3 } },
        { "Temple of Artemis", { { 0.8f, 7.0f, 0.3f, 0.2f, 0.05f, 0.0f, 0.55f, 40.0f, 0.2f, 150.0f, 16000.0f, 1.0f, 0.8f }, 1 } },
        { "Colossus of Rhodes", { { 0.5f, 5.0f, 0.1f, 0.0f, 0.0f, 0.0f, 0.7f, 25.0f, 0.05f, 300.0f, 20000.0f, 0.9f, 0.75f }, 0 } },
        { "Mausoleum", { { 0.6f, 7.0f, 0.0f, 0.1f, 0.6f, 0.5f, 0.65f, 20.0f, 0.55f, 40.0f, 6000.0f, 0.8f, 0.8f }, 0 } },
        { "Grand Canyon", { { 1.0f, 12.0f, 0.05f, 0.15f, 0.2f, 0.15f, 0.8f, 220.0f, 0.3f, 60.0f, 11000.0f, 1.0f, 0.75f }, 1 } },
        { "Victoria Falls", { { 0.95f, 10.0f, 0.1f, 0.7f, 0.3f, 0.3f, 0.2f, 30.0f, 0.4f, 80.0f, 9000.0f, 1.0f, 0.75f }, 1 } },
        { "Northern Lights", { { 1.0f, 18.0f, 0.8f, 0.5f, 0.0f, 0.0f, 0.05f, 100.0f, 0.15f, 300.0f, 18000.0f, 1.0f, 0.7f }, 2 } },
        { "Mount Everest", { { 1.0f, 15.0f, 0.3f, 0.1f, 0.05f, 0.0f, 0.4f, 160.0f, 0.2f, 250.0f, 17000.0f, 1.0f, 0.75f }, 1 } }
    };

    inline const ModePreset ocean[20] =
    {
        { "Challenger Deep", { { 1.0f, 16.0f, 0.0f, 0.25f, 0.85f, 0.65f, 0.1f, 80.0f, 0.6f, 25.0f, 2800.0f, 1.0f, 0.8f }, 3 } },
        { "Mariana Trench", { { 0.95f, 14.0f, 0.0f, 0.3f, 0.8f, 0.6f, 0.25f, 120.0f, 0.55f, 25.0f, 3200.0f, 1.0f, 0.8f }, 3 } },
        { "Hadal Zone", { { 0.9f, 18.0f, 0.0f, 0.2f, 0.9f, 0.7f, 0.05f, 60.0f, 0.65f, 20.0f, 2200.0f, 1.0f, 0.78f }, 15 } },
        { "Abyssal Plain", { { 1.0f, 12.0f, 0.0f, 0.15f, 0.75f, 0.5f, 0.15f, 150.0f, 0.5f, 30.0f, 3500.0f, 1.0f, 0.8f }, 1 } },
        { "Pressure", { { 0.6f, 6.0f, 0.0f, 0.1f, 0.85f, 0.8f, 0.4f, 20.0f, 0.7f, 20.0f, 2000.0f, 0.7f, 0.85f }, 0 } },
        { "Whale Song", { { 0.95f, 15.0f, 0.2f, 0.45f, 0.6f, 0.4f, 0.1f, 90.0f, 0.4f, 40.0f, 5000.0f, 1.0f, 0.75f }, 12 } },
        { "Sonar Ping", { { 0.8f, 9.0f, 0.0f, 0.05f, 0.55f, 0.3f, 0.7f, 200.0f, 0.35f, 60.0f, 6000.0f, 1.0f, 0.8f }, 10 } },
        { "Bioluminescence", { { 0.85f, 13.0f, 0.45f, 0.5f, 0.5f, 0.2f, 0.1f, 70.0f, 0.3f, 50.0f, 7000.0f, 1.0f, 0.75f }, 8 } },
        { "Black Smoker", { { 0.7f, 8.0f, 0.0f, 0.4f, 0.85f, 0.85f, 0.3f, 30.0f, 0.7f, 20.0f, 2500.0f, 0.9f, 0.8f }, 4 } },
        { "Anglerfish", { { 0.65f, 7.0f, 0.15f, 0.35f, 0.8f, 0.55f, 0.2f, 40.0f, 0.6f, 30.0f, 3000.0f, 0.8f, 0.8f }, 14 } },
        { "Sunken Cathedral", { { 1.0f, 17.0f, 0.1f, 0.25f, 0.65f, 0.45f, 0.35f, 100.0f, 0.45f, 25.0f, 4500.0f, 1.0f, 0.78f }, 2 } },
        { "Midnight Zone", { { 0.9f, 11.0f, 0.0f, 0.3f, 0.9f, 0.6f, 0.1f, 60.0f, 0.65f, 20.0f, 2400.0f, 1.0f, 0.8f }, 1 } },
        { "Kraken", { { 0.85f, 10.0f, 0.0f, 0.6f, 0.8f, 0.9f, 0.25f, 50.0f, 0.7f, 20.0f, 2600.0f, 1.0f, 0.8f }, 11 } },
        { "Shipwreck", { { 0.7f, 9.0f, 0.0f, 0.2f, 0.7f, 0.6f, 0.55f, 35.0f, 0.6f, 30.0f, 3200.0f, 0.9f, 0.8f }, 0 } },
        { "Cold Seep", { { 0.75f, 12.0f, 0.05f, 0.15f, 0.75f, 0.45f, 0.15f, 45.0f, 0.55f, 40.0f, 3000.0f, 1.0f, 0.8f }, 19 } },
        { "Bathyscaphe", { { 0.45f, 4.0f, 0.0f, 0.1f, 0.7f, 0.55f, 0.75f, 10.0f, 0.6f, 50.0f, 3500.0f, 0.6f, 0.85f }, 10 } },
        { "Marine Snow", { { 0.9f, 14.0f, 0.3f, 0.4f, 0.7f, 0.3f, 0.05f, 110.0f, 0.45f, 60.0f, 5500.0f, 1.0f, 0.75f }, 21 } },
        { "Tectonic", { { 1.0f, 20.0f, 0.0f, 0.1f, 0.95f, 1.0f, 0.2f, 250.0f, 0.75f, 20.0f, 1500.0f, 1.0f, 0.75f }, 3 } },
        { "Undertow", { { 0.8f, 10.0f, 0.0f, 0.8f, 0.8f, 0.6f, 0.15f, 40.0f, 0.6f, 25.0f, 2800.0f, 1.0f, 0.8f }, 13 } },
        { "10,935 Metres", { { 1.0f, 20.0f, 0.05f, 0.25f, 1.0f, 0.8f, 0.1f, 180.0f, 0.8f, 20.0f, 1800.0f, 1.0f, 0.75f }, 15 } }
    };

    inline const ModePreset mnoj[20] =
    {
        { "Frost Window", { { 0.6f, 6.0f, 0.15f, 0.35f, 0.4f, 0.1f, 0.3f, 40.0f, 0.3f, 150.0f, 8000.0f, 1.0f, 0.8f }, 10 } },
        { "Empty Streetlight", { { 0.7f, 8.0f, 0.1f, 0.4f, 0.45f, 0.15f, 0.4f, 60.0f, 0.35f, 120.0f, 7000.0f, 1.0f, 0.8f }, 1 } },
        { "Snowfall", { { 0.85f, 11.0f, 0.25f, 0.45f, 0.35f, 0.05f, 0.1f, 70.0f, 0.25f, 200.0f, 9000.0f, 1.0f, 0.78f }, 10 } },
        { "Black Ice", { { 0.55f, 5.0f, 0.05f, 0.2f, 0.3f, 0.0f, 0.6f, 20.0f, 0.15f, 250.0f, 12000.0f, 0.9f, 0.8f }, 6 } },
        { "3 AM", { { 0.65f, 9.0f, 0.0f, 0.55f, 0.55f, 0.2f, 0.25f, 50.0f, 0.45f, 100.0f, 6000.0f, 1.0f, 0.8f }, 0 } },
        { "Old Letters", { { 0.5f, 6.0f, 0.05f, 0.6f, 0.6f, 0.25f, 0.3f, 35.0f, 0.5f, 90.0f, 5500.0f, 0.8f, 0.82f }, 0 } },
        { "Frozen Lake", { { 0.95f, 14.0f, 0.2f, 0.25f, 0.35f, 0.05f, 0.15f, 120.0f, 0.2f, 180.0f, 10000.0f, 1.0f, 0.75f }, 1 } },
        { "Last Train", { { 0.8f, 7.0f, 0.05f, 0.3f, 0.45f, 0.15f, 0.55f, 90.0f, 0.35f, 120.0f, 8000.0f, 1.0f, 0.8f }, 3 } },
        { "Breath Fog", { { 0.6f, 7.0f, 0.1f, 0.7f, 0.5f, 0.1f, 0.2f, 30.0f, 0.4f, 140.0f, 7000.0f, 1.0f, 0.8f }, 2 } },
        { "Cold Radiator", { { 0.4f, 3.5f, 0.0f, 0.4f, 0.55f, 0.35f, 0.5f, 10.0f, 0.55f, 80.0f, 6000.0f, 0.7f, 0.85f }, 4 } },
        { "Moon on Snow", { { 0.85f, 12.0f, 0.4f, 0.35f, 0.25f, 0.0f, 0.1f, 80.0f, 0.2f, 220.0f, 12000.0f, 1.0f, 0.75f }, 2 } },
        { "Lonely Piano", { { 0.7f, 8.0f, 0.1f, 0.3f, 0.4f, 0.1f, 0.35f, 45.0f, 0.35f, 130.0f, 8500.0f, 0.9f, 0.8f }, 1 } },
        { "Long Night", { { 1.0f, 18.0f, 0.15f, 0.4f, 0.5f, 0.15f, 0.05f, 150.0f, 0.35f, 120.0f, 7000.0f, 1.0f, 0.75f }, 1 } },
        { "Window Seat", { { 0.45f, 4.0f, 0.05f, 0.45f, 0.5f, 0.2f, 0.45f, 15.0f, 0.45f, 150.0f, 7000.0f, 0.8f, 0.85f }, 0 } },
        { "Silent Avenue", { { 0.9f, 10.0f, 0.05f, 0.3f, 0.45f, 0.1f, 0.6f, 180.0f, 0.35f, 150.0f, 8000.0f, 1.0f, 0.78f }, 3 } },
        { "Ice Crystals", { { 0.65f, 9.0f, 0.6f, 0.4f, 0.2f, 0.0f, 0.15f, 40.0f, 0.1f, 300.0f, 14000.0f, 1.0f, 0.75f }, 21 } },
        { "Blue Hour", { { 0.75f, 9.0f, 0.2f, 0.5f, 0.4f, 0.1f, 0.25f, 55.0f, 0.3f, 160.0f, 9000.0f, 1.0f, 0.8f }, 12 } },
        { "Insomnia", { { 0.6f, 8.0f, 0.1f, 0.85f, 0.55f, 0.2f, 0.2f, 35.0f, 0.45f, 110.0f, 6500.0f, 1.0f, 0.8f }, 13 } },
        { "Unanswered", { { 0.8f, 13.0f, 0.25f, 0.45f, 0.5f, 0.15f, 0.1f, 100.0f, 0.4f, 140.0f, 7500.0f, 1.0f, 0.78f }, 16 } },
        { "Thaw", { { 0.7f, 10.0f, 0.3f, 0.35f, 0.3f, 0.05f, 0.2f, 60.0f, 0.25f, 180.0f, 10000.0f, 1.0f, 0.8f }, 22 } }
    };

    inline const FullPreset experimental[10] =
    {
        { "Black Hole", { { { 1.0f, 20.0f, 0.3f, 0.45f, 0.6f, 0.0f, 0.1f, 100.0f, 0.2f, 150.0f, 15000.0f, 1.0f, 0.75f }, 1 }, { { 0.75f, 15.0f, 0.05f, 0.7f, 0.9f, 0.9f, 0.1f, 45.0f, 0.85f, 20.0f, 3000.0f, 0.9f, 0.75f }, 1 }, { { 1.0f, 20.0f, 0.35f, 0.3f, 0.2f, 0.1f, 0.0f, 150.0f, 0.3f, 110.0f, 12000.0f, 1.0f, 0.7f }, 1 }, { { 0.6f, 20.0f, 0.0f, 0.1f, 0.8f, 0.5f, 0.65f, 20.0f, 0.55f, 40.0f, 6000.0f, 0.8f, 0.8f }, 0 }, { { 1.0f, 20.0f, 0.0f, 0.25f, 0.85f, 0.65f, 0.1f, 80.0f, 0.6f, 25.0f, 2800.0f, 1.0f, 0.8f }, 3 }, { { 1.0f, 18.0f, 0.15f, 0.4f, 0.5f, 0.15f, 0.05f, 150.0f, 0.35f, 120.0f, 7000.0f, 1.0f, 0.75f }, 1 } },
          { true, true, true, true, true, true }, true, 0.5f, 0.5f, 0.65f },
        { "Tar Angel", { { { 0.8f, 12.0f, 0.85f, 0.5f, 0.0f, 0.0f, 0.05f, 60.0f, 0.1f, 250.0f, 18000.0f, 1.0f, 0.75f }, 1 }, { { 0.55f, 6.0f, 0.05f, 0.6f, 0.7f, 0.7f, 0.2f, 15.0f, 0.7f, 30.0f, 5000.0f, 0.8f, 0.85f }, 0 }, { { 0.9f, 10.0f, 0.15f, 0.35f, 0.25f, 0.2f, 0.05f, 60.0f, 0.4f, 80.0f, 10000.0f, 1.0f, 0.8f }, 1 }, { { 0.55f, 6.0f, 0.0f, 0.05f, 0.35f, 0.45f, 0.8f, 15.0f, 0.35f, 40.0f, 9000.0f, 0.8f, 0.8f }, 0 }, { { 0.6f, 6.0f, 0.0f, 0.1f, 0.85f, 0.8f, 0.4f, 20.0f, 0.7f, 20.0f, 2000.0f, 0.7f, 0.85f }, 0 }, { { 0.65f, 9.0f, 0.0f, 0.55f, 0.55f, 0.2f, 0.25f, 50.0f, 0.45f, 100.0f, 6000.0f, 1.0f, 0.8f }, 0 } },
          { true, true, false, false, false, false }, true, 0.283f, 0.125f, 0.45f },
        { "Metal Tunnel", { { { 0.25f, 3.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 30.0f, 0.0f, 200.0f, 20000.0f, 0.8f, 0.8f }, 3 }, { { 0.3f, 2.0f, 0.0f, 0.45f, 0.6f, 0.6f, 0.7f, 5.0f, 0.65f, 50.0f, 6000.0f, 0.6f, 0.9f }, 3 }, { { 0.8f, 8.0f, 0.05f, 0.3f, 0.35f, 0.3f, 0.1f, 45.0f, 0.45f, 70.0f, 8500.0f, 1.0f, 0.85f }, 0 }, { { 0.5f, 5.0f, 0.1f, 0.0f, 0.0f, 0.0f, 0.7f, 25.0f, 0.05f, 300.0f, 20000.0f, 0.9f, 0.75f }, 0 }, { { 0.7f, 9.0f, 0.0f, 0.2f, 0.7f, 0.6f, 0.55f, 35.0f, 0.6f, 30.0f, 3200.0f, 0.9f, 0.8f }, 0 }, { { 0.55f, 5.0f, 0.05f, 0.2f, 0.3f, 0.0f, 0.6f, 20.0f, 0.15f, 250.0f, 12000.0f, 0.9f, 0.8f }, 6 } },
          { true, false, false, false, false, false }, false, 0.5f, 0.5f, 0.4f },
        { "Underwater", { { { 0.45f, 4.0f, 0.3f, 0.65f, 0.0f, 0.0f, 0.25f, 20.0f, 0.25f, 180.0f, 15000.0f, 1.0f, 0.85f }, 0 }, { { 0.7f, 7.0f, 0.0f, 1.0f, 1.0f, 0.8f, 0.35f, 20.0f, 0.9f, 30.0f, 1500.0f, 0.9f, 0.8f }, 3 }, { { 0.8f, 11.0f, 0.0f, 0.5f, 0.45f, 0.4f, 0.05f, 40.0f, 0.55f, 50.0f, 7000.0f, 1.0f, 0.8f }, 0 }, { { 0.95f, 10.0f, 0.1f, 0.7f, 0.3f, 0.3f, 0.2f, 30.0f, 0.4f, 80.0f, 9000.0f, 1.0f, 0.75f }, 1 }, { { 0.95f, 15.0f, 0.2f, 0.8f, 0.6f, 0.4f, 0.1f, 90.0f, 0.4f, 40.0f, 5000.0f, 1.0f, 0.75f }, 12 }, { { 0.6f, 7.0f, 0.1f, 0.7f, 0.5f, 0.1f, 0.2f, 30.0f, 0.4f, 140.0f, 7000.0f, 1.0f, 0.8f }, 2 } },
          { false, true, false, false, true, false }, false, 0.5f, 0.5f, 0.55f },
        { "Shimmer Storm", { { { 0.75f, 14.0f, 1.0f, 0.8f, 0.0f, 0.0f, 0.1f, 45.0f, 0.1f, 220.0f, 18000.0f, 1.0f, 0.7f }, 2 }, { { 0.5f, 5.0f, 1.0f, 0.8f, 0.2f, 0.55f, 0.25f, 15.0f, 0.5f, 60.0f, 9000.0f, 1.0f, 0.85f }, 2 }, { { 0.9f, 14.0f, 1.0f, 0.8f, 0.15f, 0.1f, 0.05f, 80.0f, 0.3f, 150.0f, 13000.0f, 1.0f, 0.75f }, 2 }, { { 1.0f, 18.0f, 0.8f, 0.8f, 0.0f, 0.0f, 0.05f, 100.0f, 0.15f, 300.0f, 18000.0f, 1.0f, 0.7f }, 2 }, { { 0.85f, 13.0f, 1.0f, 0.8f, 0.5f, 0.2f, 0.1f, 70.0f, 0.3f, 50.0f, 7000.0f, 1.0f, 0.75f }, 8 }, { { 0.65f, 9.0f, 1.0f, 0.8f, 0.2f, 0.0f, 0.15f, 40.0f, 0.1f, 300.0f, 14000.0f, 1.0f, 0.75f }, 21 } },
          { true, true, true, true, true, true }, false, 0.5f, 0.5f, 0.5f },
        { "Dream Collapse", { { { 0.85f, 18.0f, 0.6f, 0.7f, 0.1f, 0.0f, 0.05f, 30.0f, 0.3f, 150.0f, 12000.0f, 1.0f, 0.8f }, 1 }, { { 0.4f, 3.5f, 0.0f, 1.0f, 0.5f, 0.4f, 0.35f, 10.0f, 0.6f, 60.0f, 7000.0f, 0.9f, 0.85f }, 0 }, { { 0.9f, 18.0f, 0.25f, 0.9f, 0.3f, 0.2f, 0.0f, 75.0f, 0.4f, 100.0f, 10000.0f, 1.0f, 0.8f }, 1 }, { { 0.7f, 6.0f, 0.25f, 0.6f, 0.2f, 0.2f, 0.3f, 35.0f, 0.35f, 120.0f, 13000.0f, 1.0f, 0.8f }, 1 }, { { 0.8f, 10.0f, 0.0f, 0.8f, 0.8f, 0.6f, 0.15f, 40.0f, 0.6f, 25.0f, 2800.0f, 1.0f, 0.8f }, 13 }, { { 0.6f, 8.0f, 0.1f, 0.85f, 0.55f, 0.2f, 0.2f, 35.0f, 0.45f, 110.0f, 6500.0f, 1.0f, 0.8f }, 13 } },
          { true, true, true, true, true, true }, true, 0.8f, 0.38f, 0.5f },
        { "Ghost Hall", { { { 0.9f, 10.0f, 0.3f, 0.3f, 0.05f, 0.0f, 0.8f, 250.0f, 0.25f, 600.0f, 14000.0f, 1.0f, 0.8f }, 1 }, { { 0.6f, 7.0f, 0.1f, 0.8f, 0.45f, 0.45f, 0.15f, 25.0f, 0.55f, 50.0f, 8000.0f, 1.0f, 0.8f }, 1 }, { { 1.0f, 17.0f, 0.15f, 0.25f, 0.2f, 0.15f, 0.8f, 250.0f, 0.3f, 600.0f, 12000.0f, 1.0f, 0.75f }, 1 }, { { 0.95f, 11.0f, 0.2f, 0.15f, 0.2f, 0.15f, 0.45f, 250.0f, 0.3f, 600.0f, 12000.0f, 1.0f, 0.8f }, 2 }, { { 1.0f, 17.0f, 0.1f, 0.25f, 0.65f, 0.45f, 0.35f, 100.0f, 0.45f, 25.0f, 4500.0f, 1.0f, 0.78f }, 2 }, { { 0.9f, 10.0f, 0.05f, 0.3f, 0.45f, 0.1f, 0.6f, 250.0f, 0.35f, 600.0f, 8000.0f, 1.0f, 0.78f }, 3 } },
          { true, false, true, false, false, true }, false, 0.5f, 0.5f, 0.4f },
        { "Binary Rain", { { { 0.0f, 1.5f, 0.5f, 0.3f, 0.0f, 0.0f, 1.0f, 0.0f, 0.15f, 150.0f, 16000.0f, 0.8f, 0.8f }, 3 }, { { 0.1f, 1.2f, 0.0f, 0.45f, 0.6f, 0.6f, 1.0f, 0.0f, 0.65f, 50.0f, 6000.0f, 0.6f, 0.9f }, 3 }, { { 0.85f, 10.0f, 0.2f, 0.6f, 0.25f, 0.15f, 0.05f, 150.0f, 0.35f, 200.0f, 12000.0f, 1.0f, 0.8f }, 3 }, { { 0.0f, 1.5f, 0.2f, 0.0f, 0.0f, 0.0f, 1.0f, 20.0f, 0.1f, 400.0f, 18000.0f, 0.9f, 0.8f }, 3 }, { { 0.8f, 9.0f, 0.0f, 0.05f, 0.55f, 0.3f, 0.7f, 200.0f, 0.35f, 60.0f, 6000.0f, 1.0f, 0.8f }, 10 }, { { 0.55f, 5.0f, 0.05f, 0.2f, 0.3f, 0.0f, 0.6f, 20.0f, 0.15f, 250.0f, 12000.0f, 0.9f, 0.8f }, 6 } },
          { true, true, false, true, false, false }, false, 0.5f, 0.5f, 0.35f },
        { "Event Horizon", { { { 1.0f, 20.0f, 0.5f, 0.4f, 0.4f, 0.0f, 0.2f, 80.0f, 0.2f, 180.0f, 16000.0f, 1.0f, 0.8f }, 1 }, { { 1.0f, 20.0f, 0.0f, 0.6f, 0.7f, 0.75f, 0.1f, 50.0f, 0.7f, 30.0f, 5000.0f, 1.0f, 0.75f }, 1 }, { { 1.0f, 20.0f, 0.3f, 0.3f, 0.4f, 0.1f, 0.0f, 100.0f, 0.3f, 120.0f, 12000.0f, 1.0f, 0.75f }, 1 }, { { 1.0f, 20.0f, 0.15f, 0.1f, 0.1f, 0.1f, 0.4f, 60.0f, 0.2f, 80.0f, 14000.0f, 1.0f, 0.75f }, 2 }, { { 1.0f, 20.0f, 0.0f, 0.1f, 0.95f, 1.0f, 0.2f, 250.0f, 0.75f, 20.0f, 1500.0f, 1.0f, 0.75f }, 3 }, { { 1.0f, 20.0f, 0.15f, 0.4f, 0.5f, 0.15f, 0.05f, 150.0f, 0.35f, 120.0f, 7000.0f, 1.0f, 0.75f }, 1 } },
          { true, true, true, true, true, true }, true, 0.5f, 0.5f, 0.7f },
        { "Glacier", { { { 0.65f, 9.0f, 0.5f, 0.4f, 0.0f, 0.0f, 0.1f, 25.0f, 0.05f, 300.0f, 20000.0f, 1.0f, 0.8f }, 1 }, { { 0.55f, 5.5f, 0.1f, 0.7f, 0.45f, 0.35f, 0.25f, 30.0f, 0.55f, 80.0f, 8000.0f, 1.0f, 0.85f }, 1 }, { { 0.95f, 20.0f, 0.6f, 0.0f, 0.0f, 0.0f, 0.15f, 70.0f, 0.0f, 100.0f, 20000.0f, 1.0f, 0.8f }, 2 }, { { 1.0f, 15.0f, 0.3f, 0.1f, 0.05f, 0.0f, 0.4f, 160.0f, 0.2f, 250.0f, 17000.0f, 1.0f, 0.75f }, 1 }, { { 0.75f, 12.0f, 0.05f, 0.15f, 0.75f, 0.45f, 0.15f, 45.0f, 0.55f, 40.0f, 3000.0f, 1.0f, 0.8f }, 19 }, { { 0.95f, 14.0f, 0.2f, 0.25f, 0.35f, 0.05f, 0.15f, 120.0f, 0.2f, 180.0f, 10000.0f, 1.0f, 0.75f }, 1 } },
          { false, false, true, false, false, true }, false, 0.5f, 0.5f, 0.5f }
    };

    inline const ModePreset* const modeTables[numEngines] = { angelic, hazy, cloudy, wonders, ocean, mnoj };

    constexpr int numPerMode = 20;
    constexpr int numExperimental = 10;
    constexpr int numPresets = numEngines * numPerMode + numExperimental;   // 130

    // index 0..129 -> category 0..6 (Angelic, Hazy, Cloudy, Wonders, Deep Ocean, M/N/O/J, Experimental)
    inline int categoryOf (int index) { return juce::jlimit (0, numEngines, index / numPerMode); }

    inline juce::String nameOf (int index)
    {
        if (index < 0 || index >= numPresets) return {};
        const int cat = categoryOf (index), i = index - cat * numPerMode;
        if (cat < numEngines) return modeTables[cat][i].name;
        return experimental[i].name;
    }

    namespace detail
    {
        inline void set (juce::AudioProcessorValueTreeState& s, const juce::String& id, float value)
        {
            if (auto* p = s.getParameter (id))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->convertTo0to1 (value));
                p->endChangeGesture();
            }
        }

        inline void setEngine (juce::AudioProcessorValueTreeState& s, int engine, const EngineValues& e)
        {
            const juce::String pre = juce::String (prefixes[engine]) + "_";
            for (int k = 0; k < 13; ++k)
                set (s, pre + paramKeys[k], e.v[k]);
            set (s, pre + "shape", (float) e.shape);
            set (s, pre + "hold", 0.0f);   // a preset never starts frozen
        }
    }

    // Call on the message thread. A reverb preset sets that reverb and plays it on its own
    // (the others keep their settings but are switched off, Blend off);
    // experimental presets set all six reverbs, Blend and Mix.
    inline void apply (juce::AudioProcessorValueTreeState& s, int index)
    {
        if (index < 0 || index >= numPresets) return;
        const int cat = categoryOf (index), i = index - cat * numPerMode;

        if (cat < numEngines)
        {
            const ModePreset& p = modeTables[cat][i];
            detail::setEngine (s, cat, p.e);
            for (int e = 0; e < numEngines; ++e)   // play this reverb on its own, as the preset was designed
                detail::set (s, juce::String (prefixes[e]) + "_on", e == cat ? 1.0f : 0.0f);
            detail::set (s, "blend", 0.0f);
        }
        else
        {
            const FullPreset& p = experimental[i];
            for (int e = 0; e < numEngines; ++e)
            {
                detail::setEngine (s, e, p.e[e]);
                detail::set (s, juce::String (prefixes[e]) + "_on", p.on[e] ? 1.0f : 0.0f);
            }
            detail::set (s, "blend_x", p.blendX);
            detail::set (s, "blend_y", p.blendY);
            detail::set (s, "blend", p.blendOn ? 1.0f : 0.0f);
            detail::set (s, "mix", p.mix);
        }

        s.state.setProperty ("presetIndex", index, nullptr);   // remembered with the session
    }
}
