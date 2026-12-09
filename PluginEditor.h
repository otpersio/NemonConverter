#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace Nemon
{
    static const juce::Colour bgTop    { 0xff12091f };
    static const juce::Colour bgBottom { 0xff06060d };
    static const juce::Colour pink     { 0xffff3d9a };
    static const juce::Colour purple   { 0xff7c4dff };
    static const juce::Colour cyan     { 0xff1de9d6 };
    static const juce::Colour card     { 0xff1a1330 };

    inline juce::String nTitle() { return juce::String::fromUTF8 ("\xC3\x91" "emon"); }
}

// ---------- Look & feel ----------
class NemonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NemonLookAndFeel()
    {
        setColour (juce::TextEditor::backgroundColourId, Nemon::card);
        setColour (juce::TextEditor::textColourId, juce::Colours::white);
        setColour (juce::TextEditor::outlineColourId, Nemon::purple.withAlpha (0.5f));
        setColour (juce::TextEditor::focusedOutlineColourId, Nemon::pink);
        setColour (juce::CaretComponent::caretColourId, Nemon::pink);
        setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool highlighted, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.f);
        const float a = ! b.isEnabled() ? 0.35f : down ? 0.8f : highlighted ? 1.f : 0.92f;
        g.setGradientFill (juce::ColourGradient (Nemon::pink.withAlpha (a), r.getX(), 0.f,
                                                 Nemon::purple.withAlpha (a), r.getRight(), 0.f, false));
        g.fillRoundedRectangle (r, 9.f);
    }

    void drawProgressBar (juce::Graphics& g, juce::ProgressBar&, int w, int h,
                          double progress, const juce::String&) override
    {
        auto r = juce::Rectangle<float> (0.f, 0.f, (float) w, (float) h);
        g.setColour (Nemon::card);
        g.fillRoundedRectangle (r, (float) h / 2);
        if (progress > 0.0)
        {
            auto f = r.withWidth (juce::jmax ((float) h, (float) (w * juce::jlimit (0.0, 1.0, progress))));
            g.setGradientFill (juce::ColourGradient (Nemon::cyan, f.getX(), 0.f, Nemon::purple, f.getRight(), 0.f, false));
            g.fillRoundedRectangle (f, (float) h / 2);
        }
    }
};

// ---------- Tarjeta BPM / KEY ----------
class InfoCard : public juce::Component
{
public:
    explicit InfoCard (const juce::String& cap) : caption (cap) {}
    void setValue (const juce::String& v) { value = v; repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.f);
        g.setColour (Nemon::card);
        g.fillRoundedRectangle (r, 12.f);
        g.setColour (Nemon::purple.withAlpha (0.45f));
        g.drawRoundedRectangle (r, 12.f, 1.2f);

        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.setFont (juce::FontOptions (11.f, juce::Font::bold));
        g.drawText (caption, getLocalBounds().removeFromTop (22).withTrimmedTop (6), juce::Justification::centred);

        g.setColour (value.isEmpty() ? juce::Colours::white.withAlpha (0.25f) : Nemon::cyan);
        g.setFont (juce::FontOptions (26.f, juce::Font::bold));
        g.drawText (value.isEmpty() ? "--" : value, getLocalBounds().withTrimmedTop (20), juce::Justification::centred);
    }

private:
    juce::String caption, value;
};

// ---------- Zona de arrastre hacia FL Studio ----------
class DragZone : public juce::Component
{
public:
    void setFile (const juce::File& f) { file = f; repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.5f);
        const bool has = file.existsAsFile();

        if (has)
        {
            g.setGradientFill (juce::ColourGradient (Nemon::pink.withAlpha (0.9f), r.getX(), r.getY(),
                                                     Nemon::purple.withAlpha (0.9f), r.getRight(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 14.f);
        }
        else
        {
            g.setColour (Nemon::card);
            g.fillRoundedRectangle (r, 14.f);
            juce::Path p; p.addRoundedRectangle (r, 14.f);
            juce::PathStrokeType st (1.5f);
            float dash[] = { 6.f, 5.f };
            juce::Path dashed;
            st.createDashedStroke (dashed, p, dash, 2);
            g.setColour (Nemon::purple.withAlpha (0.7f));
            g.fillPath (dashed);
        }

        g.setColour (juce::Colours::white.withAlpha (has ? 1.f : 0.4f));
        g.setFont (juce::FontOptions (15.f, juce::Font::bold));
        g.drawFittedText (has ? file.getFileNameWithoutExtension() : "Tu MP3 aparecera aqui",
                          getLocalBounds().reduced (16, 10).withTrimmedBottom (has ? 20 : 0),
                          juce::Justification::centred, 2);
        if (has)
        {
            g.setFont (juce::FontOptions (12.f));
            g.setColour (juce::Colours::white.withAlpha (0.85f));
            g.drawText ("Arrastralo a la Playlist de FL Studio", getLocalBounds().removeFromBottom (28),
                        juce::Justification::centred);
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! file.existsAsFile() || e.getDistanceFromDragStart() < 5) return;
        if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
            c->performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
    }

    juce::MouseCursor getMouseCursor() override
    {
        return file.existsAsFile() ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor;
    }

private:
    juce::File file;
};

// ---------- Editor ----------
class NemonEditor : public juce::AudioProcessorEditor,
                    public juce::DragAndDropContainer,
                    private juce::Timer
{
public:
    explicit NemonEditor (NemonProcessor& p)
        : juce::AudioProcessorEditor (&p), proc (p), progressBar (progressValue),
          bpmCard ("BPM"), keyCard ("KEY")
    {
        setLookAndFeel (&laf);
        setSize (560, 440);

        urlBox.setTextToShowWhenEmpty ("Pega el link de YouTube...", juce::Colours::white.withAlpha (0.35f));
        urlBox.setFont (juce::FontOptions (15.f));
        urlBox.setIndents (12, 8);

        pasteButton.setButtonText ("Pegar");
        goButton.setButtonText ("Convertir a MP3");
        folderButton.setButtonText ("Abrir carpeta");

        for (auto* c : std::initializer_list<juce::Component*> {
                 &urlBox, &pasteButton, &goButton, &folderButton, &progressBar,
                 &statusLabel, &bpmCard, &keyCard, &dragZone })
            addAndMakeVisible (c);

        statusLabel.setJustificationType (juce::Justification::centred);
        statusLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.7f));
        statusLabel.setFont (juce::FontOptions (13.f));

        pasteButton.onClick  = [this] { urlBox.setText (juce::SystemClipboard::getTextFromClipboard().trim()); };
        goButton.onClick     = [this] { proc.downloader.start (urlBox.getText().trim()); };
        folderButton.onClick = [] { Downloader::outputDir().createDirectory(); Downloader::outputDir().revealToUser(); };

        startTimerHz (10);
        timerCallback();
    }

    ~NemonEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.setGradientFill (juce::ColourGradient (Nemon::bgTop, 0.f, 0.f, Nemon::bgBottom, 0.f, (float) getHeight(), false));
        g.fillAll();

        // brillo decorativo
        g.setGradientFill (juce::ColourGradient (Nemon::pink.withAlpha (0.18f), (float) getWidth(), 0.f,
                                                 juce::Colours::transparentBlack, (float) getWidth() * 0.4f, 160.f, true));
        g.fillRect (0, 0, getWidth(), 170);

        // titulo: "Ñemon" en rosa + "Converter" en blanco
        juce::Font f (juce::FontOptions (30.f, juce::Font::bold));
        const auto a = Nemon::nTitle(), b = juce::String ("Converter");
        const int wa = juce::GlyphArrangement::getStringWidthInt (f, a);
        g.setFont (f);
        g.setColour (Nemon::pink);
        g.drawText (a, 20, 14, wa + 4, 38, juce::Justification::left);
        g.setColour (juce::Colours::white);
        g.drawText (b, 20 + wa, 14, 220, 38, juce::Justification::left);

        g.setColour (Nemon::cyan);
        g.setFont (juce::FontOptions (11.f, juce::Font::bold));
        g.drawText ("YOUTUBE  >  MP3  +  BPM  +  KEY", 22, 50, 300, 16, juce::Justification::left);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (20);
        r.removeFromTop (60);
        auto row = r.removeFromTop (38);
        pasteButton.setBounds (row.removeFromRight (80));
        row.removeFromRight (8);
        urlBox.setBounds (row);
        r.removeFromTop (10);
        goButton.setBounds (r.removeFromTop (42));
        r.removeFromTop (12);
        progressBar.setBounds (r.removeFromTop (10));
        statusLabel.setBounds (r.removeFromTop (26));
        r.removeFromTop (4);
        auto cards = r.removeFromTop (64);
        bpmCard.setBounds (cards.removeFromLeft (cards.getWidth() / 2 - 6));
        cards.removeFromLeft (12);
        keyCard.setBounds (cards);
        r.removeFromTop (12);
        folderButton.setBounds (r.removeFromBottom (28).removeFromRight (120));
        r.removeFromBottom (10);
        dragZone.setBounds (r);
    }

private:
    void timerCallback() override
    {
        const auto s = proc.downloader.getSnapshot();
        progressValue = s.progress;
        statusLabel.setText (s.status, juce::dontSendNotification);
        goButton.setEnabled (! s.busy);

        if (s.last.ok && s.last.file != shownFile)
        {
            shownFile = s.last.file;
            dragZone.setFile (shownFile);
            bpmCard.setValue (juce::String (s.last.bpm, 1));
            keyCard.setValue (s.last.key + "  " + s.last.camelot);
        }
    }

    NemonProcessor& proc;
    NemonLookAndFeel laf;
    double progressValue = 0.0;

    juce::TextEditor urlBox;
    juce::TextButton pasteButton, goButton, folderButton;
    juce::ProgressBar progressBar;
    juce::Label statusLabel;
    InfoCard bpmCard, keyCard;
    DragZone dragZone;
    juce::File shownFile;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NemonEditor)
};
