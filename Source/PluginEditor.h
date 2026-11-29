#pragma once
#include "PluginProcessor.h"
#include "Presets.h"
#include "Shapes.h"
#include <array>
#include <memory>
#include "EqGraph.h"

// pale gold (Angelic), warm amber (Hazy), sky blue (Cloudy), jade (Wonders of the World),
// abyss teal (Deepest Point of the Ocean), winter violet (Melancholic Night of January)
inline const juce::Colour kReverbColours[numEngines] = { juce::Colour (0xfff2e2a6), juce::Colour (0xffd08a5a),
                                                         juce::Colour (0xff8fb8e0), juce::Colour (0xff7cc9a0),
                                                         juce::Colour (0xff3fa7b5), juce::Colour (0xffb48ee0) };

// Blend pad: drag the dot to blend the six reverbs, which sit on the corners of a hexagon
// (Angelic at the top, then clockwise Cloudy, Wonders, Deep Ocean at the bottom, M/N/O/J, Hazy).
class BlendPad : public juce::Component
{
public:
    explicit BlendPad (juce::AudioProcessorValueTreeState& state)
        : xAttach (*state.getParameter ("blend_x"), [this] (float v) { px = v; repaint(); }),
          yAttach (*state.getParameter ("blend_y"), [this] (float v) { py = v; repaint(); })
    {
        xAttach.sendInitialUpdate();
        yAttach.sendInitialUpdate();
    }

    void setBlendOn (bool on)
    {
        setAlpha (on ? 1.0f : 0.45f);
        repaint();
    }

    // the square the hexagon is drawn in (a square keeps the hexagon regular)
    juce::Rectangle<float> padArea() const
    {
        const float side = juce::jmin ((float) getWidth() - 32.0f, (float) getHeight() - 12.0f);
        return juce::Rectangle<float> (side, side).withCentre (getLocalBounds().toFloat().getCentre());
    }

    void paint (juce::Graphics& g) override
    {
        const auto pad = padArea();
        auto at = [&pad] (float x, float y) { return juce::Point<float> (pad.getX() + x * pad.getWidth(), pad.getY() + y * pad.getHeight()); };

        juce::Point<float> corner[numEngines];
        for (int i = 0; i < numEngines; ++i)
            corner[i] = at (blendVertexX[i], blendVertexY[i]);

        // hexagon, going round the corners in order (A, C, W, D, M, H)
        const int ring[numEngines] = { 0, 2, 3, 4, 5, 1 };
        juce::Path hex;
        for (int k = 0; k < numEngines; ++k)
            k == 0 ? hex.startNewSubPath (corner[ring[k]]) : hex.lineTo (corner[ring[k]]);
        hex.closeSubPath();
        g.setColour (juce::Colour (0xff1b1d21));
        g.fillPath (hex);
        g.setColour (juce::Colour (0xff4a4d54));
        g.strokePath (hex, juce::PathStrokeType (1.5f));

        const auto w = blendWeights (px, py);
        const auto handle = at (px, py);

        // a thread from the handle to each reverb, as strong as that reverb's share
        for (int i = 0; i < numEngines; ++i)
        {
            g.setColour (kReverbColours[i].withAlpha (juce::jlimit (0.0f, 1.0f, w[(size_t) i] * 1.6f)));
            g.drawLine ({ handle, corner[i] }, 1.2f);
        }

        const char* tags[numEngines] = { "A", "H", "C", "W", "D", "M" };
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        for (int i = 0; i < numEngines; ++i)
        {
            g.setColour (kReverbColours[i]);
            g.fillEllipse (corner[i].x - 4.0f, corner[i].y - 4.0f, 8.0f, 8.0f);
            // the letter sits beside its corner, on the outside (top and bottom corners: to the right)
            const float dir = corner[i].x < pad.getCentreX() - 1.0f ? -1.0f : 1.0f;
            g.drawText (tags[i], juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ corner[i].x + dir * 11.0f, corner[i].y }),
                        juce::Justification::centred, false);
        }

        // the handle takes the colour of the mix it represents
        float cr = 0.0f, cg = 0.0f, cb = 0.0f;
        for (int i = 0; i < numEngines; ++i)
        {
            cr += w[(size_t) i] * kReverbColours[i].getFloatRed();
            cg += w[(size_t) i] * kReverbColours[i].getFloatGreen();
            cb += w[(size_t) i] * kReverbColours[i].getFloatBlue();
        }
        g.setColour (juce::Colour::fromFloatRGBA (cr, cg, cb, 1.0f));
        g.fillEllipse (handle.x - 6.0f, handle.y - 6.0f, 12.0f, 12.0f);
        g.setColour (juce::Colours::white);
        g.drawEllipse (handle.x - 6.0f, handle.y - 6.0f, 12.0f, 12.0f, 1.5f);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        xAttach.beginGesture();
        yAttach.beginGesture();
        dragTo (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { dragTo (e); }
    void mouseUp (const juce::MouseEvent&) override
    {
        xAttach.endGesture();
        yAttach.endGesture();
    }

private:
    void dragTo (const juce::MouseEvent& e)
    {
        const auto pad = padArea();
        xAttach.setValueAsPartOfGesture (juce::jlimit (0.0f, 1.0f, (e.position.x - pad.getX()) / pad.getWidth()));
        yAttach.setValueAsPartOfGesture (juce::jlimit (0.0f, 1.0f, (e.position.y - pad.getY()) / pad.getHeight()));
    }

    float px = 0.5f, py = 0.5f;
    juce::ParameterAttachment xAttach, yAttach;
};

// Geometry picker: shows the current shape's icon and name; click it for the full list,
// grouped by family, with an icon beside every shape.
class ShapePicker : public juce::Component
{
public:
    std::function<void (int)> onPick;

    void setShape (int index)      { current = juce::jlimit (0, TarShapes::numShapes - 1, index); repaint(); }
    int getShape() const           { return current; }
    void setAccent (juce::Colour c) { accent = c; repaint(); }

    static juce::Path iconPath (int index)
    {
        return juce::Drawable::parseSVGPath (TarShapes::shapes[juce::jlimit (0, TarShapes::numShapes - 1, index)].icon);
    }

    static std::unique_ptr<juce::Drawable> makeIcon (int index, juce::Colour colour)
    {
        auto d = std::make_unique<juce::DrawablePath>();
        d->setPath (iconPath (index));
        d->setFill (juce::FillType (juce::Colours::transparentBlack));
        d->setStrokeFill (juce::FillType (colour));
        d->setStrokeType (juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        return d;
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff3a3d44));
        g.fillRoundedRectangle (r, 5.0f);

        // icon in a square on the left
        auto iconBox = r.removeFromLeft (r.getHeight()).reduced (4.0f);
        auto path = iconPath (current);
        path.applyTransform (path.getTransformToScaleToFit (iconBox, true));
        g.setColour (accent);
        g.strokePath (path, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // name, family and a small arrow
        auto arrow = r.removeFromRight (18.0f);
        g.setColour (juce::Colour (0xffe4e6ea));
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (juce::String (TarShapes::shapes[current].name).toUpperCase(), r.removeFromTop (r.getHeight() * 0.58f).withTrimmedLeft (4.0f),
                    juce::Justification::bottomLeft, true);
        g.setColour (juce::Colour (0xff8a8f98));
        g.setFont (juce::FontOptions (10.0f));
        g.drawText (TarShapes::categoryNames[TarShapes::shapes[current].category], r.withTrimmedLeft (4.0f), juce::Justification::topLeft, true);
        juce::Path tri;
        const auto c = arrow.getCentre();
        tri.addTriangle (c.x - 4.0f, c.y - 2.0f, c.x + 4.0f, c.y - 2.0f, c.x, c.y + 3.0f);
        g.setColour (juce::Colour (0xffc9ccd2));
        g.fillPath (tri);
    }

    void mouseDown (const juce::MouseEvent&) override { showList(); }

    // the full list: one section per family, an icon beside every shape, the current one ticked
    juce::PopupMenu buildMenu()
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&getLookAndFeel());
        int lastCategory = -1;
        for (int i = 0; i < TarShapes::numShapes; ++i)
        {
            const auto& sh = TarShapes::shapes[i];
            if (sh.category != lastCategory)
            {
                if (sh.category == 2 || sh.category == 4)   // three columns: Classic+Solids | Curved | Fractals+Conjectures
                    menu.addColumnBreak();
                menu.addSectionHeader (TarShapes::categoryNames[sh.category]);
                lastCategory = sh.category;
            }
            juce::PopupMenu::Item item (sh.name);
            item.itemID = i + 1;
            item.isTicked = (i == current);
            item.image = makeIcon (i, accent);
            menu.addItem (std::move (item));
        }
        return menu;
    }

    void showList()
    {
        auto menu = buildMenu();
        juce::Component::SafePointer<ShapePicker> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withStandardItemHeight (26),
                            [safe] (int result)
                            {
                                if (safe != nullptr && result > 0 && safe->onPick)
                                    safe->onPick (result - 1);
                            });
    }

private:
    int current = 0;
    juce::Colour accent { 0xfff2e2a6 };
};

class KnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    // the 8-bit ASCII code of each letter, one letter per line ("ON" -> 01001111 / 01001110)
    static juce::StringArray toBinaryLines (const juce::String& text)
    {
        juce::StringArray lines;
        for (auto c : text)
        {
            juce::String bits;
            for (int b = 7; b >= 0; --b)
                bits << (((int) c >> b) & 1);
            lines.add (bits);
        }
        return lines;
    }

    // buttons marked "binary" (On and Hold) show their label in binary, stacked like the "tar" on the knobs
    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool isHighlighted, bool isDown) override
    {
        if (! (bool) button.getProperties()["binary"])
        {
            LookAndFeel_V4::drawButtonText (g, button, isHighlighted, isDown);
            return;
        }

        const auto lines = toBinaryLines (button.getButtonText());
        const auto area = button.getLocalBounds().toFloat().reduced (2.0f, 2.0f);
        // one size for every binary button: HOLD's four lines must fit the height, eight digits the width
        const float fontH = juce::jmin (area.getHeight() / (4.0f * 1.04f), area.getWidth() / (8.0f * 0.62f));
        const float lineH = fontH * 1.04f;

        g.setColour (button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId
                                                                : juce::TextButton::textColourOffId)
                         .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), fontH, juce::Font::bold));
        const float top = area.getCentreY() - lineH * (float) lines.size() * 0.5f;
        for (int i = 0; i < lines.size(); ++i)
            g.drawText (lines[i], juce::Rectangle<float> (area.getX(), top + lineH * (float) i, area.getWidth(), lineH),
                        juce::Justification::centred, false);
    }

    KnobLookAndFeel()
    {
        // dark theme for the preset menu and its pop-up list
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff3a3d44));
        setColour (juce::ComboBox::textColourId, juce::Colour (0xffe4e6ea));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff4a4d54));
        setColour (juce::ComboBox::arrowColourId, juce::Colour (0xffc9ccd2));
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1f2023));
        setColour (juce::PopupMenu::textColourId, juce::Colour (0xffe4e6ea));
        setColour (juce::PopupMenu::headerTextColourId, juce::Colour (0xffa9adb5));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff8b1a1a));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float arcR = radius - 6.0f;   // leaves room for the tick ring outside the arc
        const float angle = startAngle + sliderPos * (endAngle - startAngle);
        const juce::PathStrokeType stroke (2.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt);   // crisp, square ends

        // fine tick ring: 21 ticks, every fifth one longer
        for (int t = 0; t <= 20; ++t)
        {
            const float a = startAngle + (endAngle - startAngle) * (float) t / 20.0f;
            const float r0 = arcR + 3.0f, r1 = arcR + (t % 5 == 0 ? 6.5f : 4.8f);
            g.setColour (a <= angle + 1.0e-4f ? juce::Colour (0xffb6bac2) : juce::Colour (0xff53575f));
            g.drawLine (centre.x + r0 * std::sin (a), centre.y - r0 * std::cos (a),
                        centre.x + r1 * std::sin (a), centre.y - r1 * std::cos (a), 1.0f);
        }

        // track + coloured value arc (colour follows the selected reverb)
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff3a3d44));
        g.strokePath (track, stroke);

        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
        g.strokePath (value, stroke);

        // knob body: solid black (#000000)
        const float bodyR = arcR - 6.0f;
        if (bodyR < 6.0f)   // too small to draw the body safely
            return;
        const auto body = juce::Rectangle<float> (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (juce::Colour (0xff000000));
        g.fillEllipse (body);

        // sharp needle pointer on the bevel, pointing outwards
        juce::Path needle;
        const float tip = -bodyR - 1.0f, base = -bodyR + bodyR * 0.3f;
        needle.addTriangle (0.0f, tip, -1.7f, base, 1.7f, base);
        g.setColour (juce::Colour (0xfff4f4f6));
        g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (centre));
    }
};

class SimpleVerbEditor : public juce::AudioProcessorEditor
{
public:
    explicit SimpleVerbEditor (SimpleVerbProcessor&);
    ~SimpleVerbEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void selectReverb (int index);

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    SimpleVerbProcessor& processor;
    KnobLookAndFeel lnf;

    // 13 per-reverb knobs (rebound when you pick a reverb) + the shared Mix knob
    std::array<Knob, 14> knobs;

    // top-left: one column per reverb (select button, On switch, Hold switch)
    std::array<juce::TextButton, numEngines> nameButtons, onButtons, holdButtons;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, numEngines> onAttachments, holdAttachments;
    int selected = 0;

    // top right: Geometry (room shape) for the selected reverb
    void setShape (int index);
    juce::Label geometryLabel;
    ShapePicker shapePicker;
    juce::TextButton prevShape { "<" }, nextShape { ">" };
    std::unique_ptr<juce::ParameterAttachment> shapeAttachment;

    // top right, under Geometry: preset browser
    void choosePreset (int index);
    void stepPreset (int delta);
    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    juce::ComboBox presetBox;

    // middle: the Blend button and the hexagon pad
    BlendPad blendPad;
    juce::TextButton blendButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> blendButtonAttachment;
    std::unique_ptr<juce::ParameterAttachment> blendStateAttachment;

    // hovering a reverb button shows its full name
    juce::TooltipWindow tooltips { this, 500 };

    // centre: the reverb EQ on a spectral graph, with the selected band's controls under it
    void selectBand (int band);
    void flattenEq();
    EqGraph eqGraph;
    juce::TextButton eqOnButton { "EQ" }, eqFlatButton { "FLAT" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> eqOnAttachment;
    std::array<juce::TextButton, TarEq::numBands> bandButtons;
    juce::Label bandLabel;
    std::array<Knob, 3> bandKnobs;   // Freq, Gain and Q of the selected band
    int selectedBand = 1;
    juce::Rectangle<int> tarPitBox;   // where the TAR PIT hex/binary text is painted

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimpleVerbEditor)
};
