#include "PluginEditor.h"

static_assert (TarPresets::numEngines == numEngines, "Presets.h and the processor must agree on the number of reverbs");

namespace
{
    const char* prefixes[numEngines]    = { "a", "h", "c", "w", "d", "m" };
    const char* reverbNames[numEngines] = { "ANGELIC", "HAZY", "CLOUDY", "WONDERS", "DEEP OCEAN", "M/N/O/J" };
    const char* reverbFullNames[numEngines] = { "Angelic", "Hazy", "Cloudy", "Wonders of the World",
                                                "Deepest Point of the Ocean", "Melancholic Night of January" };
    const char* paramKeys[13]   = { "size", "decay", "shimmer", "modulation", "darkness", "mud", "raum",
                                    "predelay", "damping", "lowcut", "highcut", "width", "level" };
    const char* knobNames[14]   = { "SIZE", "DECAY", "SHIMMER", "MODULATION", "DARKNESS", "MUD", "RAUM",
                                    "PRE-DELAY", "DAMPING", "LOW CUT", "HIGH CUT", "WIDTH", "LEVEL", "MIX" };

    // pale gold, warm amber, sky blue, jade, abyss teal, winter violet
    const juce::Colour* const reverbColours = kReverbColours;
    const juce::Colour darkRed  { 0xff8b1a1a };
    const juce::Colour mixColour { 0xffe4e6ea };
}

SimpleVerbEditor::SimpleVerbEditor (SimpleVerbProcessor& p)
    : juce::AudioProcessorEditor (&p), processor (p), blendPad (p.apvts),
      eqGraph (p.apvts,
               [&p] (float* dest, int n) { return p.readAnalyser (dest, n); },
               [&p] { return p.getSampleRate(); })
{
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];

        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
        k.slider.setLookAndFeel (&lnf);
        k.slider.setColour (juce::Slider::rotarySliderFillColourId, mixColour);
        k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe4e6ea));
        k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (k.slider);

        k.label.setText (knobNames[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        k.label.setColour (juce::Label::textColourId, juce::Colour (0xffa9adb5));
        addAndMakeVisible (k.label);
    }

    // the shared Mix knob never changes its parameter
    knobs[13].attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, "mix", knobs[13].slider);

    for (size_t r = 0; r < (size_t) numEngines; ++r)
    {
        auto& nb = nameButtons[r];
        nb.setButtonText (reverbNames[r]);
        nb.setClickingTogglesState (true);
        nb.setRadioGroupId (1001);
        nb.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3d44));
        nb.setColour (juce::TextButton::buttonOnColourId, reverbColours[r]);
        nb.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffc9ccd2));
        nb.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff14161d));
        nb.setTooltip (reverbFullNames[r]);
        nb.onClick = [this, r] { selectReverb ((int) r); };
        addAndMakeVisible (nb);

        auto& ob = onButtons[r];
        ob.setButtonText ("ON");
        ob.getProperties().set ("binary", true);   // drawn as ASCII binary
        ob.setTooltip ("On");
        ob.setLookAndFeel (&lnf);
        ob.setClickingTogglesState (true);
        ob.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3d44));
        ob.setColour (juce::TextButton::buttonOnColourId, reverbColours[r]);
        ob.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffc9ccd2));
        ob.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff14161d));
        addAndMakeVisible (ob);
        onAttachments[r] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, juce::String (prefixes[r]) + "_on", ob);

        auto& hb = holdButtons[r];
        hb.setButtonText ("HOLD");
        hb.getProperties().set ("binary", true);   // drawn as ASCII binary
        hb.setTooltip ("Hold");
        hb.setLookAndFeel (&lnf);
        hb.setClickingTogglesState (true);
        hb.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3d44));
        hb.setColour (juce::TextButton::buttonOnColourId, darkRed);
        hb.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffc9ccd2));
        hb.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible (hb);
        holdAttachments[r] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, juce::String (prefixes[r]) + "_hold", hb);
    }

    // Geometry: 29 room shapes that Size scales
    geometryLabel.setText ("GEOMETRY  (" + juce::String (TarShapes::numShapes) + " shapes, Size scales them)", juce::dontSendNotification);
    geometryLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    geometryLabel.setColour (juce::Label::textColourId, juce::Colour (0xffa9adb5));
    addAndMakeVisible (geometryLabel);

    shapePicker.setLookAndFeel (&lnf);
    shapePicker.onPick = [this] (int k) { setShape (k); };
    addAndMakeVisible (shapePicker);
    for (auto* b : { &prevShape, &nextShape })
    {
        b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3d44));
        b->setColour (juce::TextButton::textColourOffId, juce::Colour (0xffc9ccd2));
        addAndMakeVisible (*b);
    }
    prevShape.onClick = [this] { setShape ((shapePicker.getShape() + TarShapes::numShapes - 1) % TarShapes::numShapes); };
    nextShape.onClick = [this] { setShape ((shapePicker.getShape() + 1) % TarShapes::numShapes); };

    // Presets: 20 per reverb + 10 experimental, grouped in the menu
    presetBox.setLookAndFeel (&lnf);
    presetBox.setTextWhenNothingSelected ("PRESETS");
    for (int cat = 0; cat <= numEngines; ++cat)
    {
        presetBox.addSectionHeading (TarPresets::categoryNames[cat]);
        const int count = cat < numEngines ? TarPresets::numPerMode : TarPresets::numExperimental;
        for (int i = 0; i < count; ++i)
        {
            const int index = cat * TarPresets::numPerMode + i;
            presetBox.addItem (TarPresets::nameOf (index), index + 1);
        }
    }
    presetBox.onChange = [this] { choosePreset (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    for (auto* b : { &prevPreset, &nextPreset })
    {
        b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3d44));
        b->setColour (juce::TextButton::textColourOffId, juce::Colour (0xffc9ccd2));
        addAndMakeVisible (*b);
    }
    prevPreset.onClick = [this] { stepPreset (-1); };
    nextPreset.onClick = [this] { stepPreset (+1); };

    // show the last preset chosen in this session, without re-applying it
    const int savedPreset = (int) processor.apvts.state.getProperty ("presetIndex", -1);
    if (savedPreset >= 0 && savedPreset < TarPresets::numPresets)
        presetBox.setSelectedId (savedPreset + 1, juce::dontSendNotification);

    // Blend: button + hexagon pad in the middle of the header
    blendButton.setButtonText ("BLEND");
    blendButton.setClickingTogglesState (true);
    blendButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3d44));
    blendButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe4e6ea));
    blendButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffc9ccd2));
    blendButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff14161d));
    addAndMakeVisible (blendButton);
    blendButtonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "blend", blendButton);

    addAndMakeVisible (blendPad);

    // while Blend is on the pad decides what you hear, so the On switches are greyed out
    blendStateAttachment = std::make_unique<juce::ParameterAttachment> (
        *processor.apvts.getParameter ("blend"),
        [this] (float v)
        {
            const bool on = v > 0.5f;
            blendPad.setBlendOn (on);
            for (auto& b : onButtons)
                b.setEnabled (! on);
        });
    blendStateAttachment->sendInitialUpdate();

    selectReverb (0);
    // ---- reverb EQ: graph in the centre, band controls under it
    addAndMakeVisible (eqGraph);
    eqGraph.onBandSelected = [this] (int b) { selectBand (b); };

    eqOnButton.setClickingTogglesState (true);
    eqOnButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3d44));
    eqOnButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe4e6ea));
    eqOnButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffc9ccd2));
    eqOnButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff14161d));
    eqOnButton.setTooltip ("Reverb EQ on/off");
    addAndMakeVisible (eqOnButton);
    eqOnAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "eq_on", eqOnButton);

    eqFlatButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3d44));
    eqFlatButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffc9ccd2));
    eqFlatButton.setTooltip ("Put every band back to 0 dB");
    eqFlatButton.onClick = [this] { flattenEq(); };
    addAndMakeVisible (eqFlatButton);

    for (int b = 0; b < TarEq::numBands; ++b)
    {
        auto& bb = bandButtons[(size_t) b];
        bb.setButtonText (juce::String (b + 1));
        bb.setRadioGroupId (2);
        bb.setClickingTogglesState (true);
        bb.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3d44));
        bb.setColour (juce::TextButton::buttonOnColourId, EqGraph::bandColour (b));
        bb.setColour (juce::TextButton::textColourOffId, EqGraph::bandColour (b));
        bb.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff14161d));
        bb.setTooltip (juce::String ("Band ") + juce::String (b + 1) + ": " + juce::String (TarEq::typeName[(int) TarEq::bandType[b]]).toLowerCase());
        bb.onClick = [this, b] { eqGraph.selectBand (b); };
        addAndMakeVisible (bb);
    }

    bandLabel.setJustificationType (juce::Justification::centredLeft);
    bandLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (bandLabel);

    const char* bandKnobNames[3] = { "FREQ", "GAIN", "Q" };
    for (size_t i = 0; i < bandKnobs.size(); ++i)
    {
        auto& k = bandKnobs[i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 66, 18);
        k.slider.setLookAndFeel (&lnf);
        k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe4e6ea));
        k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (k.slider);
        k.label.setText (bandKnobNames[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centredLeft);
        k.label.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        k.label.setColour (juce::Label::textColourId, juce::Colour (0xffa9adb5));
        addAndMakeVisible (k.label);
    }
    bandKnobs[2].slider.setTooltip ("Q (width): scroll over a node on the graph to change it too");
    selectBand (1);

    setSize (1160, 620);
}

SimpleVerbEditor::~SimpleVerbEditor()
{
    presetBox.setLookAndFeel (nullptr);
    shapePicker.setLookAndFeel (nullptr);
    for (auto& k : bandKnobs)
        k.slider.setLookAndFeel (nullptr);
    for (size_t r = 0; r < (size_t) numEngines; ++r)
    {
        onButtons[r].setLookAndFeel (nullptr);
        holdButtons[r].setLookAndFeel (nullptr);
    }
    for (auto& k : knobs)
        k.slider.setLookAndFeel (nullptr);
}

// Point the 13 per-reverb knobs at the chosen reverb's parameters
void SimpleVerbEditor::selectReverb (int index)
{
    selected = index;
    nameButtons[(size_t) index].setToggleState (true, juce::dontSendNotification);

    for (size_t k = 0; k < 13; ++k)
    {
        auto& kn = knobs[k];
        kn.attachment.reset();   // detach from the previous reverb first
        kn.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, juce::String (prefixes[index]) + "_" + paramKeys[k], kn.slider);
        kn.slider.setColour (juce::Slider::rotarySliderFillColourId, reverbColours[index]);
        kn.slider.repaint();
    }

    // the Geometry picker follows the selected reverb
    shapePicker.setAccent (reverbColours[index]);
    // and the spectrum takes its colour
    eqGraph.setAccent (reverbColours[index]);

    shapeAttachment.reset();
    shapeAttachment = std::make_unique<juce::ParameterAttachment> (
        *processor.apvts.getParameter (juce::String (prefixes[index]) + "_shape"),
        [this] (float v)
        {
            shapePicker.setShape (juce::roundToInt (v));
        });
    shapeAttachment->sendInitialUpdate();
}

void SimpleVerbEditor::choosePreset (int index)
{
    if (index < 0 || index >= TarPresets::numPresets)
        return;

    TarPresets::apply (processor.apvts, index);

    // a reverb preset jumps to that reverb so its knobs are on screen
    const int cat = TarPresets::categoryOf (index);
    if (cat < numEngines)
        selectReverb (cat);
}

void SimpleVerbEditor::stepPreset (int delta)
{
    const int current = presetBox.getSelectedId() - 1;   // -1 when nothing chosen yet
    const int next = current < 0 ? (delta > 0 ? 0 : TarPresets::numPresets - 1)
                                 : (current + delta + TarPresets::numPresets) % TarPresets::numPresets;
    presetBox.setSelectedId (next + 1, juce::sendNotificationSync);
}

void SimpleVerbEditor::setShape (int index)
{
    if (shapeAttachment != nullptr)
        shapeAttachment->setValueAsCompleteGesture ((float) index);
}

// Point the three band knobs at one EQ band (called when a node or band button is picked)
void SimpleVerbEditor::selectBand (int band)
{
    selectedBand = juce::jlimit (0, TarEq::numBands - 1, band);
    bandButtons[(size_t) selectedBand].setToggleState (true, juce::dontSendNotification);
    bandLabel.setText ("BAND " + juce::String (selectedBand + 1) + "  " + TarEq::typeName[(int) TarEq::bandType[selectedBand]],
                       juce::dontSendNotification);
    bandLabel.setColour (juce::Label::textColourId, EqGraph::bandColour (selectedBand));

    const char* keys[3] = { "freq", "gain", "q" };
    for (size_t i = 0; i < bandKnobs.size(); ++i)
    {
        auto& k = bandKnobs[i];
        k.attachment.reset();
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, TarEq::paramId (selectedBand, keys[i]), k.slider);
        k.slider.setColour (juce::Slider::rotarySliderFillColourId, EqGraph::bandColour (selectedBand));
        k.slider.repaint();
    }
    if (eqGraph.getSelectedBand() != selectedBand)
        eqGraph.selectBand (selectedBand);
}

// FLAT: every band back to 0 dB (frequencies and Q are kept)
void SimpleVerbEditor::flattenEq()
{
    for (int b = 0; b < TarEq::numBands; ++b)
        if (auto* p = processor.apvts.getParameter (TarEq::paramId (b, "gain")))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
            p->endChangeGesture();
        }
}

void SimpleVerbEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff303236), 0.0f, 0.0f,
                                             juce::Colour (0xff222326), 0.0f, (float) getHeight(), false));
    g.fillAll();

    // "TAR PIT" in ASCII, bottom right: hexadecimal on top, binary below
    auto tarPitArea = tarPitBox;
    g.setColour (juce::Colour (0xffa9adb5));
    g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
    // (it has its own spot: the last row of the right-hand knob block; the binary is two letters per line)
    const char* lines[] = { "54 41 52 20 50 49 54", "01010100 01000001", "01010010 00100000", "01010000 01001001", "01010100" };
    for (auto* line : lines)
        g.drawText (line, tarPitArea.removeFromTop (15), juce::Justification::centred);
}

void SimpleVerbEditor::resized()
{
    // top left: Angelic / Hazy / Cloudy / Wonders / Deep Ocean / M/N/O/J, each with its own On and Hold
    const int bw = 96, gap = 6;
    for (size_t r = 0; r < (size_t) numEngines; ++r)
    {
        const int x = 20 + (int) r * (bw + gap);
        nameButtons[r].setBounds (x, 14, bw, 30);
        onButtons[r].setBounds (x, 48, 46, 36);         // tall enough for the binary labels
        holdButtons[r].setBounds (x + 50, 48, 46, 36);
    }

    // top right: Geometry label, shape picker with < > buttons
    const int gw = 82, gg = 6, gx = getWidth() - 20 - (4 * gw + 3 * gg);
    geometryLabel.setBounds (gx, 10, 4 * gw + 3 * gg, 20);
    prevShape.setBounds (gx, 34, 30, 32);
    shapePicker.setBounds (gx + 34, 34, 4 * gw + 3 * gg - 68, 32);
    nextShape.setBounds (gx + 4 * gw + 3 * gg - 30, 34, 30, 32);

    // preset browser under the Geometry row
    const int pw = 4 * gw + 3 * gg;
    prevPreset.setBounds (gx, 72, 30, 26);
    presetBox.setBounds (gx + 34, 72, pw - 68, 26);
    nextPreset.setBounds (gx + pw - 30, 72, 30, 26);

    // middle (between the reverb buttons and Geometry): Blend button with the hexagon pad under it
    const int leftEnd = 20 + numEngines * (bw + gap) - gap;
    const int cx = (leftEnd + gx) / 2;
    blendButton.setBounds (cx - 50, 10, 100, 26);
    blendPad.setBounds (cx - 62, 36, 124, 100);

    // ---- body, under the header: knobs | EQ graph | knobs
    auto body = getLocalBounds().reduced (20).withTrimmedTop (126);   // header: reverb buttons, Blend, Geometry, presets
    const int cellW = 90, rows = 4;
    auto leftBlock  = body.removeFromLeft (2 * cellW);
    auto rightBlock = body.removeFromRight (2 * cellW);
    body.reduce (16, 0);
    const int cellH = leftBlock.getHeight() / rows;

    auto place = [&] (Knob& k, juce::Rectangle<int> block, int col, int row)
    {
        auto cell = juce::Rectangle<int> (block.getX() + col * cellW, block.getY() + row * cellH, cellW, cellH);
        k.label.setBounds (cell.removeFromTop (18));
        k.slider.setBounds (cell.reduced (4, 2));
    };
    // left: the room (Size, Decay, Pre-Delay, Raum, Shimmer, Modulation, Width, Damping)
    const int leftKnobs[8]  = { 0, 1, 7, 6, 2, 3, 11, 8 };
    // right: tone and output (Darkness, Mud, Low Cut, High Cut, Level, Mix); "TAR PIT" fills the last row
    const int rightKnobs[6] = { 4, 5, 9, 10, 12, 13 };
    for (int i = 0; i < 8; ++i) place (knobs[(size_t) leftKnobs[i]], leftBlock, i % 2, i / 2);
    for (int i = 0; i < 6; ++i) place (knobs[(size_t) rightKnobs[i]], rightBlock, i % 2, i / 2);
    tarPitBox = juce::Rectangle<int> (rightBlock.getX(), rightBlock.getY() + 3 * cellH + 14, rightBlock.getWidth(), cellH - 14);

    // centre: the EQ graph, with the band strip under it
    auto strip = body.removeFromBottom (58);
    eqGraph.setBounds (body.withTrimmedBottom (6));
    auto row = strip.withTrimmedTop (16).withHeight (28);
    eqOnButton.setBounds (row.removeFromLeft (44));
    row.removeFromLeft (6);
    eqFlatButton.setBounds (row.removeFromLeft (52));
    row.removeFromLeft (14);
    for (auto& bb : bandButtons) { bb.setBounds (row.removeFromLeft (28)); row.removeFromLeft (4); }
    row.removeFromLeft (8);
    bandLabel.setBounds (row.removeFromLeft (128));
    const int knobCellW = row.getWidth() / (int) bandKnobs.size();   // share what is left equally
    for (auto& k : bandKnobs)
    {
        auto cell = strip.withX (row.getX()).withWidth (knobCellW);
        row.removeFromLeft (knobCellW);
        k.label.setBounds (cell.removeFromTop (14).withTrimmedLeft (6));
        k.slider.setBounds (cell);   // small knob on the left, value to its right
    }
}
