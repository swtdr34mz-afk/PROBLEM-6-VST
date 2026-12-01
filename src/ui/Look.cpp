/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROPHET 67) */
#include "Look.h"
#include "../SectionZoom.h"
#include "BinaryData.h"

namespace p67
{
/* the fonts and the tag: plain pointers, made when first drawn and freed when the last editor closes (UiResources).
 * Never function statics: those are freed while the host unloads the DLL, under Windows' loader lock, where freeing
 * fonts and images can hang the host (FL Studio froze when the plugin was closed). */
struct Store
{
    juce::Typeface::Ptr t[4];
    juce::Image tag;
};
static Store *store = nullptr;
static Store &get()
{
    if (store == nullptr)
    {
        store = new Store();
        store->t[0] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
        store->t[1] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
        store->t[2] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansExtraBold_ttf, BinaryData::FiraSansExtraBold_ttfSize);
        store->t[3] = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
        store->tag = juce::ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
    }
    return *store;
}
UiResources::~UiResources()
{
    delete store;
    store = nullptr;
}

static juce::Typeface::Ptr face(Face f) { return get().t[(int)f]; }

juce::Font font(Face f, float height) { return juce::Font(juce::FontOptions(face(f)).withHeight(height)); }

Look::Look()
{
    using namespace juce;
    setColour(ResizableWindow::backgroundColourId, col::panelBottom);
    setColour(PopupMenu::backgroundColourId, Colour(0xff22272d));
    setColour(PopupMenu::textColourId, col::legend);
    setColour(PopupMenu::highlightedBackgroundColourId, col::accentDeep);
    setColour(PopupMenu::highlightedTextColourId, Colours::white);
    setColour(PopupMenu::headerTextColourId, col::dim);
}

juce::Typeface::Ptr Look::getTypefaceForFont(const juce::Font &) { return face(Face::label); }

void Look::drawPopupMenuBackground(juce::Graphics &g, int w, int h)
{
    g.fillAll(findColour(juce::PopupMenu::backgroundColourId));
    g.setColour(col::frame.withAlpha(0.6f));
    g.drawRect(0, 0, w, h, 1);
}

/* ------------------------------------------------------------------------------- the knob --- */
/* a machined knob seen from above: black anodised aluminium, a fine diamond knurl round its side, a chamfered edge
 * catching the lamp, a spun (concentric-turned) top whose sheen runs across it in a bow-tie as turned metal does,
 * and a thin engraved line filled with amber paint. No two are alike: each one's place gives it its own sheen,
 * a hair of colour and a little wear on the chamfer. */
void Look::drawRotarySlider(juce::Graphics &g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider &s)
{
    using namespace juce;
    const float d = (float)jmin(w, h), R = d * 0.5f;
    const Point<float> c((float)x + (float)w * 0.5f, (float)y + (float)h * 0.5f);
    const float ang = a0 + pos * (a1 - a0);
    const float rb = R * 0.66f;
    Random rnd((int64)(s.getX() * 7919 + s.getY() * 104729 + s.getWidth()));
    const float sheen = 0.85f + 0.3f * rnd.nextFloat(), lightA = -0.75f + 0.3f * (rnd.nextFloat() - 0.5f),
                warm = (rnd.nextFloat() - 0.5f) * 0.018f, worn = rnd.nextFloat();
    const float twoPi = MathConstants<float>::twoPi;

    /* the scale: fine dots, the ends and the middle a little larger */
    for (int i = 0; i <= 10; i++) {
        float a = a0 + (a1 - a0) * (float)i / 10.0f;
        float r0 = (i == 0 || i == 10 || i == 5) ? jmax(1.15f, d * 0.024f) : jmax(0.8f, d * 0.016f);
        g.setColour(col::legend.withAlpha(0.85f));
        g.fillEllipse(Rectangle<float>(r0 * 2.0f, r0 * 2.0f).withCentre(c.getPointOnCircumference(R * 0.88f, a)));
    }
    if ((bool)s.getProperties()["bipolar"]) {
        g.setColour(col::legend);
        g.setFont(font(Face::title, jmax(8.0f, d * 0.17f)));
        auto pm = c.getPointOnCircumference(R * 0.86f, a0 - 0.36f), pp = c.getPointOnCircumference(R * 0.86f, a1 + 0.36f);
        g.drawText("-", Rectangle<float>(10.0f, 10.0f).withCentre(pm), Justification::centred, false);
        g.drawText("+", Rectangle<float>(10.0f, 10.0f).withCentre(pp), Justification::centred, false);
    }

    /* its shadow: a soft one cast away from the lamp, and a tight dark one where it meets the panel */
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.55f), c.x + rb * 0.22f, c.y + rb * 0.32f, Colours::transparentBlack,
                                     c.x + rb * 0.22f + rb * 1.45f, c.y + rb * 0.32f, true));
    g.fillEllipse(Rectangle<float>(rb * 2.9f, rb * 2.9f).withCentre(c.translated(rb * 0.22f, rb * 0.32f)));
    g.setColour(Colours::black.withAlpha(0.75f));
    g.fillEllipse(Rectangle<float>(rb * 2.08f, rb * 2.08f).withCentre(c.translated(rb * 0.03f, rb * 0.06f)));

    /* the knurled side: many fine ridges, each lit by how it faces the lamp */
    const int ridges = jlimit(48, 110, (int)(rb * 3.2f));
    for (int i = 0; i < ridges; i++) {
        float a = twoPi * (float)i / (float)ridges, a2 = a + twoPi / (float)ridges;
        float face = std::cos(a - lightA);
        float v = 0.06f + 0.16f * std::pow(jmax(0.0f, face), 1.5f) * sheen + ((i & 1) ? 0.0f : 0.035f);
        Path p;
        p.addPieSegment(Rectangle<float>(rb * 2.0f, rb * 2.0f).withCentre(c), a, a2 + 0.002f, 0.83f);
        g.setColour(Colour::fromFloatRGBA(v + warm, v + 0.005f, v + 0.014f - warm, 1.0f));
        g.fillPath(p);
    }
    g.setColour(Colours::black.withAlpha(0.85f));
    g.drawEllipse(Rectangle<float>(rb * 2.0f, rb * 2.0f).withCentre(c), 0.9f);

    /* the chamfer between side and top: a narrow bright band on the lamp's side, worn a little brighter on some */
    const float rc = rb * 0.83f, rt = rb * 0.76f;
    const int slices = 120;
    for (int i = 0; i < slices; i++) {
        float a = twoPi * (float)i / (float)slices, a2 = a + twoPi / (float)slices + 0.004f;
        float k = std::cos(a - lightA);
        float v = 0.12f + 0.62f * std::pow(jmax(0.0f, k), 2.5f) * sheen + 0.10f * worn * jmax(0.0f, std::cos(a - lightA - 0.6f));
        Path p;
        p.addCentredArc(c.x, c.y, rc, rc, 0.0f, a, a2, true);
        p.lineTo(c.getPointOnCircumference(rt, a2));
        p.addCentredArc(c.x, c.y, rt, rt, 0.0f, a2, a, false);
        p.closeSubPath();
        g.setColour(Colour::fromFloatRGBA(v, v * 1.01f, v * 1.04f, 1.0f));
        g.fillPath(p);
    }

    /* the spun top: dark anodised, its sheen a bow-tie across the turned rings */
    for (int i = 0; i < slices; i++) {
        float a = twoPi * (float)i / (float)slices, a2 = a + twoPi / (float)slices + 0.004f;
        float k = std::cos(2.0f * (a - lightA - 0.25f));
        float v = 0.48f + 0.36f * std::pow(0.5f + 0.5f * k, 2.0f) * sheen;
        Path p;
        p.addPieSegment(Rectangle<float>(rt * 2.0f, rt * 2.0f).withCentre(c), a, a2, 0.0f);
        g.setColour(Colour::fromFloatRGBA(v + warm, v + 0.004f, v + 0.012f - warm, 1.0f));
        g.fillPath(p);
    }
    for (int i = 1; i < 9; i++) {                       /* the turning's rings */
        float rr = rt * (float)i / 9.0f;
        g.setColour((i & 1 ? Colours::white : Colours::black).withAlpha(0.025f));
        g.drawEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(c), 0.6f);
    }
    g.setColour(Colours::black.withAlpha(0.7f));
    g.drawEllipse(Rectangle<float>(rt * 2.0f, rt * 2.0f).withCentre(c), 0.7f);

    /* the engraved line, filled with amber paint: cut into the top and on over the chamfer */
    auto p0 = c.getPointOnCircumference(rt * 0.30f, ang), p1 = c.getPointOnCircumference(rc * 0.985f, ang);
    float lw = jmax(1.1f, d * 0.026f);
    g.setColour(Colours::white.withAlpha(0.25f));
    g.drawLine(Line<float>(p0, p1).withShortenedStart(-0.5f), lw + 1.0f);
    g.setColour(Colour(0xff15171a));
    g.drawLine(Line<float>(p0, p1), lw);

}

/* --------------------------------------------------------------------------- the pieces --- */
void drawLed(juce::Graphics &g, juce::Point<float> c, float r, float level)   /* a small round amber LED in a bezel */
{
    using namespace juce;
    level = jlimit(0.0f, 1.0f, level);
    float lr = r * 1.05f;
    if (level > 0.02f) {
        g.setGradientFill(ColourGradient(col::accent.withAlpha(0.55f * level), c.x, c.y, Colours::transparentBlack, c.x + lr * 3.6f, c.y, true));
        g.fillEllipse(Rectangle<float>(lr * 7.2f, lr * 7.2f).withCentre(c));
    }
    g.setColour(Colour(0xff0b0d10));
    g.fillEllipse(Rectangle<float>(lr * 2.7f, lr * 2.7f).withCentre(c));
    g.setColour(Colours::white.withAlpha(0.10f));
    g.drawEllipse(Rectangle<float>(lr * 2.7f, lr * 2.7f).withCentre(c), 0.6f);
    g.setGradientFill(ColourGradient(Colour(0xff6a4318).interpolatedWith(Colour(0xffffe2a8), level), c.x - lr * 0.3f, c.y - lr * 0.35f,
                                     Colour(0xff2a1a0a).interpolatedWith(col::accentDeep, level), c.x + lr, c.y + lr, true));
    g.fillEllipse(Rectangle<float>(lr * 2.0f, lr * 2.0f).withCentre(c));
    g.setColour(Colours::white.withAlpha(0.18f + 0.25f * level));
    g.fillEllipse(Rectangle<float>(lr * 0.7f, lr * 0.5f).withCentre(c.translated(-lr * 0.3f, -lr * 0.4f)));
}

void drawButton(juce::Graphics &g, juce::Rectangle<float> r, bool on, bool down, bool over, bool)
{
    using namespace juce;
    /* a square rubber button in a bevelled well; on, it glows amber from inside */
    auto well = r.expanded(2.0f);
    g.setColour(Colour(0xff0d0f12));
    g.fillRoundedRectangle(well, 4.5f);
    g.setColour(Colours::white.withAlpha(0.08f));
    g.drawLine(well.getX() + 3.0f, well.getBottom() - 0.5f, well.getRight() - 3.0f, well.getBottom() - 0.5f, 1.0f);
    if (on) {
        g.setGradientFill(ColourGradient(col::accent.withAlpha(0.35f), r.getCentreX(), r.getCentreY(), Colours::transparentBlack,
                                         r.getRight() + r.getWidth() * 0.3f, r.getCentreY(), true));
        g.fillEllipse(r.expanded(r.getWidth() * 0.4f, r.getHeight() * 0.9f));
    }
    auto face = r.reduced(1.2f).translated(0.0f, down ? 0.8f : 0.0f);
    if (on) {
        ColourGradient lit(Colour(0xffffd59a), face.getCentreX(), face.getCentreY() - face.getHeight() * 0.1f, col::accentDeep,
                           face.getRight(), face.getBottom(), true);
        lit.addColour(0.5, col::accent);
        g.setGradientFill(lit);
    } else
        g.setGradientFill(ColourGradient(Colour(0xff3b424b), face.getX(), face.getY(), Colour(0xff1d2127), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle(face, 3.5f);
    g.setColour(Colours::white.withAlpha(on ? 0.3f : 0.12f));
    g.drawLine(face.getX() + 3.0f, face.getY() + 0.9f, face.getRight() - 3.0f, face.getY() + 0.9f, 1.0f);
    g.setColour(Colours::black.withAlpha(0.45f));
    g.drawRoundedRectangle(face, 3.5f, 0.8f);
    if (over && !down) {
        g.setColour(Colours::white.withAlpha(0.05f));
        g.fillRoundedRectangle(face, 3.5f);
    }
}

/* a program key (the program keys, BANK and TENS SELECT; dark: GLIDE, UNISON): upright, sunk in a black gap, its
 * top face above, its sloping front face below, a round red LED in the top face */
void drawKeycap(juce::Graphics &g, juce::Rectangle<float> r, bool led, bool hasLed, bool down, bool over, bool dark)
{
    using namespace juce;
    g.setColour(Colour(0xff050505));     /* the gap around it */
    g.fillRoundedRectangle(r.expanded(2.5f), 3.5f);
    auto key = r.translated(0.0f, down ? 1.2f : 0.0f);
    Colour topA = dark ? Colour(0xff2a2f36) : Colour(0xff5f6873), topB = dark ? Colour(0xff1f2329) : Colour(0xff4f5761);
    Colour frontA = dark ? Colour(0xff171a1e) : Colour(0xff3e454e), frontB = dark ? Colour(0xff0e1013) : Colour(0xff2f353c);
    float split = key.getY() + key.getHeight() * (down ? 0.70f : 0.64f);
    auto front = key.withTop(split);
    auto top = key.withBottom(split);
    g.setGradientFill(ColourGradient(frontA, front.getX(), front.getY(), frontB, front.getX(), front.getBottom(), false));
    g.fillRoundedRectangle(front, 2.0f);
    g.fillRect(front.withHeight(3.0f));
    g.setGradientFill(ColourGradient(topA, top.getX(), top.getY(), topB, top.getX(), top.getBottom(), false));
    g.fillRoundedRectangle(top, 2.0f);
    g.fillRect(top.withTop(top.getBottom() - 3.0f));
    g.setColour(Colours::white.withAlpha(dark ? 0.10f : 0.28f));          /* the edge between the faces catches the light */
    g.drawLine(key.getX() + 1.5f, split, key.getRight() - 1.5f, split, 1.0f);
    g.setColour(Colours::black.withAlpha(dark ? 0.6f : 0.18f));
    g.drawLine(key.getX() + 1.5f, split + 1.0f, key.getRight() - 1.5f, split + 1.0f, 1.0f);
    g.setColour(Colours::white.withAlpha(dark ? 0.12f : 0.3f));
    g.drawLine(key.getX() + 2.0f, key.getY() + 0.8f, key.getRight() - 2.0f, key.getY() + 0.8f, 1.0f);
    g.setColour(Colours::black.withAlpha(0.5f));
    g.drawRoundedRectangle(key, 2.0f, 1.0f);
    if (over && !down) {
        g.setColour(Colours::white.withAlpha(0.07f));
        g.fillRoundedRectangle(key, 2.0f);
    }
    if (hasLed) {
        auto c = Point<float>(top.getCentreX(), top.getY() + top.getHeight() * 0.42f);
        float lr = jmin(key.getWidth() * 0.10f, 4.2f);
        if (led) {
            g.setGradientFill(ColourGradient(col::accent.withAlpha(0.6f), c.x, c.y, Colours::transparentBlack, c.x + lr * 3.8f, c.y, true));
            g.fillEllipse(Rectangle<float>(lr * 7.6f, lr * 7.6f).withCentre(c));
        }
        g.setColour(Colour(0xff0b0d10));
        g.fillEllipse(Rectangle<float>(lr * 2.7f, lr * 2.7f).withCentre(c));
        g.setGradientFill(ColourGradient(led ? Colour(0xffffe2a8) : Colour(0xff6a4318), c.x - lr * 0.3f, c.y - lr * 0.35f,
                                         led ? col::accentDeep : Colour(0xff2a1a0a), c.x + lr, c.y + lr, true));
        g.fillEllipse(Rectangle<float>(lr * 2.0f, lr * 2.0f).withCentre(c));
    }
}

void drawLegend(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float size, juce::Justification j)
{
    g.setColour(col::legend);
    g.setFont(font(Face::title, size * printScale).withExtraKerningFactor(0.01f));
    g.drawFittedText(t, r.reduced(1.0f, 0.0f).toNearestInt(), j, 2, 0.75f);
}

/* ------------------------------------------------------------------------- seven segments --- */
static int segMask(juce::juce_wchar ch)
{
    enum { A = 1, B = 2, C = 4, D = 8, E = 16, F = 32, G = 64 };
    switch (juce::CharacterFunctions::toUpperCase(ch)) {
    case '0': case 'O': return A | B | C | D | E | F;
    case '1': return B | C;
    case '2': case 'Z': return A | B | G | E | D;
    case '3': return A | B | G | C | D;
    case '4': return F | G | B | C;
    case '5': case 'S': return A | F | G | C | D;
    case '6': return A | F | G | E | D | C;
    case '7': return A | B | C;
    case '8': return A | B | C | D | E | F | G;
    case '9': return A | B | C | D | F | G;
    case 'A': return A | B | C | E | F | G;
    case 'B': return C | D | E | F | G;
    case 'C': return A | D | E | F;
    case 'D': return B | C | D | E | G;
    case 'E': return A | D | E | F | G;
    case 'F': return A | E | F | G;
    case 'G': return A | C | D | E | F;
    case 'H': case 'K': case 'X': return B | C | E | F | G;
    case 'I': return E | F;
    case 'J': return B | C | D | E;
    case 'L': return D | E | F;
    case 'M': case 'N': return A | B | C | E | F;
    case 'P': return A | B | E | F | G;
    case 'Q': return A | B | C | F | G;
    case 'R': return E | G;
    case 'T': return D | E | F | G;
    case 'U': case 'V': case 'W': return B | C | D | E | F;
    case 'Y': return B | C | D | F | G;
    case '-': case '+': return G;
    case '_': return D;
    case '=': return D | G;
    case '\'': return F;
    default: return 0;
    }
}

static juce::Path segment(float x0, float y0, float x1, float y1, float t)   /* a bar with pointed ends */
{
    juce::Path p;
    float h = t * 0.5f;
    if (y0 == y1) {
        p.startNewSubPath(x0, y0);
        p.lineTo(x0 + h, y0 - h);
        p.lineTo(x1 - h, y0 - h);
        p.lineTo(x1, y0);
        p.lineTo(x1 - h, y0 + h);
        p.lineTo(x0 + h, y0 + h);
    } else {
        p.startNewSubPath(x0, y0);
        p.lineTo(x0 + h, y0 + h);
        p.lineTo(x0 + h, y1 - h);
        p.lineTo(x0, y1);
        p.lineTo(x0 - h, y1 - h);
        p.lineTo(x0 - h, y0 + h);
    }
    p.closeSubPath();
    return p;
}

void drawSegWindow(juce::Graphics &g, juce::Rectangle<float> r)
{
    using namespace juce;
    g.setColour(Colour(0xff0a0a0b));
    g.fillRoundedRectangle(r.expanded(3.0f), 3.0f);
    g.setColour(Colours::white.withAlpha(0.10f));
    g.drawRoundedRectangle(r.expanded(3.0f), 3.0f, 1.0f);
    g.setGradientFill(ColourGradient(Colour(0xff0a1a1a), r.getX(), r.getY(), Colour(0xff050c0d), r.getX(), r.getBottom(), false));
    g.fillRect(r);
    g.setColour(col::segOn.withAlpha(0.035f));          /* a vacuum-fluorescent tube's fine grid */
    for (float gx = r.getX() + 1.5f; gx < r.getRight(); gx += 3.0f)
        g.drawVerticalLine((int)gx, r.getY(), r.getBottom());
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.06f), r.getX(), r.getY(), Colours::transparentWhite, r.getX(),
                                     r.getY() + r.getHeight() * 0.45f, false));
    g.fillRect(r.withHeight(r.getHeight() * 0.45f));
}

void drawSegText(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &text, int n)
{
    using namespace juce;
    /* the characters and their points (a '.' lights the one before) */
    std::vector<std::pair<int, bool>> cs;
    for (auto ch : text) {
        if (ch == '.' && !cs.empty() && !cs.back().second)
            cs.back().second = true;
        else
            cs.push_back({segMask(ch), false});
    }
    while ((int)cs.size() < n)
        cs.push_back({0, false});
    cs.resize((size_t)n);

    auto in = r.reduced(r.getHeight() * 0.16f, r.getHeight() * 0.15f);
    float cw = in.getWidth() / (float)n, w = cw * 0.72f, h = in.getHeight(), t = jmin(w * 0.2f, h * 0.12f), gap = t * 0.18f;
    for (int i = 0; i < n; i++) {
        float x = in.getX() + cw * (float)i + (cw - w) * 0.3f, y = in.getY();
        Path segs[7] = {
            segment(x + gap, y + t * 0.5f, x + w - gap, y + t * 0.5f, t),                       /* a */
            segment(x + w - t * 0.5f, y + t * 0.5f + gap, x + w - t * 0.5f, y + h * 0.5f - gap, t), /* b */
            segment(x + w - t * 0.5f, y + h * 0.5f + gap, x + w - t * 0.5f, y + h - t * 0.5f - gap, t), /* c */
            segment(x + gap, y + h - t * 0.5f, x + w - gap, y + h - t * 0.5f, t),               /* d */
            segment(x + t * 0.5f, y + h * 0.5f + gap, x + t * 0.5f, y + h - t * 0.5f - gap, t), /* e */
            segment(x + t * 0.5f, y + t * 0.5f + gap, x + t * 0.5f, y + h * 0.5f - gap, t),     /* f */
            segment(x + gap, y + h * 0.5f, x + w - gap, y + h * 0.5f, t),                       /* g */
        };
        auto skew = AffineTransform::translation(-x, -(y + h)).sheared(-0.09f, 0.0f).translated(x, y + h);
        for (int s = 0; s < 7; s++) {
            segs[s].applyTransform(skew);
            bool lit = (cs[(size_t)i].first >> s) & 1;
            if (lit) {
                g.setColour(col::segOn.withAlpha(0.28f));
                g.strokePath(segs[s], PathStrokeType(t * 0.9f, PathStrokeType::mitered, PathStrokeType::rounded));
            }
            g.setColour(lit ? col::segOn : col::segOff);
            g.fillPath(segs[s]);
        }
        auto dp = Rectangle<float>(t, t).withCentre({x + w + t * 0.55f, y + h - t * 0.5f});
        g.setColour(cs[(size_t)i].second ? col::segOn : col::segOff);
        g.fillEllipse(dp);
    }
}
/* ------------------------------------------------------------------------ fourteen segments --- */
namespace {
enum : unsigned {
    SA = 1u << 0, SB = 1u << 1, SC = 1u << 2, SD = 1u << 3, SE = 1u << 4, SF = 1u << 5, SG1 = 1u << 6, SG2 = 1u << 7,
    SH = 1u << 8, SI = 1u << 9, SJ = 1u << 10, SK = 1u << 11, SL = 1u << 12, SM = 1u << 13,
    SVL = 1u << 14, SVR = 1u << 15,      /* (two strokes of my own for V, drawn only when lit) */
};
unsigned seg14(juce::juce_wchar ch)
{
    switch (juce::CharacterFunctions::toUpperCase(ch)) {
    case '0': case 'O': return SA | SB | SC | SD | SE | SF;
    case '1': return SB | SC | SJ;
    case '2': return SA | SB | SG1 | SG2 | SE | SD;
    case '3': return SA | SB | SG2 | SC | SD;
    case '4': return SF | SG1 | SG2 | SB | SC;
    case '5': return SA | SF | SG1 | SG2 | SC | SD;
    case '6': return SA | SF | SE | SD | SC | SG1 | SG2;
    case '7': return SA | SB | SC;
    case '8': return SA | SB | SC | SD | SE | SF | SG1 | SG2;
    case '9': return SA | SB | SC | SD | SF | SG1 | SG2;
    case 'A': return SA | SB | SC | SE | SF | SG1 | SG2;
    case 'B': return SA | SB | SC | SD | SI | SL | SG2;
    case 'C': return SA | SD | SE | SF;
    case 'D': return SA | SB | SC | SD | SI | SL;
    case 'E': return SA | SD | SE | SF | SG1;
    case 'F': return SA | SE | SF | SG1;
    case 'G': return SA | SC | SD | SE | SF | SG2;
    case 'H': return SB | SC | SE | SF | SG1 | SG2;
    case 'I': return SA | SD | SI | SL;
    case 'J': return SB | SC | SD | SE;
    case 'K': return SE | SF | SG1 | SJ | SM;
    case 'L': return SD | SE | SF;
    case 'M': return SB | SC | SE | SF | SH | SJ;
    case 'N': return SB | SC | SE | SF | SH | SM;
    case 'P': return SA | SB | SE | SF | SG1 | SG2;
    case 'Q': return SA | SB | SC | SD | SE | SF | SM;
    case 'R': return SA | SB | SE | SF | SG1 | SG2 | SM;
    case 'S': return SA | SC | SD | SF | SG1 | SG2;
    case 'T': return SA | SI | SL;
    case 'U': return SB | SC | SD | SE | SF;
    case 'V': return SVL | SVR;
    case 'W': return SB | SC | SE | SF | SK | SM;
    case 'X': return SH | SJ | SK | SM;
    case 'Y': return SH | SJ | SL;
    case 'Z': return SA | SD | SJ | SK;
    case '#': return SB | SC | SG1 | SG2 | SI | SL;   /* (a sharp: C#3) */
    case '+': return SG1 | SG2 | SI | SL;
    case '-': return SG1 | SG2;
    case '/': return SJ | SK;
    case '_': return SD;
    default: return 0;
    }
}
} // namespace

void drawSeg14Text(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &text, int n)
{
    using namespace juce;
    std::vector<std::pair<unsigned, bool>> cs;
    for (auto ch : text) {
        if (ch == '.' && !cs.empty() && !cs.back().second)
            cs.back().second = true;
        else
            cs.push_back({seg14(ch), false});
    }
    while ((int)cs.size() < n)
        cs.push_back({0u, false});
    cs.resize((size_t)n);

    auto in = r.reduced(r.getHeight() * 0.18f, r.getHeight() * 0.16f);
    float cw = in.getWidth() / (float)n, w = cw * 0.74f, h = in.getHeight(), t = jmin(w * 0.15f, h * 0.09f), gap = t * 0.25f;
    for (int i = 0; i < n; i++) {
        float x = in.getX() + cw * (float)i + (cw - w) * 0.3f, y = in.getY(), cx = x + w * 0.5f, cy = y + h * 0.5f;
        auto skew = AffineTransform::translation(-x, -(y + h)).sheared(-0.09f, 0.0f).translated(x, y + h);
        auto line = [&](float x0, float y0, float x1, float y1) {
            Path p;
            p.startNewSubPath(x0, y0);
            p.lineTo(x1, y1);
            Path s;
            PathStrokeType(t * 0.78f, PathStrokeType::mitered, PathStrokeType::butt).createStrokedPath(s, p);
            return s;
        };
        float in2 = t * 1.1f;
        Path segs[16] = {
            segment(x + gap, y + t * 0.5f, x + w - gap, y + t * 0.5f, t),
            segment(x + w - t * 0.5f, y + t * 0.5f + gap, x + w - t * 0.5f, cy - gap, t),
            segment(x + w - t * 0.5f, cy + gap, x + w - t * 0.5f, y + h - t * 0.5f - gap, t),
            segment(x + gap, y + h - t * 0.5f, x + w - gap, y + h - t * 0.5f, t),
            segment(x + t * 0.5f, cy + gap, x + t * 0.5f, y + h - t * 0.5f - gap, t),
            segment(x + t * 0.5f, y + t * 0.5f + gap, x + t * 0.5f, cy - gap, t),
            segment(x + gap, cy, cx - gap, cy, t),
            segment(cx + gap, cy, x + w - gap, cy, t),
            line(x + in2, y + in2, cx - t * 0.6f, cy - t * 0.7f),
            segment(cx, y + t * 0.5f + gap * 2.0f, cx, cy - gap * 2.0f, t * 0.85f),
            line(x + w - in2, y + in2, cx + t * 0.6f, cy - t * 0.7f),
            line(x + in2, y + h - in2, cx - t * 0.6f, cy + t * 0.7f),
            segment(cx, cy + gap * 2.0f, cx, y + h - t * 0.5f - gap * 2.0f, t * 0.85f),
            line(x + w - in2, y + h - in2, cx + t * 0.6f, cy + t * 0.7f),
            line(x + t * 0.5f, y + t, cx, y + h - t * 0.6f),
            line(x + w - t * 0.5f, y + t, cx, y + h - t * 0.6f),
        };
        unsigned m = cs[(size_t)i].first;
        for (int s = 0; s < 16; s++) {
            bool lit = (m >> s) & 1u;
            if (s >= 14 && !lit)
                continue;
            segs[s].applyTransform(skew);
            if (lit) {
                g.setColour(col::segOn.withAlpha(0.25f));
                g.strokePath(segs[s], PathStrokeType(t * 0.8f, PathStrokeType::mitered, PathStrokeType::rounded));
            }
            g.setColour(lit ? col::segOn : col::segOff.withAlpha(0.55f));
            g.fillPath(segs[s]);
        }
        auto dp = Rectangle<float>(t, t).withCentre({x + w + t * 0.7f, y + h - t * 0.5f});
        g.setColour(cs[(size_t)i].second ? col::segOn : col::segOff);
        g.fillEllipse(dp);
    }
}
/* ------------------------------------------------------------------ sections and the face --- */
float textWidth(const juce::Font &f, const juce::String &t)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText(f, t, 0.0f, 0.0f);
    return ga.getBoundingBox(0, -1, true).getWidth();
}

void drawSection(juce::Graphics &g, juce::Rectangle<int> sr, const juce::String &title)
{
    using namespace juce;
    /* a recessed plate: a darker field, its upper and left edge in shadow, its lower and right edge catching the
     * light; its name on an amber label riveted to the top left corner */
    auto r = sr.toFloat().reduced(0.5f);
    const float rad = 5.0f;
    g.setColour(Colour(0xff161a1f).withAlpha(0.55f));
    g.fillRoundedRectangle(r, rad);
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.45f), r.getX(), r.getY(), Colours::transparentBlack, r.getX(), r.getY() + 9.0f, false));
    g.fillRoundedRectangle(r.withHeight(10.0f), rad);
    g.setColour(Colours::black.withAlpha(0.6f));
    g.drawRoundedRectangle(r, rad, 1.2f);
    Path lit;
    lit.startNewSubPath(r.getX() + rad, r.getBottom() + 0.8f);
    lit.lineTo(r.getRight() - rad, r.getBottom() + 0.8f);
    lit.quadraticTo(r.getRight() + 0.8f, r.getBottom() + 0.8f, r.getRight() + 0.8f, r.getBottom() - rad);
    lit.lineTo(r.getRight() + 0.8f, r.getY() + rad);
    g.setColour(Colours::white.withAlpha(0.10f));
    g.strokePath(lit, PathStrokeType(0.9f));

    auto f = font(Face::title, 11.0f * printScale).withExtraKerningFactor(0.07f);
    float tw = textWidth(f, title);
    auto tab = Rectangle<float>(r.getX() + 10.0f, r.getY() - 7.0f, tw + 16.0f, 15.0f);
    szoom::record(r, tab.expanded(4.0f));   /* (the section zoom: a click on its name) */
    g.setColour(Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(tab.translated(0.6f, 1.4f), 2.0f);
    g.setGradientFill(ColourGradient(Colour(0xffffb85c), tab.getX(), tab.getY(), col::accentDeep, tab.getX(), tab.getBottom(), false));
    g.fillRoundedRectangle(tab, 2.0f);
    g.setColour(Colours::white.withAlpha(0.35f));
    g.drawLine(tab.getX() + 2.0f, tab.getY() + 0.7f, tab.getRight() - 2.0f, tab.getY() + 0.7f, 0.8f);
    g.setColour(Colour(0xff1a1206));
    g.setFont(f);
    g.drawText(title, tab, Justification::centred, false);
}

void drawPanelFace(juce::Graphics &g, juce::Rectangle<float> r, int dots, int seed)
{
    using namespace juce;
    g.setGradientFill(ColourGradient(col::panelTop, 0.0f, r.getY(), col::panelBottom, 0.0f, r.getBottom(), false));
    g.fillRect(r);
    Random rnd(seed);
    for (int i = 0; i < (int)(r.getHeight() * 1.6f); i++) {   /* brushed: fine horizontal grain */
        float y = r.getY() + rnd.nextFloat() * r.getHeight(), x = r.getX() + rnd.nextFloat() * r.getWidth() * 0.8f;
        g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.012f + 0.02f * rnd.nextFloat()));
        g.fillRect(x, y, r.getWidth() * (0.1f + 0.5f * rnd.nextFloat()), 0.7f);
    }
    for (int i = 0; i < dots; i++) {                          /* the anodised finish's speckle */
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.02f + 0.03f * rnd.nextFloat()));
        g.fillRect(x, y, 1.0f, 1.0f);
    }
    /* a lamp above and to the right: its sheen only in that corner, fading out */
    auto lamp = Point<float>(r.getX() + r.getWidth() * 0.78f, r.getY() - r.getHeight() * 0.25f);
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.075f), lamp.x, lamp.y, Colours::transparentWhite, lamp.x + r.getWidth() * 0.32f, lamp.y, true));
    g.fillRect(r);
    /* dust: a few grains, more towards the lower edge where hands rest */
    for (int i = 0; i < 70; i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + std::sqrt(rnd.nextFloat()) * r.getHeight();
        float s = 0.6f + 1.6f * rnd.nextFloat() * rnd.nextFloat();
        g.setColour(Colour(0xffd9d4c8).withAlpha(0.10f + 0.22f * rnd.nextFloat()));
        g.fillEllipse(x, y, s, s * (0.6f + 0.5f * rnd.nextFloat()));
    }
    /* a faint thumb print or two, where one reaches for the programs */
    for (int k = 0; k < 2; k++) {
        auto fc = Point<float>(r.getX() + r.getWidth() * (0.30f + 0.35f * rnd.nextFloat()), r.getBottom() - 18.0f - 10.0f * rnd.nextFloat());
        for (int i = 0; i < 9; i++) {
            float rr = 3.0f + (float)i * 1.6f;
            g.setColour(Colours::white.withAlpha(0.018f));
            g.drawEllipse(Rectangle<float>(rr * 1.5f, rr).withCentre(fc), 0.7f);
        }
    }
}
void drawTag(juce::Graphics &g, juce::Rectangle<float> r)
{
    const juce::Image &tag = get().tag;
    if (tag.isNull())
        return;
    auto fit = juce::RectanglePlacement(juce::RectanglePlacement::centred).appliedTo(tag.getBounds().toFloat(), r);
    g.setColour(col::legend);
    g.drawImage(tag, fit, juce::RectanglePlacement::stretchToFit, true);
}
} // namespace p67
