/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROPHET 67) */
/* The editor: a Prophet-6's front panel, drawn at 1560 x 640 and scaled to the window (drag the corner). Four rows
 * of sections as on the P6 (POLY MOD, ARPEGGIATOR, AFTERTOUCH; the oscillators, VINTAGE, MIXER, HIGH-PASS
 * FILTER, FILTER ENVELOPE; the two LFOs, LOW-PASS FILTER, MISC PARAMETERS; DISTORT, EFFECTS, AMPLIFIER ENVELOPE,
 * LOW SPLIT), the program strip (HOLD, GLIDE AMT, UNISON, the program display, TENS SELECT, 0-9, INIT, WRITE, the name); no keyboard
 * or wheels (played from the DAW or a MIDI keyboard). */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include "PluginProcessor.h"
#include "ui/Controls.h"
#include "ui/Render.h"
#include "SectionZoom.h"
#include "SwtdWelcome.h"

namespace swtdkeep { struct Face { juce::Image img; float scale = 0; }; }   /* the panel's picture, shared by the windows of this plugin */

class Prophet67Panel : public juce::Component, public p67::Touch, private juce::Timer
{
public:
    static constexpr int W = 1560, H = 640;
    explicit Prophet67Panel(Prophet67Processor &);
    ~Prophet67Panel() override;
    void paint(juce::Graphics &) override;
    void touched(juce::RangedAudioParameter &) override;
    swtd::ParamWatch watch;  /* (controller and automation moves show in the display too) */

    Prophet67Processor &proc;
    std::unique_ptr<juce::Component> phone;
    std::unique_ptr<juce::Component> hwLink;   /* HW LINK (swtd-hw): opened from the program menu */
    void makePhone();
    szoom::Sharp sharp;                      /* (the section zoom: the shown section drawn sharp) */
    std::vector<szoom::Section> zoomSections();
    int fx = 0;                          /* the effect EFFECTS shows (SELECT) */
    int tens = 0;                        /* the current program / 10 (its bank and tens) */
    int armed = 0;                       /* 1: BANK, 2: TENS blinking (the next key sets it) */
    juce::Component *selButtons[2] = {};
    void selectFx(int f);
    void presetMenu();
    std::unique_ptr<juce::FileChooser> chooser;
    static constexpr int HW_LINK = 100001;
    
    juce::String fxValueText() const;

    /* the light (LIGHT): set, remembered; render: the knobs, buttons and shadows rendered again for it */
    void applyLight(const rvart::Light &l, bool render);
    void openLight();
    void paintOverChildren(juce::Graphics &) override;
    juce::Component *lightButton = nullptr;
    /* the look: OG (the classic panel, rendered) or the LCD; its buttons, shown for the one in use */
    std::vector<juce::Component *> lcdButtons, ogButtons;
    void setLook(bool og);
    void skinMenu();
    /* the panel's picture made again */
    void redrawPanel()
    {
        background = juce::Image();
        repaint();
    }

private:
    struct Section {
        juce::Rectangle<int> r;
        juce::String title;
    };
    void timerCallback() override;
    void build();
    void paintBackground(juce::Graphics &);
    void paintSection(juce::Graphics &, const Section &);

    p67::Look look;
    juce::OwnedArray<juce::Component> controls;
    std::vector<Section> sections;
    std::vector<std::pair<juce::Component *, int>> fxControls;   /* EFFECTS: a knob and the effect it is for */
    juce::Component *fxDisplay = nullptr, *nameDisplay = nullptr;
    juce::Array<juce::Component *> progButtons;

    juce::Image background;

    juce::SharedResourcePointer<swtdkeep::Face> keptFace;   /* (kept while the plugin is loaded) */

    bool keptTried = false;
    float backgroundScale = 0.0f;

    juce::RangedAudioParameter *shown = nullptr, *fxShown = nullptr;
    juce::uint32 shownAt = 0;
    bool fromWatch = false;                     /* touched() by a host/MIDI change: no readout */
    static constexpr juce::uint32 READOUT_MS = 1200;
    juce::String readout() const;               /* the knob just turned, "CUTOFF 1.2K" (empty: the name) */
    int shownProgram = -1;
    bool shownEdited = false;
    int tick = 0;
    juce::Component *o2KeybBtn = nullptr;   /* (its LED also follows OSC 2's mode: repainted when that changes) */
    int o2ModeShown = -1;
    juce::Component *pointDisplay = nullptr;   /* LOW SPLIT POINT's note, above its knob */
    int pointShown = -1;
};

class Prophet67Editor : public juce::AudioProcessorEditor
{
public:
    explicit Prophet67Editor(Prophet67Processor &);
    void resized() override;
    bool sized = false;                      /* (resizes during the constructor keep nothing) */

private:
    Prophet67Processor &proc;
    juce::SharedResourcePointer<p67::UiResources> resources; // (before the panel: freed after it)
    /* the rendered knobs' and buttons' pictures: freed with the last editor */
public:   /* (the processor keeps it alive while the plugin is loaded) */
    struct Rendered {
        ~Rendered() { rvart::releaseRendered(); }
    };
private:
    juce::SharedResourcePointer<Rendered> rendered;
    Prophet67Panel panel;
    szoom::Driver zoom{*this, panel, (float)Prophet67Panel::W, (float)Prophet67Panel::H, p67::col::legend, p67::col::legend, &panel.sharp};   /* (the section zoom) */
    /* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "problem-6-vst", kTips };
    swtd::ValueEntry values { this, tips };     /* Cmd/Ctrl-click a control: type its value */
    swtd::HelpButton help { "problem-6-vst" };
    std::unique_ptr<welcome::Card> welcomeCard;   /* the first start of a new player (SwtdWelcome.h) */
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Prophet67Editor)
};
