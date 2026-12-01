/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 6) */
/* PROBLEM 6's look: a 90s car stereo's LCD. The whole panel is one backlit glass in a black plastic bezel; every
 * part is drawn as LCD segments: knobs as segmented arcs, buttons as boxes that fill, choices as arrows, legends in
 * a 5x7 dot matrix, the numbers in seven segments. Segments that are off stay faintly visible, as on real glass.
 * Two modes: LIGHT (a lit glass, dark segments) and DARK (a dark glass, glowing segments), three colours each.
 * The desktop editor turns it on (lcd::on); the MPC skin's renderer keeps the drawn panel. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace lcd
{
inline bool active = false;              /* the editor's: draw as LCD */
inline bool dark = false;                /* DARK mode */
inline int colour = 0;                   /* 0..2: LIGHT amber, green, blue / DARK cyan, amber, white */

inline const char *colourName(bool d, int c)
{
    static const char *const L[3] = {"AMBER", "GREEN", "BLUE"}, *const D[3] = {"CYAN", "AMBER", "WHITE"};
    return (d ? D : L)[juce::jlimit(0, 2, c)];
}
/* the glass: its centre and its edge (the backlight brighter in the middle) */
inline juce::Colour glassCentre()
{
    if (dark)
        return juce::Colour(0xff17191c);
    static const juce::uint32 c[3] = {0xffffbe5f, 0xffafee91, 0xff8cc8ff};
    return juce::Colour(c[juce::jlimit(0, 2, colour)]);
}
inline juce::Colour glassEdge()
{
    if (dark)
        return juce::Colour(0xff0a0b0d);
    static const juce::uint32 c[3] = {0xffd2701c, 0xff469e42, 0xff285abe};
    return juce::Colour(c[juce::jlimit(0, 2, colour)]);
}
/* a lit segment */
inline juce::Colour seg()
{
    static const juce::uint32 l[3] = {0xff1c1006, 0xff0c1c0c, 0xff060e28}, d[3] = {0xff00e6ff, 0xffffaa46, 0xffe1e4e8};
    return juce::Colour((dark ? d : l)[juce::jlimit(0, 2, colour)]);
}
/* a segment off: faintly there */
inline juce::Colour ghost() { return seg().withAlpha(dark ? 0.075f : 0.07f); }

/* a lit shape: on a lit glass a hair of shadow on the reflector behind; on a dark one a soft glow round it */
inline void fill(juce::Graphics &g, const juce::Path &p, bool on)
{
    if (!on) {
        g.setColour(ghost());
        g.fillPath(p);
        return;
    }
    if (dark) {
        g.setColour(seg().withAlpha(0.14f));
        g.strokePath(p, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(seg().withAlpha(0.22f));
        g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    } else {
        g.setColour(juce::Colours::black.withAlpha(0.13f));
        g.fillPath(p, juce::AffineTransform::translation(1.4f, 1.6f));
    }
    g.setColour(seg().withAlpha(0.94f));
    g.fillPath(p);
}
inline void fillRect(juce::Graphics &g, juce::Rectangle<float> r, bool on)
{
    juce::Path p;
    p.addRectangle(r);
    fill(g, p, on);
}
inline void outline(juce::Graphics &g, juce::Rectangle<float> r, float w, bool on, float corner = 0.0f)
{
    juce::Path p, s;
    if (corner > 0.0f)
        p.addRoundedRectangle(r, corner);
    else
        p.addRectangle(r);
    juce::PathStrokeType(w).createStrokedPath(s, p);
    fill(g, s, on);
}

/* ------------------------------------------------------------------------ the dot matrix --- */
inline const char *glyph(juce::juce_wchar ch)
{
    switch (juce::CharacterFunctions::toUpperCase(ch)) {
    case 'A': return "01110100011000111111100011000110001";
    case 'B': return "11110100011000111110100011000111110";
    case 'C': return "01110100011000010000100001000101110";
    case 'D': return "11110100011000110001100011000111110";
    case 'E': return "11111100001000011110100001000011111";
    case 'F': return "11111100001000011110100001000010000";
    case 'G': return "01110100011000010111100011000101111";
    case 'H': return "10001100011000111111100011000110001";
    case 'I': return "01110001000010000100001000010001110";
    case 'J': return "00111000100001000010000101001001100";
    case 'K': return "10001100101010011000101001001010001";
    case 'L': return "10000100001000010000100001000011111";
    case 'M': return "10001110111010110101100011000110001";
    case 'N': return "10001100011100110101100111000110001";
    case 'O': return "01110100011000110001100011000101110";
    case 'P': return "11110100011000111110100001000010000";
    case 'Q': return "01110100011000110001101011001001101";
    case 'R': return "11110100011000111110101001001010001";
    case 'S': return "01111100001000001110000010000111110";
    case 'T': return "11111001000010000100001000010000100";
    case 'U': return "10001100011000110001100011000101110";
    case 'V': return "10001100011000110001100010101000100";
    case 'W': return "10001100011000110101101011010101010";
    case 'X': return "10001100010101000100010101000110001";
    case 'Y': return "10001100010101000100001000010000100";
    case 'Z': return "11111000010001000100010001000011111";
    case '0': return "01110100011001110101110011000101110";
    case '1': return "00100011000010000100001000010001110";
    case '2': return "01110100010000100010001000100011111";
    case '3': return "11111000100010000010000011000101110";
    case '4': return "00010001100101010010111110001000010";
    case '5': return "11111100001111000001000011000101110";
    case '6': return "00110010001000011110100011000101110";
    case '7': return "11111000010001000100010000100001000";
    case '8': return "01110100011000101110100011000101110";
    case '9': return "01110100011000101111000010001001100";
    case '-': return "00000000000000011111000000000000000";
    case '+': return "00000001000010011111001000010000000";
    case '/': return "00001000010001000100010001000010000";
    case '&': return "01100100101010001000101011001001101";
    case '.': return "00000000000000000000000000110001100";
    case ',': return "00000000000000000000001100010001000";
    case ':': return "00000011000110000000011000110000000";
    case '#': return "01010010101111101010111110101001010";
    case '<': return "00010001000100010000010000010000010";
    case '>': return "01000001000001000001000100010001000";
    case '(': return "00010001000100001000010000010000010";
    case ')': return "01000001000001000010000100010001000";
    case '\'': return "00100001000100000000000000000000000";
    case '!': return "00100001000010000100001000000000100";
    case '?': return "01110100010000100010001000000000100";
    case '_': return "00000000000000000000000000000011111";
    case '*': return "00000001001010101110101010010000000";
    case '=': return "00000000001111100000111110000000000";
    default: return "00000000000000000000000000000000000";
    }
}
/* the text's width at a dot of px */
inline float textWidth(const juce::String &t, float px) { return (float)t.length() * 6.0f * px - px; }
/* t in r, its dots px apart (5x7, a column's gap between characters), squeezed to fit r's width */
inline void text(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float px,
                 juce::Justification j = juce::Justification::centred, bool on = true)
{
    float w = textWidth(t, px), sx = 1.0f;
    if (w > r.getWidth() && w > 0.0f) {
        sx = r.getWidth() / w;
        w = r.getWidth();
    }
    float h = 7.0f * px;
    float x = j.testFlags(juce::Justification::left) ? r.getX() : j.testFlags(juce::Justification::right) ? r.getRight() - w : r.getCentreX() - w * 0.5f;
    float y = j.testFlags(juce::Justification::top) ? r.getY() : j.testFlags(juce::Justification::bottom) ? r.getBottom() - h : r.getCentreY() - h * 0.5f;
    juce::Path lit, off;
    const float dot = px * 0.86f;
    for (int i = 0; i < t.length(); i++) {
        const char *gl = glyph(t[i]);
        float cx = x + (float)i * 6.0f * px * sx;
        for (int k = 0; k < 35; k++) {
            juce::Rectangle<float> d(cx + (float)(k % 5) * px * sx, y + (float)(k / 5) * px, dot * sx, dot);
            (gl[k] == '1' ? lit : off).addRectangle(d);
        }
    }
    g.setColour(ghost().withMultipliedAlpha(0.55f));
    g.fillPath(off);
    if (on)
        fill(g, lit, true);
}
/* the dot size for a print of about h px high */
inline float dotFor(float h) { return juce::jmax(0.9f, h / 8.2f); }
} // namespace lcd
