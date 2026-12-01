/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROPHET 67) */
/* PROBLEM 6's look, its own: a slate-blue anodised face with a lamp's sheen in one corner, recessed section plates
 * with amber name labels, graphite soft-touch knobs (each a little different) with an amber line, rubber buttons
 * lighting amber, round amber LEDs, teal vacuum-fluorescent displays, graphite program keys and brushed aluminium end
 * plates. The fonts are embedded
 * (Fira Sans, Anonymous Pro: SIL OFL, fonts/). */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace p67
{
namespace col
{
/* PROBLEM 6's own look: a slate-blue anodised face, sections as recessed plates with an amber label, graphite knobs
 * with an amber line, amber lights and teal vacuum-fluorescent displays, brushed end plates */
const juce::Colour panelTop{0xff323a43}, panelBottom{0xff262c33}, frame{0xff8e959e}, legend{0xffece8de},
    dim{0xff9aa1a8}, accent{0xffffa53c}, accentDeep{0xffd8701c}, redLed{0xffffa53c}, ledOff{0xff3d2a14},
    segOn{0xff52f5dc}, segOff{0xff0f2b28}, buttonTop{0xff3a4048}, buttonBottom{0xff1c2025}, progButton{0xff59616b};
}

enum class Face { label, title, logo, mono };

/* the editors' fonts and images: they live while an editor is open (a SharedResourcePointer in each) and go when the
 * last one closes, on the message thread (see Look.cpp) */
struct UiResources
{
    UiResources() = default;
    ~UiResources();
};
juce::Font font(Face f, float height);

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider(juce::Graphics &, int x, int y, int w, int h, float pos, float a0, float a1,
                          juce::Slider &) override;
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font &) override;
    juce::Font getPopupMenuFont() override { return font(Face::label, 15.0f); }
    void drawPopupMenuBackground(juce::Graphics &, int w, int h) override;
};

void drawLed(juce::Graphics &, juce::Point<float> c, float r, float level);
/* a small Prophet button: dark, its face lit red when on (light: the grey program buttons) */
void drawButton(juce::Graphics &, juce::Rectangle<float> r, bool on, bool down, bool over, bool light = false);
/* a red seven-segment display: its window, then n characters of text (what seven segments can show) */
void drawKeycap(juce::Graphics &, juce::Rectangle<float> r, bool led, bool hasLed, bool down, bool over, bool dark = false);
void drawSegWindow(juce::Graphics &, juce::Rectangle<float> r);
void drawSegText(juce::Graphics &, juce::Rectangle<float> r, const juce::String &text, int n);
/* the same with fourteen segments (letters that read) */
void drawSeg14Text(juce::Graphics &, juce::Rectangle<float> r, const juce::String &text, int n);
/* a section's white frame with its name set in the top line */
void drawSection(juce::Graphics &, juce::Rectangle<int> r, const juce::String &title);
/* the panel's charcoal face, matte (dots specks over the area, the same for the same seed) */
void drawPanelFace(juce::Graphics &, juce::Rectangle<float> r, int dots, int seed = 67);
float textWidth(const juce::Font &, const juce::String &);
/* the maker's tag (res/swtdr34mz-tag.png), in the legends' white, as large as fits r, centred */
void drawTag(juce::Graphics &, juce::Rectangle<float> r);
/* the print's size: the desktop panel prints its legends larger than set, readable at the window's usual size (the
 * panel is mostly shown at about 0.8 of its size); the MPC skin's pictures keep 1 */
inline float printScale = 1.0f;
void drawLegend(juce::Graphics &, const juce::String &, juce::Rectangle<float>, float size = 10.5f,
                juce::Justification j = juce::Justification::centred);
} // namespace p67
