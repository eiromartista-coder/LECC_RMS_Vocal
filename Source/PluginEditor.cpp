#include "PluginEditor.h"

static const juce::Colour red (0xffff2340), glow (0xffff5a66), panel (0xff1b171c), raised (0xff2a242b);

// Disco con relieve y borde estriado
static void drawDisc (juce::Graphics& g, juce::Rectangle<float> r)
{
    juce::Path disc;
    disc.addEllipse (r);
    juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 16, { 0, 8 }).drawForPath (g, disc);
    g.setGradientFill (juce::ColourGradient (raised.brighter (0.25f), r.getX(), r.getY(), panel.darker (0.6f), r.getRight(), r.getBottom(), false));
    g.fillPath (disc);
    const auto c = r.getCentre();
    const float outer = r.getWidth() * 0.5f - 1.0f;
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    for (int i = 0; i < 48; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / 48.0f;
        g.drawLine ({ c.getPointOnCircumference (outer - 6.0f, a), c.getPointOnCircumference (outer, a) }, 1.5f);
    }
    g.setColour (panel);
    g.fillEllipse (r.reduced (9.0f));
}

static void drawGlowArc (juce::Graphics& g, juce::Rectangle<float> r, float from, float to)
{
    juce::Path arc;
    arc.addCentredArc (r.getCentreX(), r.getCentreY(), r.getWidth() * 0.5f, r.getHeight() * 0.5f, 0.0f, from, to, true);
    g.setColour (red.withAlpha (0.25f));
    g.strokePath (arc, juce::PathStrokeType (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (glow);
    g.strokePath (arc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LeccLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& colour, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (7.0f, 6.0f).translated (0.0f, down ? 1.5f : 0.0f);
    const bool hero = r.getHeight() > 40.0f;
    juce::Path pill;
    pill.addRoundedRectangle (r, r.getHeight() * 0.5f);
    juce::DropShadow (hero ? colour.withAlpha (0.65f) : juce::Colours::black.withAlpha (0.6f), 7, { 0, hero ? 0 : 3 }).drawForPath (g, pill);
    const auto base = over ? colour.brighter (0.12f) : colour;
    g.setGradientFill (juce::ColourGradient (base.darker (hero ? 0.9f : 0.2f), r.getX(), r.getY(), base.brighter (hero ? 0.35f : 0.05f), r.getRight(), r.getY(), false));
    g.fillPath (pill);
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.strokePath (pill, juce::PathStrokeType (1.0f));
    if (hero)
    {
        juce::Path arrow;
        const float x = r.getRight() - 34.0f, y = r.getCentreY();
        arrow.addTriangle (x, y - 8.0f, x + 14.0f, y, x, y + 8.0f);
        g.setColour (panel);
        g.fillPath (arrow);
    }
}

void LeccLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float size = juce::jmin (area.getWidth(), area.getHeight()) - 4.0f;
    const auto r = area.withSizeKeepingCentre (size, size);
    drawDisc (g, r);
    drawGlowArc (g, r.reduced (17.0f), start, start + pos * (end - start));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText (juce::String ((int) s.getValue()), r, juce::Justification::centred);
}

LeccEditor::LeccEditor (LeccProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      sensAttach (p.params, "sens", sens),
      bypassAttach (p.params, "bypass", bypassButton)
{
    setLookAndFeel (&look);
    sens.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    sens.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);

    bypassButton.setClickingTogglesState (true);
    bypassButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffc0101f));    // apagado: rojo
    bypassButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff12a84b));  // encendido: verde
    for (auto* b : { &writeButton, &resetButton })
        b->setColour (juce::TextButton::buttonColourId, raised);
    for (auto* b : { &readButton, &writeButton, &resetButton, &bypassButton, &saveButton })
    {
        b->setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        b->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible (b);
    }
    addAndMakeVisible (sens);

    readButton.onClick = [this] { proc.toggleRead(); };
    writeButton.onClick = [this] { proc.toggleWrite(); };
    resetButton.onClick = [this] { proc.reset(); };

    juce::Component::SafePointer<LeccEditor> safe (this);
    saveButton.onClick = [this, safe]
    {
        chooser = std::make_unique<juce::FileChooser> ("Guardar automatizacion",
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("LECC_voz.fnv"), "*.fnv");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
            [safe] (const juce::FileChooser& fc)
            {
                const auto file = fc.getResult();
                if (safe != nullptr && file != juce::File() && safe->proc.saveAutomation (file.withFileExtension ("fnv")))
                    safe->savedTicks = 90;
            });
    };

    setSize (500, 540);
    timerCallback();
    startTimerHz (30);
}

void LeccEditor::resized()
{
    sens.setBounds (190, 72, 120, 120);
    readButton.setBounds (45, 265, 410, 72);
    saveButton.setBounds (45, 345, 410, 72);
    writeButton.setBounds (45, 468, 190, 44);
    resetButton.setBounds (240, 468, 100, 44);
    bypassButton.setBounds (345, 468, 110, 44);
}

void LeccEditor::drawDial (juce::Graphics& g, juce::Rectangle<float> r, float db, const juce::String& name)
{
    const float start = juce::MathConstants<float>::pi * 1.25f, end = juce::MathConstants<float>::pi * 2.75f;
    drawDisc (g, r);
    drawGlowArc (g, r.reduced (17.0f), start, start + juce::jlimit (0.001f, 1.0f, (db + 48.0f) / 48.0f) * (end - start));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText (db <= -99.0f ? juce::String ("--") : juce::String (db, 1), r, juce::Justification::centred);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (name, r.translated (0.0f, r.getHeight() * 0.5f + 14.0f), juce::Justification::centred);
}

void LeccEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff2b2630));
    const auto body = getLocalBounds().toFloat().reduced (20.0f);
    juce::Path box;
    box.addRoundedRectangle (body, 42.0f);
    juce::DropShadow (red.withAlpha (0.55f), 20, { 0, 6 }).drawForPath (g, box);
    g.setGradientFill (juce::ColourGradient (raised, body.getX(), body.getY(), panel.darker (0.4f), body.getRight(), body.getBottom(), false));
    g.fillPath (box);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.strokePath (box, juce::PathStrokeType (1.5f));

    drawDial (g, { 50.0f, 82.0f, 100.0f, 100.0f }, proc.inDb.load(), "ENTRADA RMS");
    drawDial (g, { 350.0f, 82.0f, 100.0f, 100.0f }, proc.outDb.load(), "SALIDA RMS");
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("SENSIBILIDAD", 190, 192, 120, 18, juce::Justification::centred);

    g.setColour (raised.brighter (0.15f));
    g.fillRoundedRectangle (80.0f, 224.0f, 340.0f, 32.0f, 16.0f);
    g.setColour (glow);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText ("LECC RMS  |  OBJETIVO -15", 80, 224, 340, 32, juce::Justification::centred);

    const float gain = proc.params.getRawParameterValue ("gain")->load();
    const float x = 60.0f + 380.0f * (gain + 24.0f) / 48.0f;
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.fillRoundedRectangle (60.0f, 448.0f, 380.0f, 4.0f, 2.0f);
    g.setColour (glow);
    g.fillRoundedRectangle (60.0f, 448.0f, x - 60.0f, 4.0f, 2.0f);
    g.fillEllipse (x - 6.0f, 444.0f, 12.0f, 12.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("GANANCIA " + juce::String (gain, 1) + " dB", 60, 425, 380, 18, juce::Justification::centredLeft);
}

void LeccEditor::timerCallback()
{
    const int m = proc.mode.load();
    readButton.setButtonText (m == LeccProcessor::reading ? "TERMINAR LECTURA" : "1. LEER VOZ");
    readButton.setColour (juce::TextButton::buttonColourId, m == LeccProcessor::reading ? red : red.darker (0.35f));
    writeButton.setButtonText (m == LeccProcessor::writing ? "TERMINAR" : "2. ESCRIBIR EN FL");
    saveButton.setButtonText (savedTicks > 0 ? "GUARDADO" : "3. GUARDAR AUTOMATIZACION");
    saveButton.setColour (juce::TextButton::buttonColourId, savedTicks > 0 ? juce::Colour (0xff12a84b) : red);
    if (savedTicks > 0) --savedTicks;
    repaint();
}
