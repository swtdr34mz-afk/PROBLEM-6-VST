/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROPHET 67) */
#include "Look.h"
#include "Render.h"
#include "Lcd.h"
#include "../SectionZoom.h"
#include "BinaryData.h"

/* ---- the powder coat and the lamp mirrored in it (from SAUNA / HOLYMOLY: pebbled satin coat, per-pixel glint) ---- */
#include <thread>
#include <map>
namespace p67coat {
namespace
{
static std::vector<float> coatHeight(float sc, juce::Random &rnd)
{
    using namespace juce;
    const int T = 512;
    std::vector<float> h((size_t)(T * T), 0.0f);
    const float spacing = jmax(1.6f, 1.05f * sc);
    const int n = (int)((float)T / spacing);
    const float cell = (float)T / (float)n;
    for (int gy = 0; gy < n; gy++)
        for (int gx = 0; gx < n; gx++) {
            float cx = ((float)gx + 0.2f + 0.6f * rnd.nextFloat()) * cell, cy = ((float)gy + 0.2f + 0.6f * rnd.nextFloat()) * cell;
            float rad = cell * (0.42f + 0.18f * rnd.nextFloat()), amp = 0.7f + 0.5f * rnd.nextFloat();
            int x0 = (int)std::floor(cx - rad * 1.8f), x1 = (int)std::ceil(cx + rad * 1.8f);
            int y0 = (int)std::floor(cy - rad * 1.8f), y1 = (int)std::ceil(cy + rad * 1.8f);
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++) {
                    float dx = ((float)x - cx) / rad, dy = ((float)y - cy) / rad, e = dx * dx + dy * dy;
                    if (e < 3.2f)
                        h[(size_t)(((y % T + T) % T) * T + ((x % T + T) % T))] += amp * std::exp(-e);
                }
        }
    return h;
}

static juce::Image makeCoat(float sc)
{
    using namespace juce;
    const int T = 512;
    Random rnd(7719);
    auto h = coatHeight(sc, rnd);
    Image im(Image::ARGB, T, T, true);
    Image::BitmapData bd(im, Image::BitmapData::writeOnly);
    const float LX = -0.55f, LY = -0.68f, LZ = 0.48f, ln = std::sqrt(LX * LX + LY * LY + LZ * LZ);
    const float lx = LX / ln, ly = LY / ln, lz = LZ / ln, k = 0.9f;
    const float soft = jlimit(0.55f, 1.0f, sc * 0.5f);   /* (at one pixel a unit the bumps are pixels: quieter) */
    for (int y = 0; y < T; y++)
        for (int x = 0; x < T; x++) {
            float dx = h[(size_t)(y * T + (x + 1) % T)] - h[(size_t)(y * T + (x + T - 1) % T)];
            float dy = h[(size_t)(((y + 1) % T) * T + x)] - h[(size_t)(((y + T - 1) % T) * T + x)];
            float nx = -dx * k, ny = -dy * k, nl = std::sqrt(nx * nx + ny * ny + 1.0f);
            float v = (nx * lx + ny * ly + lz) / nl - lz + (rnd.nextFloat() - 0.5f) * 0.05f;
            /* (a fine satin coat: the grain felt more than seen - never a crinkle or a stone) */
            Colour c = v > 0.0f ? Colour(0xffe8e6e0).withAlpha(soft * jmin(0.03f, v * 0.08f)) : Colours::black.withAlpha(soft * jmin(0.12f, -v * 0.22f));   /* (PROBLEM 6: finer, a satin felt more than seen) */
            bd.setPixelColour(x, y, c);
        }
    return im;
}

/* the studio lamp mirrored in the powder coat, worked out per pixel of the sheet at the coat tile's own density (so
 * every bump of the coat is the bump that catches it): the lamp a soft box up to the left, a little above the panel;
 * the eye in front of it at a desk's distance. Each point mirrors the way between the two (its half vector); the
 * coat's satin top blurs the box into a broad soft patch (a wide lobe), and inside it the crowns of the coat's bumps
 * turned to that way catch more of it than the hollows - the structure shows in the light, as on a real coat.
 * Dielectric: the reflection is the lamp's own white, not the coat's colour. Premultiplied white, over the coat */
static juce::Image makeGlint(float tileSc, int W, int H)
{
    using namespace juce;
    const int T = 512;
    Random rnd(7719);
    auto h = coatHeight(tileSc, rnd);
    std::vector<float> nxs((size_t)(T * T)), nys((size_t)(T * T));
    const float k = 0.9f;
    for (int y = 0; y < T; y++)
        for (int x = 0; x < T; x++) {
            nxs[(size_t)(y * T + x)] = -(h[(size_t)(y * T + (x + 1) % T)] - h[(size_t)(y * T + (x + T - 1) % T)]) * k;
            nys[(size_t)(y * T + x)] = -(h[(size_t)(((y + 1) % T) * T + x)] - h[(size_t)(((y + T - 1) % T) * T + x)]) * k;
        }
    Image im(Image::ARGB, W, H, true);
    Image::BitmapData bd(im, Image::BitmapData::writeOnly);
    const float Wf = (float)W, Hf = (float)H;
    /* (the lamp: up left, a little in front, about half the sheet's width above it; the eye: in front, above the
     *  middle, a panel's width and a half away - all in the sheet's own pixels) */
    const float D = 1.5f * Wf, Ex = 0.5f * Wf, Ey = 0.5f * Hf + D * 0.36f, Ez = D;
    /* (the lamp placed where the flat sheet mirrors it at the left side, by the logo: P mirrored about the sheet along
     *  the eye's line, a third of the way to the eye's height) */
    const float Px = 0.16f * Wf, Py = 0.28f * Hf, t = 0.36f;   /* (PROBLEM 6: the lamp upper left) */
    const float Lx = Px - t * (Ex - Px), Ly = Py - t * (Ey - Py), Lz = t * Ez;
    auto nrm3 = [](float &x, float &y, float &z) { float l = std::sqrt(x * x + y * y + z * z); x /= l; y /= l; z /= l; };
    const int nThreads = jlimit(1, 8, (int)std::thread::hardware_concurrency());
    std::vector<std::thread> th;
    for (int t = 0; t < nThreads; t++)
        th.emplace_back([&, t] {
            for (int y = t; y < H; y += nThreads) {
                for (int x = 0; x < W; x++) {
                    float lx = Lx - x, ly = Ly - y, lz = Lz, vx = Ex - x, vy = Ey - y, vz = Ez;
                    nrm3(lx, ly, lz); nrm3(vx, vy, vz);
                    float hx = lx + vx, hy = ly + vy, hz = lz + vz;
                    nrm3(hx, hy, hz);
                    /* the satin top: a broad lobe round the flat sheet's mirror way */
                    float macro = std::pow(jmax(0.0f, hz), 60.0f);
                    if (macro < 0.004f) continue;
                    /* the bumps: their own normals tilt the lobe; crowns towards the half vector brighter */
                    size_t ti = (size_t)((y % T) * T + (x % T));
                    float nx = nxs[ti], ny = nys[ti], nz = 1.0f;
                    nrm3(nx, ny, nz);
                    float nh = jmax(0.0f, nx * hx + ny * hy + nz * hz);
                    float micro = std::pow(nh, 70.0f) / jmax(0.02f, std::pow(hz, 70.0f));   /* (relative to the flat: >1 on a crown) */
                    float fres = 0.04f + 0.96f * std::pow(1.0f - jmax(0.0f, vz), 5.0f);
                    float a = macro * (0.12f + 0.07f * jlimit(0.0f, 2.5f, micro)) * (0.8f + 4.0f * fres);
                    a = jlimit(0.0f, 0.30f, a);
                    if (a < 0.003f) continue;
                    uint8 A = (uint8)(a * 255.0f);
                    auto *p = bd.getPixelPointer(x, y);
                    p[0] = (uint8)(A * 0.98f); p[1] = A; p[2] = A; p[3] = A;   /* (B, G, R, A: the lamp a hair warm) */
                }
            }
        });
    for (auto &t : th) t.join();
    return im;
}

std::map<int, juce::Image> *coatCache = nullptr;
std::map<juce::int64, juce::Image> *glintCache = nullptr;
} // namespace

static void coatSheet(juce::Graphics &g, juce::Rectangle<float> r, float sc, juce::Colour base, bool fill)
{
    using namespace juce;
    if (coatCache == nullptr) coatCache = new std::map<int, Image>();
    if (glintCache == nullptr) glintCache = new std::map<juce::int64, Image>();
    if (fill) {
    g.setColour(base);
    g.fillRect(r);
    }
    Random rnd(1923);   /* the coat thicker and thinner in large soft patches */
    for (int i = 0; i < (int)(r.getWidth() * r.getHeight() / 30000.0f); i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        float s = 40.0f + rnd.nextFloat() * 180.0f;
        Colour c = rnd.nextFloat() < 0.5f ? base.brighter(0.25f) : base.darker(0.35f);
        ColourGradient cg(c.withAlpha(0.10f), x, y, c.withAlpha(0.0f), x + s, y, true);
        g.setGradientFill(cg);
        g.fillEllipse(x - s, y - s, s * 2.0f, s * 2.0f);
    }
    {
        int key = jlimit(4, 32, (int)std::lround(sc * 4.0f));
        auto it = coatCache->find(key);
        if (it == coatCache->end())
            it = coatCache->emplace(key, makeCoat((float)key / 4.0f)).first;
        Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(r.toNearestInt());
        float k = 4.0f / (float)key;
        g.setFillType(FillType(it->second, AffineTransform::scale(k).translated(r.getX(), r.getY())));
        g.fillRect(r);
        const int W = (int)std::ceil(r.getWidth() / k), H = (int)std::ceil(r.getHeight() / k);
        const juce::int64 gk = ((juce::int64)key << 40) | ((juce::int64)W << 20) | (juce::int64)H;
        auto gi = glintCache->find(gk);
        if (gi == glintCache->end()) {
            glintCache->clear();
            gi = glintCache->emplace(gk, makeGlint((float)key / 4.0f, W, H)).first;
        }
        g.drawImageTransformed(gi->second, AffineTransform::scale(k).translated(r.getX(), r.getY()));
    }
    /* the light across the sheet: brighter toward the lamp (upper right), falling away to the lower left */
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.05f), r.getX(), r.getY(), Colours::black.withAlpha(0.20f), r.getRight(), r.getBottom(), false));
    g.fillRect(r);
}

} // namespace p67coat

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
    setColour(PopupMenu::backgroundColourId, Colour(0xff26272a));
    setColour(PopupMenu::textColourId, col::legend);
    setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xffb3241a));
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
/* seen from above: white scale ticks around it, the black ribbed body, a chrome ring, a dark spun-metal cap and its
 * white line */
/* the scale printed round a knob (its square): ticks, and '-' '+' for a bipolar one */
void drawKnobScale(juce::Graphics &g, juce::Rectangle<float> r, float a0, float a1, bool bipolar)
{
    if (lcd::active)
        return;
    using namespace juce;
    const float d = jmin(r.getWidth(), r.getHeight()), R = d * 0.5f;
    const Point<float> c = r.getCentre();
    g.setColour(col::legend);
    for (int i = 0; i <= 10; i++) {
        float a = a0 + (a1 - a0) * (float)i / 10.0f;
        g.drawLine(Line<float>(c.getPointOnCircumference(R * 0.77f, a), c.getPointOnCircumference(R * 0.89f, a)), jmax(1.0f, d * 0.022f));
    }
    if (bipolar) {
        g.setFont(font(Face::title, jmax(8.0f, d * 0.17f)));
        auto pm = c.getPointOnCircumference(R * 0.86f, a0 - 0.36f), pp = c.getPointOnCircumference(R * 0.86f, a1 + 0.36f);
        g.drawText("-", Rectangle<float>(10.0f, 10.0f).withCentre(pm), Justification::centred, false);
        g.drawText("+", Rectangle<float>(10.0f, 10.0f).withCentre(pp), Justification::centred, false);
    }
}

/* the LCD's knob: a ring of segments filled up to the value (from the middle, bipolar), a short bar at the value */
static void lcdKnob(juce::Graphics &g, juce::Rectangle<float> k, float pos, float a0, float a1, bool bipolar)
{
    using namespace juce;
    const auto c = k.getCentre();
    const float R = k.getWidth() * 0.5f * 0.96f, th = jmax(3.0f, R * 0.24f);
    const int n = jlimit(11, 21, (int)(R * 0.62f));
    for (int i = 0; i < n; i++) {
        float t0 = a0 + (a1 - a0) * (float)i / (float)n + 0.045f, t1 = a0 + (a1 - a0) * (float)(i + 1) / (float)n - 0.045f;
        Path p;
        p.addCentredArc(c.x, c.y, R, R, 0.0f, t0, t1, true);
        p.lineTo(c.getPointOnCircumference(R - th, t1));
        p.addCentredArc(c.x, c.y, R - th, R - th, 0.0f, t1, t0, false);
        p.closeSubPath();
        float k0 = ((float)i + 0.5f) / (float)n;
        bool on = bipolar ? ((k0 - 0.5f) * (pos - 0.5f) >= 0.0f && std::abs(k0 - 0.5f) <= std::abs(pos - 0.5f) + 0.5f / (float)n * 0.5f)
                          : k0 <= pos + 0.5f / (float)n * 0.5f;
        if (bipolar && std::abs(pos - 0.5f) < 0.02f)
            on = std::abs(k0 - 0.5f) < 0.5f / (float)n + 1e-3f;
        lcd::fill(g, p, on);
    }
    const float ang = a0 + pos * (a1 - a0);
    Path bar, hub;
    bar.addLineSegment(Line<float>(c.getPointOnCircumference(R * 0.22f, ang), c.getPointOnCircumference(R - th - jmax(2.0f, R * 0.12f), ang)), jmax(1.8f, R * 0.13f));
    hub.addEllipse(Rectangle<float>(R * 0.26f, R * 0.26f).withCentre(c));
    lcd::fill(g, bar, true);
    lcd::fill(g, hub, true);
}

void Look::drawRotarySlider(juce::Graphics &g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider &s)
{
    if (lcd::active) {
        lcdKnob(g, juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h), pos, a0, a1, (bool)s.getProperties()["bipolar"]);
        return;
    }
    using namespace juce;
    const float d = (float)jmin(w, h), R = d * 0.5f;
    const Point<float> c((float)x + (float)w * 0.5f, (float)y + (float)h * 0.5f);
    const float ang = a0 + pos * (a1 - a0);
    const float rb = R * 0.66f;

    drawKnobScale(g, Rectangle<float>((float)x, (float)y, (float)w, (float)h), a0, a1, (bool)s.getProperties()["bipolar"]);

    /* its shadow, the ribbed body */
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.7f), c.x, c.y + rb * 0.3f, Colours::transparentBlack, c.x, c.y + rb * 1.45f, true));
    g.fillEllipse(Rectangle<float>(rb * 2.6f, rb * 2.6f).withCentre(c.translated(rb * 0.08f, rb * 0.2f)));
    auto body = Rectangle<float>(rb * 2.0f, rb * 2.0f).withCentre(c);
    g.setColour(Colour(0xff070708));
    g.fillEllipse(body);
    const int ribs = 40;
    for (int i = 0; i < ribs; i++) {
        float a = MathConstants<float>::twoPi * (float)i / (float)ribs;
        float lit = 0.5f + 0.5f * std::cos(a + 0.9f);
        g.setColour(Colours::white.withAlpha(0.04f + 0.10f * lit));
        g.drawLine(Line<float>(c.getPointOnCircumference(rb * 0.90f, a), c.getPointOnCircumference(rb * 0.995f, a)), jmax(0.8f, d * 0.016f));
    }

    /* the chrome ring: light along a band, as turned metal catches it */
    const float ro = rb * 0.89f, ri = rb * 0.70f;
    const int slices = 72;
    for (int i = 0; i < slices; i++) {
        float a = MathConstants<float>::twoPi * (float)i / (float)slices, a2 = a + MathConstants<float>::twoPi / (float)slices + 0.01f;
        float k = 0.5f + 0.5f * std::cos(2.0f * (a + 0.75f));          /* two bright sides */
        float v = 0.38f + 0.55f * std::pow(k, 1.6f);
        Path p;
        p.addCentredArc(c.x, c.y, ro, ro, 0.0f, a, a2, true);
        p.lineTo(c.getPointOnCircumference(ri, a2));
        p.addCentredArc(c.x, c.y, ri, ri, 0.0f, a2, a, false);
        p.closeSubPath();
        g.setColour(Colour::fromFloatRGBA(v, v, v * 1.02f, 1.0f));
        g.fillPath(p);
    }
    g.setColour(Colours::black.withAlpha(0.6f));
    g.drawEllipse(Rectangle<float>(ro * 2.0f, ro * 2.0f).withCentre(c), 0.8f);

    /* the cap: dark spun metal */
    for (int i = 0; i < slices; i++) {
        float a = MathConstants<float>::twoPi * (float)i / (float)slices, a2 = a + MathConstants<float>::twoPi / (float)slices + 0.01f;
        float k = 0.5f + 0.5f * std::cos(2.0f * (a + 0.75f));
        float v = 0.10f + 0.16f * std::pow(k, 2.0f);
        Path p;
        p.addPieSegment(Rectangle<float>(ri * 2.0f, ri * 2.0f).withCentre(c), a, a2, 0.0f);
        g.setColour(Colour::fromFloatRGBA(v, v, v * 1.03f, 1.0f));
        g.fillPath(p);
    }
    g.setColour(Colours::black.withAlpha(0.8f));
    g.drawEllipse(Rectangle<float>(ri * 2.0f, ri * 2.0f).withCentre(c), 0.8f);

    auto p0 = c.getPointOnCircumference(ri * 0.18f, ang), p1 = c.getPointOnCircumference(ri * 0.96f, ang);
    g.setColour(Colour(0xfff4f2ec));
    g.drawLine({p0, p1}, jmax(1.4f, d * 0.035f));
}

/* --------------------------------------------------------------------------- the pieces --- */
/* over a rendered dark cap: lit, red glowing through its fine grid (brightest in the middle), the glow
 * spilling on the panel round it; pressed a hair darker; under the mouse a faint sheen */
void drawButtonLight(juce::Graphics &g, juce::Rectangle<float> r, bool on, bool down, bool over, juce::Point<float> at)
{
    if (lcd::active) {                   /* the LCD: a frame, its inside filled when on */
        juce::ignoreUnused(down, over);
        auto b = r.reduced(r.getWidth() * 0.08f, r.getHeight() * 0.12f);
        lcd::outline(g, b, 1.4f, true);
        lcd::fillRect(g, b.reduced(3.0f), on);
        return;
    }
    using namespace juce;
    auto face = r.reduced(1.6f).translated(0.0f, down ? 0.5f : 0.0f);
    if (rendered) {
        /* the Prophet-6's: a black cap with a small frosted lens set in its middle; lit, only the lens glows (from
         * inside: its middle near white, cyan towards its rim), a faint spill on the cap round it */
        Graphics::ScopedSaveState jss(g);
        g.addTransform(rvart::keyJitter(r, at));   /* (the lens sits where its key sits) */
        auto top = face.withHeight(face.getHeight() * 0.88f);   /* (the key's top: buttonBody draws its front wall below) */
        auto lens = top.reduced(top.getWidth() * 0.07f, top.getHeight() * 0.15f);   /* (the lens fills the top, a thin black rim round it) */
        const float rr = jmin(2.0f, lens.getHeight() * 0.3f);
        g.setColour(Colours::black.withAlpha(0.55f));               /* (its seat in the cap) */
        g.fillRoundedRectangle(lens.expanded(1.0f), rr + 1.0f);
        if (on) {
            g.setGradientFill(ColourGradient(Colour(0xff00d8ff).withAlpha(0.22f), lens.getCentreX(), lens.getCentreY(), Colours::transparentBlack,
                                             lens.getRight() + lens.getWidth() * 0.15f, lens.getCentreY(), true));
            g.fillRoundedRectangle(face.reduced(1.0f), 2.0f);
            ColourGradient lit(Colour(0xffe6feff), lens.getCentreX(), lens.getCentreY(), Colour(0xff0a8fb8), lens.getRight(), lens.getBottom(), true);
            lit.addColour(0.35, Colour(0xff5ae8ff));
            lit.addColour(0.7, Colour(0xff14c8f0));
            g.setGradientFill(lit);
            g.fillRoundedRectangle(lens, rr);
        } else {
            ColourGradient dk(Colour(0xff2c3236), lens.getCentreX(), lens.getY(), Colour(0xff0c0e10), lens.getCentreX(), lens.getBottom(), false);   /* (off: smoked glass, a shade lighter than the cap) */
            g.setGradientFill(dk);
            g.fillRoundedRectangle(lens, rr);
        }
        g.setColour(Colours::white.withAlpha(on ? 0.30f : 0.10f));   /* (the lens's glossy top edge) */
        g.drawLine(lens.getX() + rr, lens.getY() + 0.8f, lens.getRight() - rr, lens.getY() + 0.8f, 0.8f);
        if (down) {
            g.setColour(Colours::black.withAlpha(0.18f));
            g.fillRoundedRectangle(face, 1.8f);
        } else if (over) {
            g.setColour(Colours::white.withAlpha(0.04f));
            g.fillRoundedRectangle(face, 1.8f);
        }
        return;
    }
    if (on) {
        g.setGradientFill(ColourGradient((rendered ? Colour(0xff00d8ff) : Colour(0xffff2a10)).withAlpha(0.32f), r.getCentreX(), r.getCentreY(), Colours::transparentBlack,
                                         r.getRight() + r.getWidth() * 0.4f, r.getCentreY(), true));
        g.fillEllipse(r.expanded(r.getWidth() * 0.45f, r.getHeight() * 0.9f));
        ColourGradient lit(Colour(0xffffa070), face.getCentreX(), face.getCentreY() - face.getHeight() * 0.1f, Colour(0xffc81808),
                           face.getRight(), face.getBottom(), true);
        lit.addColour(0.45, Colour(0xffff4a1c));
        if (rendered) {                  /* (the OG look: its lit buttons cyan, the LCD's colour) */
            lit = ColourGradient(Colour(0xffd8fdff), face.getCentreX(), face.getCentreY() - face.getHeight() * 0.1f, Colour(0xff007ea8),
                                 face.getRight(), face.getBottom(), true);
            lit.addColour(0.45, Colour(0xff18dcff));
        }
        g.setGradientFill(lit);
        g.fillRoundedRectangle(face, 1.8f);
        g.setColour(Colours::white.withAlpha(0.28f));
        g.drawLine(face.getX() + 2.0f, face.getY() + 0.7f, face.getRight() - 2.0f, face.getY() + 0.7f, 1.0f);
    }
    if (down) {
        g.setColour(Colours::black.withAlpha(0.22f));
        g.fillRoundedRectangle(face, 1.8f);
    } else if (over) {
        g.setColour(Colours::white.withAlpha(0.04f));
        g.fillRoundedRectangle(face, 1.8f);
    }
}

/* An end cheek of bead-blasted, dark anodised aluminium (PROBLEM 6's own, no wood): a fine vertical brushing, the lamp's
 * soft sheen down it, a polished chamfer on the edge towards the panel and on the outer edge, two countersunk screws, a
 * few hairline marks. right: which side (the chamfers mirrored) */
/* a walnut end cheek: rendered pixel by pixel at the screen's density - the grain's long streaks, a ray fleck here and
 * there, the oiled finish's soft sheen; its inner edge rounded into shadow */
void drawWoodCheek(juce::Graphics &g, juce::Rectangle<float> r, bool right, int seed)
{
    using namespace juce;
    const float sc = jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int w = jmax(1, (int)std::ceil(r.getWidth() * sc)), h = jmax(1, (int)std::ceil(r.getHeight() * sc));
    Image img(Image::RGB, w, h, false);
    auto hsh = [seed](int a, int b) { uint32 x = (uint32)a * 374761393u + (uint32)b * 668265263u + (uint32)seed * 2246822519u;
                                       x = (x ^ (x >> 13)) * 1274126177u; return (float)((x ^ (x >> 16)) & 0xffff) / 65535.0f; };
    auto vn = [&](float x, float y) {    /* value noise, smooth */
        int xi = (int)std::floor(x), yi = (int)std::floor(y);
        float fx = x - (float)xi, fy = y - (float)yi;
        fx = fx * fx * (3.0f - 2.0f * fx); fy = fy * fy * (3.0f - 2.0f * fy);
        float a = hsh(xi, yi), b = hsh(xi + 1, yi), c = hsh(xi, yi + 1), d = hsh(xi + 1, yi + 1);
        return (a + (b - a) * fx) * (1.0f - fy) + (c + (d - c) * fx) * fy;
    };
    auto to8 = [](float c) { return (uint8)jlimit(0, 255, (int)(255.0f * std::pow(jlimit(0.0f, 1.0f, c), 1.0f / 2.2f) + 0.5f)); };
    {
        Image::BitmapData bd(img, Image::BitmapData::writeOnly);
        for (int y = 0; y < h; y++) {
            const float v = (float)y / sc;
            for (int x = 0; x < w; x++) {
                const float u = (float)x / sc, e = right ? u / r.getWidth() : 1.0f - u / r.getWidth();
                /* the grain: long lines down the cheek, swept into the walnut's arches and flames by a slow warp */
                float warp = 30.0f * (vn(v * 0.0032f, 3.1f) - 0.5f) + 9.0f * (vn(v * 0.012f, u * 0.03f + 7.0f) - 0.5f)
                             + 1.2f * (vn(v * 0.08f, u * 0.1f) - 0.5f);
                float gq = (u + warp) / (3.2f + 3.0f * vn(u * 0.05f + 2.0f, v * 0.004f)) + 0.35f * std::sin(v * 0.009f + (float)seed);
                float t = gq - std::floor(gq);
                float late = std::exp(-std::pow((t - 0.78f) / 0.12f, 2.0f));             /* (the dark late wood of each ring) */
                float figure = vn(u * 0.06f + 11.0f, v * 0.012f);                          /* (the figure: lighter and darker drifts) */
                float fibre = (vn((u + warp) * 2.5f, v * 0.05f) - 0.5f) * 0.16f;
                float pore = hsh((int)((u + warp) * 3.0f), (int)(v * 0.07f)) > 0.97f ? 0.84f : 1.0f;   /* (open pores: short dark dashes) */
                float swirl = vn(u * 0.035f + 4.0f, v * 0.0065f);
                float k = (0.68f + 0.58f * figure) * (1.0f - 0.48f * late) * (1.0f - 0.35f * std::max(0.0f, swirl - 0.55f) * 2.2f) * (1.0f + fibre) * pore;
                float rr = 0.225f * k, gg = 0.100f * k, bb = 0.046f * k;
                /* oiled satin: a soft sheen down the middle; the inner edge rounded over, catching the lamp, then its shadow */
                float sheen = 0.018f * std::exp(-std::pow((e - 0.55f) / 0.22f, 2.0f)) * (0.6f + 0.4f * vn(v * 0.01f, 5.0f));
                float edge = e < 0.10f ? 0.55f + 4.5f * e : 1.0f;
                float lip = std::exp(-std::pow((e - 0.11f) / 0.025f, 2.0f)) * 0.03f;
                float outer = e > 0.92f ? 1.0f - (e - 0.92f) * 4.0f : 1.0f;
                float fall = 0.9f + 0.1f * (1.0f - v / r.getHeight());
                rr = (rr * edge * outer + sheen + lip) * fall;
                gg = (gg * edge * outer + sheen * 0.8f + lip * 0.85f) * fall;
                bb = (bb * edge * outer + sheen * 0.6f + lip * 0.7f) * fall;
                bd.setPixelColour(x, y, Colour(to8(rr), to8(gg), to8(bb)));
            }
        }
    }
    g.drawImage(img, r, RectanglePlacement::stretchToFit);
}

void drawMetalCheek(juce::Graphics &g, juce::Rectangle<float> r, bool right, int seed)
{
    using namespace juce;
    Random rnd(seed * 811 + 5);
    ColourGradient base(Colour(0xff4a4b4f), r.getX(), r.getY(), Colour(0xff26272a), r.getX(), r.getBottom(), false);
    base.addColour(0.35, Colour(0xff3d3e42));
    g.setGradientFill(base);
    g.fillRect(r);
    /* the brushing: fine vertical streaks, lighter and darker */
    for (int i = 0; i < (int)(r.getWidth() * 3.0f); i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth();
        float y0 = r.getY() + rnd.nextFloat() * r.getHeight() * 0.6f, len = r.getHeight() * (0.2f + 0.8f * rnd.nextFloat());
        bool lite = rnd.nextBool();
        g.setColour((lite ? Colours::white : Colours::black).withAlpha(lite ? 0.025f + 0.04f * rnd.nextFloat() : 0.06f + 0.08f * rnd.nextFloat()));
        g.fillRect(x, y0, 0.6f + 0.6f * rnd.nextFloat(), len);
    }
    /* the lamp's sheen: a broad soft band across the upper part, brighter on the left cheek (the lamp is up-left) */
    ColourGradient sheen(Colours::white.withAlpha(0.0f), r.getX(), r.getY() + r.getHeight() * 0.05f, Colours::white.withAlpha(0.0f), r.getX(),
                         r.getY() + r.getHeight() * 0.55f, false);
    sheen.addColour(0.35, Colours::white.withAlpha(right ? 0.05f : 0.11f));
    g.setGradientFill(sheen);
    g.fillRect(r);
    /* the chamfers: a bright polished edge where it meets the panel and on the outside, a dark seam beyond */
    float inner = right ? r.getX() : r.getRight(), outer = right ? r.getRight() : r.getX(), dir = right ? 1.0f : -1.0f;
    for (int i = 0; i < 3; i++) {
        float a = 0.38f - 0.11f * (float)i;
        g.setColour(Colour(0xffe8e6e0).withAlpha(a * (right ? 0.7f : 1.0f)));
        g.fillRect(Rectangle<float>(inner + dir * (1.0f + (float)i) - (right ? 0.0f : 1.0f), r.getY(), 1.0f, r.getHeight()));
        g.setColour(Colour(0xffe8e6e0).withAlpha(a * 0.5f));
        g.fillRect(Rectangle<float>(outer - dir * (2.0f + (float)i) - (right ? 1.0f : 0.0f), r.getY(), 1.0f, r.getHeight()));
    }
    g.setColour(Colours::black.withAlpha(0.7f));
    g.fillRect(Rectangle<float>(right ? r.getX() : r.getRight() - 1.0f, r.getY(), 1.0f, r.getHeight()));
    g.fillRect(Rectangle<float>(right ? r.getRight() - 1.0f : r.getX(), r.getY(), 1.0f, r.getHeight()));
    /* the top and bottom ends a hair darker (the edges rounded off) */
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.35f), 0, r.getY(), Colours::transparentBlack, 0, r.getY() + 10.0f, false));
    g.fillRect(r.withHeight(10.0f));
    g.setGradientFill(ColourGradient(Colours::transparentBlack, 0, r.getBottom() - 12.0f, Colours::black.withAlpha(0.45f), 0, r.getBottom(), false));
    g.fillRect(r.withTop(r.getBottom() - 12.0f));
    /* a few hairline marks of use */
    for (int i = 0; i < 4; i++) {
        float x = r.getX() + 6.0f + rnd.nextFloat() * (r.getWidth() - 12.0f), y = r.getY() + 30.0f + rnd.nextFloat() * (r.getHeight() - 60.0f);
        float ang = -0.4f + rnd.nextFloat() * 0.8f, len = 4.0f + rnd.nextFloat() * 12.0f;
        g.setColour(Colours::white.withAlpha(0.10f + 0.08f * rnd.nextFloat()));
        g.drawLine(x, y, x + std::sin(ang) * len, y + std::cos(ang) * len, 0.6f);
    }
    /* two countersunk screws */
    for (float fy : {0.12f, 0.88f})
        drawScrew(g, {r.getCentreX(), r.getY() + r.getHeight() * fy}, 5.0f);
}

void drawScrew(juce::Graphics &g, juce::Point<float> c, float rr)
{
    using namespace juce;
    Random rnd((int64)(c.x * 13.0f + c.y * 7.0f));
    g.setColour(Colours::black.withAlpha(0.6f));
    g.fillEllipse(Rectangle<float>(rr * 2.3f, rr * 2.3f).withCentre(c.translated(0.4f, 0.7f)));
    ColourGradient hg(Colour(0xffd6d3cb), c.x - rr * 0.5f, c.y - rr * 0.6f, Colour(0xff3c3b38), c.x + rr, c.y + rr, true);
    hg.addColour(0.35, Colour(0xff95928a));
    g.setGradientFill(hg);
    g.fillEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(c));
    float a = 0.4f + rnd.nextFloat();
    Path p;
    p.addRoundedRectangle(-rr * 0.75f, -rr * 0.13f, rr * 1.5f, rr * 0.26f, rr * 0.05f);
    g.setColour(Colour(0xff121212));
    g.fillPath(p, AffineTransform::rotation(a).translated(c));
    g.setColour(Colours::white.withAlpha(0.22f));
    g.strokePath(p, PathStrokeType(rr * 0.05f), AffineTransform::rotation(a).translated(c.translated(rr * 0.04f, rr * 0.06f)));
}

void drawLed(juce::Graphics &g, juce::Point<float> c, float r, float level)   /* a small square red LED */
{
    if (lcd::active) {                   /* the LCD: an arrow, lit when chosen */
        juce::Path p;
        p.addTriangle(c.x - r * 0.9f, c.y - r * 1.15f, c.x - r * 0.9f, c.y + r * 1.15f, c.x + r * 1.1f, c.y);
        lcd::fill(g, p, level > 0.5f);
        return;
    }
    using namespace juce;
    level = jlimit(0.0f, 1.0f, level);
    auto body = Rectangle<float>(r * 2.6f, r * 1.9f).withCentre(c);
    if (level > 0.02f) {
        g.setGradientFill(ColourGradient((rendered ? Colour(0xff10d8ff) : Colour(0xffff3a1a)).withAlpha(0.6f * level), c.x, c.y, Colours::transparentBlack, c.x + r * 3.4f, c.y, true));
        g.fillEllipse(Rectangle<float>(r * 7.0f, r * 6.0f).withCentre(c));
    }
    g.setColour(Colours::black.withAlpha(0.85f));
    g.fillRoundedRectangle(body.expanded(1.0f), 1.5f);
    if (rendered)                        /* (the OG look: its LEDs cyan, like its digits) */
        g.setGradientFill(ColourGradient(Colour(0xff0f3c46).interpolatedWith(Colour(0xffd0fcff), level), c.x, c.y,
                                         Colour(0xff08262d).interpolatedWith(Colour(0xff12c8f0), level), body.getRight(), body.getBottom(), true));
    else
        g.setGradientFill(ColourGradient(Colour(0xff5a1510).interpolatedWith(Colour(0xffffb070), level), c.x, c.y,
                                         Colour(0xff3a0c09).interpolatedWith(Colour(0xffff2a10), level), body.getRight(), body.getBottom(), true));
    g.fillRoundedRectangle(body, 1.2f);
    g.setColour(Colours::white.withAlpha(0.10f + 0.2f * level));
    g.fillRect(body.reduced(body.getWidth() * 0.2f, 0.0f).withHeight(body.getHeight() * 0.3f).translated(0.0f, 0.6f));
}

void drawButton(juce::Graphics &g, juce::Rectangle<float> r, bool on, bool down, bool over, bool)
{
    if (lcd::active) {
        juce::ignoreUnused(down, over);
        auto b = r.reduced(r.getWidth() * 0.08f, r.getHeight() * 0.12f);
        lcd::outline(g, b, 1.4f, true);
        lcd::fillRect(g, b.reduced(3.0f), on);
        return;
    }
    using namespace juce;
    if (on) {                            /* its light spills onto the panel */
        g.setGradientFill(ColourGradient((rendered ? Colour(0xff10d8ff) : Colour(0xffff3010)).withAlpha(0.45f), r.getCentreX(), r.getCentreY(), Colours::transparentBlack,
                                         r.getRight() + r.getWidth() * 0.35f, r.getCentreY(), true));
        g.fillEllipse(r.expanded(r.getWidth() * 0.45f, r.getHeight() * 1.0f));
    }
    g.setColour(Colours::black.withAlpha(0.7f));
    g.fillRoundedRectangle(r.translated(0.8f, 2.0f).expanded(0.5f), 3.5f);
    g.setColour(Colour(0xff050505));     /* the black rim */
    g.fillRoundedRectangle(r, 3.5f);
    auto face = r.reduced(1.6f).translated(0.0f, down ? 0.8f : 0.0f);
    if (on) {
        ColourGradient lit(Colour(0xffffb45a), face.getCentreX(), face.getCentreY(), Colour(0xffe2230c), face.getRight(), face.getBottom(), true);
        lit.addColour(0.45, Colour(0xffff6a26));
        if (rendered) {
            lit = ColourGradient(Colour(0xffd8fdff), face.getCentreX(), face.getCentreY(), Colour(0xff007ea8), face.getRight(), face.getBottom(), true);
            lit.addColour(0.45, Colour(0xff18dcff));
        }
        g.setGradientFill(lit);
    } else
        g.setGradientFill(ColourGradient(Colour(0xff2b2c2f), face.getX(), face.getY(), Colour(0xff111113), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle(face, 2.5f);
    g.setColour(Colours::white.withAlpha(on ? 0.25f : 0.10f));
    g.drawLine(face.getX() + 2.5f, face.getY() + 0.8f, face.getRight() - 2.5f, face.getY() + 0.8f, 1.0f);
    if (over && !down) {
        g.setColour(Colours::white.withAlpha(0.05f));
        g.fillRoundedRectangle(face, 2.5f);
    }
}

/* a Prophet-6 key (the program keys, BANK and TENS SELECT; dark: GLIDE, UNISON): upright, sunk in a black gap, its
 * top face above, its sloping front face below, a round red LED in the top face */
/* The classic's stepped key, seen from above and a little in front, the lamp up and to the left: a raised back block
 * with its LED (a red dome in a hole), a lower front with a flat landing framed by moulded, textured slopes; set in a
 * black slot. Each facet lit flat, its matte plastic's grain, the edges catching the light. */
void drawStepKey(juce::Graphics &g, juce::Rectangle<float> r, juce::Colour base, bool led, bool hasLed, bool down, bool over)
{
    using namespace juce;
    r = r.withSizeKeepingCentre(jmin(r.getWidth(), 37.0f), r.getHeight());      /* (the classic's: room between the keys) */
    const float sc = jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    g.setColour(Colour(0xff050505));                                             /* the slot */
    g.fillRoundedRectangle(r.expanded(2.2f, 2.0f).translated(0.0f, 0.6f), 2.0f);
    /* each key a moulded part of its own: sitting a hair aside or askew in its slot, its plastic a shade off */
    Random jr((int)(r.getX() * 13.0f) * 7919 + (int)(r.getY() * 7.0f) + 11);
    const float jx = (jr.nextFloat() - 0.5f) * 1.8f, jy = (jr.nextFloat() - 0.5f) * 1.2f, jang = (jr.nextFloat() - 0.5f) * 0.045f;
    const float grime = jr.nextFloat() * jr.nextFloat(), yel = jr.nextFloat() < 0.3f ? 0.04f * jr.nextFloat() : 0.0f;
    base = base.withMultipliedBrightness(0.96f + 0.08f * jr.nextFloat());
    if (yel > 0.0f) base = base.interpolatedWith(Colour(0xffb8ad8c), yel * 4.0f);   /* (a few a touch yellowed) */
    Graphics::ScopedSaveState jss(g);
    g.addTransform(AffineTransform::rotation(jang, r.getCentreX(), r.getCentreY()).translated(jx, jy));
    auto k = r.translated(0.0f, down ? 0.9f : 0.0f);
    if (down) base = base.darker(0.08f);
    const float w = k.getWidth(), h = k.getHeight(), x0 = k.getX(), y0 = k.getY();
    auto shade = [&](float f) { return base.withMultipliedBrightness(f); };
    const float backB = y0 + h * 0.44f, stepB = backB + h * 0.035f;             /* (the back block, its step's face) */
    const float lx0 = x0 + w * 0.17f, lx1 = x0 + w * 0.83f, ly1 = y0 + h * 0.80f;   /* (the landing) */
    /* the front: its slopes as four trapezoids round the landing */
    auto quad = [&](Point<float> a, Point<float> b, Point<float> c, Point<float> d, Colour col) {
        Path p; p.startNewSubPath(a); p.lineTo(b); p.lineTo(c); p.lineTo(d); p.closeSubPath();
        g.setColour(col); g.fillPath(p);
    };
    const float fy0 = stepB, fy1 = y0 + h;
    quad({x0, fy0}, {lx0, fy0}, {lx0, ly1}, {x0, fy1}, shade(1.04f));                 /* left slope: towards the lamp */
    quad({lx1, fy0}, {x0 + w, fy0}, {x0 + w, fy1}, {lx1, ly1}, shade(0.80f));         /* right slope: away */
    quad({x0, fy1}, {lx0, ly1}, {lx1, ly1}, {x0 + w, fy1}, shade(0.86f));             /* front slope */
    g.setGradientFill(ColourGradient(shade(1.00f), 0.0f, fy0, shade(0.95f), 0.0f, ly1, false));
    g.fillRect(Rectangle<float>(lx0, fy0, lx1 - lx0, ly1 - fy0));                      /* the landing */
    g.setColour(shade(0.74f));                                                         /* the step's face, under the block */
    g.fillRect(Rectangle<float>(x0, backB, w, stepB - backB));
    g.setGradientFill(ColourGradient(shade(1.07f), 0.0f, y0, shade(1.0f), 0.0f, backB, false));
    g.fillRoundedRectangle(Rectangle<float>(x0, y0, w, backB - y0 + 0.5f), 1.2f);       /* the back block's top */
    /* the grain: the slopes moulded rough, the tops a fine matte */
    {
        Random rnd((int)(x0 * 31.0f + y0 * 17.0f));
        const int n = (int)(w * h * 0.9f);
        for (int i = 0; i < n; i++) {
            float px = x0 + rnd.nextFloat() * w, py = y0 + rnd.nextFloat() * h;
            bool slope = py > stepB && (px < lx0 || px > lx1 || py > ly1);
            float a = (slope ? 0.04f + 0.04f * rnd.nextFloat() : 0.02f + 0.02f * rnd.nextFloat()) * (base.getBrightness() < 0.3f ? 0.35f : 1.0f);
            g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(a));
            g.fillRect(px, py, 1.0f / sc, 1.0f / sc);
        }
    }
    if (grime > 0.15f) {                 /* (where the finger lands: a little grime, a shine worn in) */
        auto pc = Point<float>(k.getCentreX() + (jr.nextFloat() - 0.5f) * w * 0.2f, (stepB + ly1) * 0.5f);
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.10f * grime), pc.x, pc.y, Colours::transparentBlack, pc.x + w * 0.35f, pc.y, true));
        g.fillEllipse(Rectangle<float>(w * 0.7f, (ly1 - stepB) * 1.1f).withCentre(pc));
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.07f * grime), pc.x - 1.0f, pc.y - 1.0f, Colours::transparentWhite, pc.x + w * 0.2f, pc.y, true));
        g.fillEllipse(Rectangle<float>(w * 0.4f, (ly1 - stepB) * 0.6f).withCentre(pc.translated(-1.0f, -1.0f)));
    }
    /* the edges: lit towards the lamp, dark away */
    g.setColour(Colours::white.withAlpha(0.35f));
    g.drawLine(x0 + 1.0f, y0 + 0.6f, x0 + w - 1.5f, y0 + 0.6f, 0.8f);                 /* back block's top edge */
    g.drawLine(x0 + 0.6f, y0 + 1.0f, x0 + 0.6f, backB, 0.8f);
    g.setColour(Colours::white.withAlpha(0.22f));
    g.drawLine(lx0, fy0 + 0.4f, lx1, fy0 + 0.4f, 0.7f);                                /* landing's back edge */
    g.drawLine(lx0, fy0, lx0, ly1, 0.6f);                                              /* its left fold */
    g.setColour(Colours::black.withAlpha(0.22f));
    g.drawLine(lx1, fy0, lx1, ly1, 0.6f);
    g.drawLine(lx0, ly1, lx1, ly1, 0.6f);
    g.setColour(Colours::black.withAlpha(0.55f));
    g.drawRoundedRectangle(k, 1.2f, 0.8f);
    if (over && !down) {
        g.setColour(Colours::white.withAlpha(0.05f));
        g.fillRoundedRectangle(k, 1.2f);
    }
    if (hasLed) {                        /* the LED: a red dome in its hole in the back block */
        auto c = Point<float>(k.getCentreX(), y0 + (backB - y0) * 0.52f);
        float lr = jmin(w * 0.10f, (backB - y0) * 0.30f, 4.0f);
        if (led) {
            g.setGradientFill(ColourGradient(Colour(0xff10d8ff).withAlpha(0.55f), c.x, c.y, Colours::transparentBlack, c.x + lr * 4.2f, c.y, true));
            g.fillEllipse(Rectangle<float>(lr * 8.4f, lr * 8.4f).withCentre(c));
        }
        g.setColour(Colours::black.withAlpha(0.65f));
        g.fillEllipse(Rectangle<float>(lr * 2.7f, lr * 2.5f).withCentre(c.translated(0.0f, -0.2f)));
        g.setGradientFill(ColourGradient(led ? Colour(0xffd8fdff) : Colour(0xff1c6a78), c.x - lr * 0.4f, c.y - lr * 0.45f,
                                         led ? Colour(0xff10c4ee) : Colour(0xff06242b), c.x + lr * 0.9f, c.y + lr, true));   /* (cyan, like the digits) */
        g.fillEllipse(Rectangle<float>(lr * 2.1f, lr * 2.1f).withCentre(c));
        g.setColour(Colours::white.withAlpha(led ? 0.75f : 0.45f));                    /* (the dome's glints) */
        g.fillEllipse(Rectangle<float>(lr * 0.65f, lr * 0.5f).withCentre(c.translated(-lr * 0.38f, -lr * 0.42f)));
        g.setColour(Colours::white.withAlpha(0.18f));
        g.fillEllipse(Rectangle<float>(lr * 0.5f, lr * 0.35f).withCentre(c.translated(lr * 0.35f, lr * 0.45f)));
    }
}

void drawKeycap(juce::Graphics &g, juce::Rectangle<float> r, bool led, bool hasLed, bool down, bool over, bool dark)
{
    if (lcd::active) {                   /* the LCD: a key's frame; lit, a bar fills its upper half */
        juce::ignoreUnused(down, over, dark);
        auto b = r.reduced(r.getWidth() * 0.12f, r.getHeight() * 0.18f);
        lcd::outline(g, b, 1.5f, true, 2.0f);
        if (hasLed)
            lcd::fillRect(g, b.reduced(4.0f).withHeight(b.getHeight() * 0.42f), led);
        return;
    }
    using namespace juce;
    if (rendered) {                      /* the classic's stepped keys (grey, black; red for WRITE) */
        drawStepKey(g, r, dark ? Colour(0xff1f2023) : Colour(0xffa4a5a8), led, hasLed, down, over);
        return;
    }
    g.setColour(Colour(0xff050505));     /* the gap around it */
    g.fillRoundedRectangle(r.expanded(2.5f), 3.5f);
    auto key = r.translated(0.0f, down ? 1.2f : 0.0f);
    Colour topA = dark ? Colour(0xff2e2f32) : Colour(0xffcfcfcb), topB = dark ? Colour(0xff222326) : Colour(0xffbdbdb9);
    Colour frontA = dark ? Colour(0xff1a1b1d) : Colour(0xffb0b0ac), frontB = dark ? Colour(0xff101112) : Colour(0xff9d9d99);
    float split = key.getY() + key.getHeight() * (down ? 0.70f : 0.64f);
    auto front = key.withTop(split);
    auto top = key.withBottom(split);
    g.setGradientFill(ColourGradient(frontA, front.getX(), front.getY(), frontB, front.getX(), front.getBottom(), false));
    g.fillRoundedRectangle(front, 2.0f);
    g.fillRect(front.withHeight(3.0f));
    g.setGradientFill(ColourGradient(topA, top.getX(), top.getY(), topB, top.getX(), top.getBottom(), false));
    g.fillRoundedRectangle(top, 2.0f);
    g.fillRect(top.withTop(top.getBottom() - 3.0f));
    g.setColour(Colours::white.withAlpha(dark ? 0.10f : 0.55f));          /* the edge between the faces catches the light */
    g.drawLine(key.getX() + 1.5f, split, key.getRight() - 1.5f, split, 1.0f);
    g.setColour(Colours::black.withAlpha(dark ? 0.6f : 0.18f));
    g.drawLine(key.getX() + 1.5f, split + 1.0f, key.getRight() - 1.5f, split + 1.0f, 1.0f);
    g.setColour(Colours::white.withAlpha(dark ? 0.12f : 0.6f));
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
            g.setGradientFill(ColourGradient(Colour(0xffff2a10).withAlpha(0.65f), c.x, c.y, Colours::transparentBlack, c.x + lr * 3.8f, c.y, true));
            g.fillEllipse(Rectangle<float>(lr * 7.6f, lr * 7.6f).withCentre(c));
        }
        g.setColour(dark ? Colour(0xff0a0a0a) : Colour(0xff4a4a48));
        g.fillEllipse(Rectangle<float>(lr * 2.7f, lr * 2.7f).withCentre(c));
        g.setGradientFill(ColourGradient(led ? Colour(0xffffb080) : Colour(0xff8a1c14), c.x - lr * 0.3f, c.y - lr * 0.35f,
                                         led ? Colour(0xffe8200c) : Colour(0xff40100c), c.x + lr, c.y + lr, true));
        g.fillEllipse(Rectangle<float>(lr * 2.0f, lr * 2.0f).withCentre(c));
    }
}

void drawLegend(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float size, juce::Justification j)
{
    if (lcd::active) {                   /* the LCD: the 5x7 dot matrix */
        lcd::text(g, t.toUpperCase(), r.reduced(2.0f, 0.0f), size >= 11.0f ? 1.35f : size >= 10.0f ? 1.15f : 1.05f, j);   /* (one print size for all legends) */
        return;
    }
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

/* the digits' colour: red, or in the OG look cyan (the LCD's, its lit buttons') */
static juce::Colour segOnC() { return rendered ? juce::Colour(0xff36e8ff) : col::segOn; }
static juce::Colour segOffC() { return rendered ? juce::Colour(0xff0a2c33) : col::segOff; }

void drawSegWindow(juce::Graphics &g, juce::Rectangle<float> r)
{
    if (lcd::active) {                   /* the LCD: no window of its own, the glass is the display; a thin frame */
        lcd::outline(g, r.expanded(2.0f), 1.0f, true, 2.0f);
        return;
    }
    using namespace juce;
    g.setColour(Colour(0xff0a0a0b));
    g.fillRoundedRectangle(r.expanded(3.0f), 3.0f);
    g.setColour(Colours::white.withAlpha(0.10f));
    g.drawRoundedRectangle(r.expanded(3.0f), 3.0f, 1.0f);
    g.setGradientFill(ColourGradient(rendered ? Colour(0xff06191d) : Colour(0xff230604), r.getX(), r.getY(), rendered ? Colour(0xff030b0d) : Colour(0xff120303), r.getX(), r.getBottom(), false));
    g.fillRect(r);
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.06f), r.getX(), r.getY(), Colours::transparentWhite, r.getX(),
                                     r.getY() + r.getHeight() * 0.45f, false));
    g.fillRect(r.withHeight(r.getHeight() * 0.45f));
}

/* the display's glass, over its digits (the OG look): a home studio's room in it - the window's soft square of
 * daylight off to one side, the lamp's sheen in a band across, the bezel's lip catching the light, a little dust and a
 * smear where a thumb has been; each display its own */
void drawSegGlass(juce::Graphics &g, juce::Rectangle<float> r)
{
    using namespace juce;
    if (lcd::active || !rendered)
        return;
    Random rnd((int)(r.getX() * 3.0f) * 131 + (int)(r.getWidth() * 7.0f));
    Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(r.toNearestInt());
    const float w = r.getWidth(), h = r.getHeight();
    /* the window: daylight far out of focus, no edges - a soft cool glow, wider than tall */
    {
        float wx = r.getX() + w * (0.55f + 0.3f * rnd.nextFloat()), wy = r.getY() + h * (0.05f + 0.15f * rnd.nextFloat());
        float rx = jmax(h * 1.2f, w * 0.30f);
        ColourGradient wg(Colour(0xffe8f0ff).withAlpha(0.11f), wx, wy, Colour(0xffe8f0ff).withAlpha(0.0f), wx + rx, wy, true);
        wg.addColour(0.55, Colour(0xffe8f0ff).withAlpha(0.07f));
        g.setGradientFill(wg);
        g.fillEllipse(Rectangle<float>(rx * 2.0f, rx * 1.1f).withCentre({ wx, wy }));
    }
    /* the lamp: a broad, soft streak, slightly slanted, fading out at both sides and towards the foot */
    {
        float bx = r.getX() + w * (0.12f + 0.25f * rnd.nextFloat()), bw = jmax(h * 0.9f, w * 0.16f);
        Path band;
        band.startNewSubPath(bx, r.getBottom());
        band.lineTo(bx + h * 0.45f, r.getY());
        band.lineTo(bx + h * 0.45f + bw, r.getY());
        band.lineTo(bx + bw, r.getBottom());
        band.closeSubPath();
        ColourGradient bg(Colours::white.withAlpha(0.0f), bx, r.getY(), Colours::white.withAlpha(0.0f), bx + bw + h * 0.45f, r.getY(), false);
        bg.addColour(0.30, Colours::white.withAlpha(0.02f));
        bg.addColour(0.40, Colours::white.withAlpha(0.10f));
        bg.addColour(0.50, Colours::white.withAlpha(0.13f));
        bg.addColour(0.62, Colours::white.withAlpha(0.10f));
        bg.addColour(0.72, Colours::white.withAlpha(0.02f));
        g.setGradientFill(bg);
        g.fillPath(band);
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.0f), 0.0f, r.getY() + h * 0.4f, Colours::black.withAlpha(0.10f), 0.0f, r.getBottom(), false));
        g.fillPath(band);   /* (fading to the foot: the band's lower end dims) */
    }
    /* the glass's top half a touch brighter (the room above), its lip lit, its foot in the bezel's shadow */
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.07f), 0.0f, r.getY(), Colours::transparentWhite, 0.0f, r.getY() + h * 0.5f, false));
    g.fillRect(r);
    g.setColour(Colours::white.withAlpha(0.16f));
    g.drawHorizontalLine((int)r.getY(), r.getX() + 1.0f, r.getRight() - 1.0f);
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.35f), 0.0f, r.getY(), Colours::transparentBlack, 0.0f, r.getY() + 3.0f, false));
    g.fillRect(r.withHeight(3.0f));
    /* a smear (a thumb, wiped) and the dust on it */
    if (rnd.nextFloat() < 0.7f) {
        auto c = Point<float>(r.getX() + w * (0.15f + 0.7f * rnd.nextFloat()), r.getY() + h * (0.3f + 0.5f * rnd.nextFloat()));
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.035f), c.x, c.y, Colours::transparentWhite, c.x + h * 0.6f, c.y, true));
        g.fillEllipse(Rectangle<float>(h * 1.3f, h * 0.9f).withCentre(c));
    }
    for (int i = 0, n = (int)(w * h / 400.0f); i < n; i++) {   /* (a little dust, mostly near the rim) */
        float x = r.getX() + rnd.nextFloat() * w, y = r.getY() + rnd.nextFloat() * h, sz = 0.5f + 0.9f * rnd.nextFloat() * rnd.nextFloat();
        if (rnd.nextFloat() < 0.7f) { if (rnd.nextBool()) y = rnd.nextBool() ? r.getY() + rnd.nextFloat() * h * 0.15f : r.getBottom() - rnd.nextFloat() * h * 0.15f; else x = rnd.nextBool() ? r.getX() + rnd.nextFloat() * w * 0.06f : r.getRight() - rnd.nextFloat() * w * 0.06f; }
        g.setColour(Colours::white.withAlpha(0.10f + 0.18f * rnd.nextFloat()));
        g.fillEllipse(x, y, sz, sz);
    }
}

/* a lit segment, as a diffused LED shows it: a soft bloom round it, its face even, its edge a shade deeper */
static void litSegment(juce::Graphics &g, const juce::Path &seg, float t)
{
    using namespace juce;
    for (int i = 4; i >= 1; i--) {
        g.setColour(segOnC().withAlpha(0.055f));
        g.strokePath(seg, PathStrokeType(t * 0.32f * (float)i, PathStrokeType::curved, PathStrokeType::rounded));
    }
    g.setColour(segOnC());
    g.fillPath(seg);
    g.setColour(segOnC().interpolatedWith(Colours::white, 0.35f).withAlpha(0.35f));   /* (the face: a touch brighter inside) */
    auto b = seg.getBounds();
    g.saveState();
    g.reduceClipRegion(seg);
    g.fillRect(b.reduced(b.getWidth() * 0.22f, b.getHeight() * 0.22f));
    g.restoreState();
    g.setColour(segOnC().darker(0.5f).withAlpha(0.45f));
    g.strokePath(seg, PathStrokeType(jmax(0.4f, t * 0.06f)));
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
            if (lcd::active) {
                lcd::fill(g, segs[s], lit);
                continue;
            }
            if (lit && rendered) {
                litSegment(g, segs[s], t);
                continue;
            }
            if (lit) {
                g.setColour(segOnC().withAlpha(0.28f));
                g.strokePath(segs[s], PathStrokeType(t * 0.9f, PathStrokeType::mitered, PathStrokeType::rounded));
            }
            g.setColour(lit ? segOnC() : segOffC());
            g.fillPath(segs[s]);
        }
        auto dp = Rectangle<float>(t, t).withCentre({x + w + t * 0.55f, y + h - t * 0.5f});
        if (lcd::active) {
            juce::Path pp;
            pp.addEllipse(dp);
            lcd::fill(g, pp, cs[(size_t)i].second);
            continue;
        }
        g.setColour(cs[(size_t)i].second ? segOnC() : segOffC());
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
            if (lcd::active) {
                lcd::fill(g, segs[s], lit);
                continue;
            }
            if (lit && rendered) {
                litSegment(g, segs[s], t);
                continue;
            }
            if (lit) {
                g.setColour(segOnC().withAlpha(0.25f));
                g.strokePath(segs[s], PathStrokeType(t * 0.8f, PathStrokeType::mitered, PathStrokeType::rounded));
            }
            g.setColour(lit ? segOnC() : segOffC().withAlpha(0.55f));
            g.fillPath(segs[s]);
        }
        auto dp = Rectangle<float>(t, t).withCentre({x + w + t * 0.7f, y + h - t * 0.5f});
        if (lcd::active) {
            juce::Path pp;
            pp.addEllipse(dp);
            lcd::fill(g, pp, cs[(size_t)i].second);
            continue;
        }
        g.setColour(cs[(size_t)i].second ? segOnC() : segOffC());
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
    if (lcd::active) {                   /* the LCD: a rounded frame, its name in the dot matrix set into its top line, left */
        using namespace juce;
        auto r = sr.toFloat().reduced(0.5f);
        const float px = lcd::dotFor(11.0f * printScale * 0.80f), tw = juce::jmin(lcd::textWidth(title, px), r.getWidth() - 36.0f), rad = 7.0f;
        const float gl = r.getX() + 12.0f, gr = gl + tw + 12.0f;
        szoom::record(r, Rectangle<float>(gl, r.getY() - 10.0f, gr - gl, 20.0f));
        Path p;
        p.startNewSubPath(gr, r.getY());
        p.lineTo(r.getRight() - rad, r.getY());
        p.quadraticTo(r.getRight(), r.getY(), r.getRight(), r.getY() + rad);
        p.lineTo(r.getRight(), r.getBottom() - rad);
        p.quadraticTo(r.getRight(), r.getBottom(), r.getRight() - rad, r.getBottom());
        p.lineTo(r.getX() + rad, r.getBottom());
        p.quadraticTo(r.getX(), r.getBottom(), r.getX(), r.getBottom() - rad);
        p.lineTo(r.getX(), r.getY() + rad);
        p.quadraticTo(r.getX(), r.getY(), r.getX() + rad, r.getY());
        p.lineTo(gl, r.getY());
        Path st;
        PathStrokeType(1.5f).createStrokedPath(st, p);
        lcd::fill(g, st, true);
        lcd::text(g, title.toUpperCase(), Rectangle<float>(gl + 6.0f, r.getY() - 10.0f, tw, 20.0f), px, Justification::centredLeft);
        return;
    }
    using namespace juce;
    auto r = sr.toFloat().reduced(0.5f);
    auto f = font(Face::title, 11.5f * printScale).withExtraKerningFactor(0.06f);
    float tw = textWidth(f, title), cx = r.getCentreX(), gl = cx - tw * 0.5f - 6.0f, gr = cx + tw * 0.5f + 6.0f, rad = 6.0f;
    szoom::record(r, Rectangle<float>(gl, r.getY() - 10.0f, gr - gl + 12.0f, 20.0f));   /* (the section zoom: a click on its name) */
    Path p;
    p.startNewSubPath(gr, r.getY());
    p.lineTo(r.getRight() - rad, r.getY());
    p.quadraticTo(r.getRight(), r.getY(), r.getRight(), r.getY() + rad);
    p.lineTo(r.getRight(), r.getBottom() - rad);
    p.quadraticTo(r.getRight(), r.getBottom(), r.getRight() - rad, r.getBottom());
    p.lineTo(r.getX() + rad, r.getBottom());
    p.quadraticTo(r.getX(), r.getBottom(), r.getX(), r.getBottom() - rad);
    p.lineTo(r.getX(), r.getY() + rad);
    p.quadraticTo(r.getX(), r.getY(), r.getX() + rad, r.getY());
    p.lineTo(gl, r.getY());
    g.setColour(col::frame);             /* (white frames, the names white) */
    g.strokePath(p, PathStrokeType(rendered ? 1.6f : 1.4f));
    g.setColour(col::legend);
    g.setFont(f);
    g.drawText(title, Rectangle<float>(gl, r.getY() - 10.0f, gr - gl, 20.0f), Justification::centred, false);
}

void drawPanelFace(juce::Graphics &g, juce::Rectangle<float> r, int dots, int seed)
{
    if (lcd::active) {                   /* the LCD's glass: lit brighter in the middle, darker to the edges */
        using namespace juce;
        juce::ignoreUnused(dots, seed);
        g.setGradientFill(ColourGradient(lcd::glassCentre(), r.getCentreX(), r.getCentreY(), lcd::glassEdge(),
                                         r.getX() - r.getWidth() * 0.08f, r.getY(), true));
        g.fillRect(r);
        for (float lx : {0.22f, 0.78f}) {  /* the backlight's two lamps, low behind the glass */
            auto lc = Point<float>(r.getX() + r.getWidth() * lx, r.getBottom());
            g.setGradientFill(ColourGradient((lcd::dark ? Colours::white : lcd::glassCentre()).withAlpha(lcd::dark ? 0.025f : 0.10f), lc.x, lc.y,
                                             Colours::transparentWhite, lc.x + r.getWidth() * 0.25f, lc.y, true));
            g.fillRect(r);
        }
        return;
    }
    using namespace juce;
    if (rendered)                        /* (the desktop panel: the classic's graphite powder coat) */
        g.setGradientFill(ColourGradient(Colour(0xff35363a), 0.0f, r.getY(), Colour(0xff28292c), 0.0f, r.getBottom(), false));
    else
        g.setGradientFill(ColourGradient(col::panelTop, 0.0f, r.getY(), col::panelBottom, 0.0f, r.getBottom(), false));
    g.fillRect(r);
    if (rendered)                        /* the powder coat, the lamp mirrored in it pixel by pixel */
        p67coat::coatSheet(g, r, jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), Colour(0xff2e2f32), false);
    Random rnd(seed);                    /* a matte finish */
    for (int i = 0; i < dots; i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.025f + 0.03f * rnd.nextFloat()));
        g.fillRect(x, y, 1.0f, 1.0f);
    }
}
void drawTag(juce::Graphics &g, juce::Rectangle<float> r)
{
    if (lcd::active) {                   /* the maker's tag, printed on the glass in the segments' colour */
        const juce::Image &tg = get().tag;
        if (tg.isNull())
            return;
        auto fit = juce::RectanglePlacement(juce::RectanglePlacement::centred).appliedTo(tg.getBounds().toFloat(), r);
        g.setColour(lcd::seg().withAlpha(0.9f));
        g.drawImage(tg, fit, juce::RectanglePlacement::stretchToFit, true);
        return;
    }
    const juce::Image &tag = get().tag;
    if (tag.isNull())
        return;
    auto fit = juce::RectanglePlacement(juce::RectanglePlacement::centred).appliedTo(tag.getBounds().toFloat(), r);
    g.setColour(col::legend);
    g.drawImage(tag, fit, juce::RectanglePlacement::stretchToFit, true);
}
} // namespace p67
