#include "PluginEditor.h"

static const juce::Colour neon (0xffff1f3d);

LeccEditor::LeccEditor (LeccProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      sensAttach (p.params, "sens", sens),
      bypassAttach (p.params, "bypass", bypassButton)
{
    sens.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    sens.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 20);
    sens.setColour (juce::Slider::rotarySliderFillColourId, neon);
    sens.setColour (juce::Slider::thumbColourId, juce::Colours::white);

    bypassButton.setClickingTogglesState (true);
    bypassButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffc0101f));    // apagado: rojo
    bypassButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff12a84b));  // encendido: verde
    for (auto* b : { &readButton, &writeButton, &resetButton })
        b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a070c));

    readButton.onClick = [this] { proc.toggleRead(); };
    writeButton.onClick = [this] { proc.toggleWrite(); };
    resetButton.onClick = [this] { proc.reset(); };
    saveButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a070c));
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
    addAndMakeVisible (saveButton);

    for (juce::Component* c : { (juce::Component*) &sens, (juce::Component*) &readButton, (juce::Component*) &writeButton,
                                (juce::Component*) &resetButton, (juce::Component*) &bypassButton })
        addAndMakeVisible (c);

    setSize (560, 480);
    timerCallback();
    startTimerHz (30);
}

void LeccEditor::resized()
{
    sens.setBounds (220, 90, 120, 120);
    readButton.setBounds (160, 225, 240, 36);
    writeButton.setBounds (160, 270, 240, 64);
    resetButton.setBounds (160, 345, 115, 34);
    bypassButton.setBounds (285, 345, 115, 34);
    saveButton.setBounds (100, 400, 360, 54);
}

void LeccEditor::drawMeter (juce::Graphics& g, juce::Rectangle<int> r, float db, const juce::String& name)
{
    g.setColour (juce::Colour (0xff14060a));
    g.fillRoundedRectangle (r.toFloat(), 6.0f);
    const float level = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    g.setColour (neon);
    g.fillRoundedRectangle (r.toFloat().removeFromBottom ((float) r.getHeight() * level), 6.0f);
    const int y = r.getBottom() - (int) ((float) r.getHeight() * (33.0f / 48.0f));   // marca -15
    g.setColour (juce::Colours::white);
    g.drawHorizontalLine (y, (float) r.getX() - 6.0f, (float) r.getRight() + 6.0f);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (name, r.getX() - 20, r.getY() - 24, r.getWidth() + 40, 18, juce::Justification::centred);
    g.drawText (db <= -99.0f ? juce::String ("--") : juce::String (db, 1) + " dB",
                r.getX() - 20, r.getBottom() + 6, r.getWidth() + 40, 18, juce::Justification::centred);
}

void LeccEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff07070a));
    for (int i = 4; i > 0; --i)
    {
        g.setColour (neon.withAlpha (0.18f * (float) (5 - i)));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced ((float) i * 2.0f), 14.0f, 2.0f);
    }
    g.setColour (neon);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("LECC RMS VOCAL AUTOMATION", 0, 20, getWidth(), 30, juce::Justification::centred);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("OBJETIVO -15 RMS", 0, 52, getWidth(), 20, juce::Justification::centred);
    g.drawText ("SENSIBILIDAD", 0, 76, getWidth(), 18, juce::Justification::centred);
    drawMeter (g, { 60, 110, 46, 250 }, proc.inDb.load(), "ENTRADA");
    drawMeter (g, { getWidth() - 106, 110, 46, 250 }, proc.outDb.load(), "SALIDA");
}

void LeccEditor::timerCallback()
{
    const int m = proc.mode.load();
    readButton.setButtonText (m == LeccProcessor::reading ? "TERMINAR LECTURA" : "1. LEER VOZ");
    writeButton.setButtonText (m == LeccProcessor::writing ? "TERMINAR ESCRITURA" : "2. ESCRIBIR AUTOMATIZACION");
    saveButton.setButtonText (savedTicks > 0 ? "GUARDADO" : "3. GUARDAR AUTOMATIZACION");
    saveButton.setColour (juce::TextButton::buttonColourId, juce::Colour (savedTicks > 0 ? 0xff12a84bu : 0xff2a070cu));
    if (savedTicks > 0) --savedTicks;
    repaint();
}
