/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROPHET 67) */
#include "PluginEditor.h"
#include "SwtdPresets.h"
#include <map>
#include "PanelDialog.h"
#include "PatchFolderIO.h"
#include "WindowSize.h"
#include "ui/Render.h"
#include "ui/Lcd.h"

using namespace p67;

namespace {
constexpr int X0 = 56, X1 = 1504;        /* the panel's working width */
constexpr int KW = 58, BW = 50;
bool bipolarKind(int i)
{
    int k = PARAMS[i].kind;
    return k == PK_BIPOLAR || k == PK_SEMI || k == PK_FINE;
}          /* a knob's and a button's width */
const char *const FX_NAME[5] = {"Chorus", "Reverb", "Space", "Delay", "Dly Mod"};
const char *const FX_CODE[5] = {"CHO", "REV", "SPC", "DLY", "MOD"};

/* ------------------------------------------------------------------- EFFECTS: SELECT and LEDs --- */
class FxSelect : public juce::Component
{
public:
    explicit FxSelect(Prophet67Panel &p) : panel(p) { setRepaintsOnMouseActivity(true); }
    void paint(juce::Graphics &g) override
    {
        auto lg = getLocalBounds().toFloat().removeFromLeft((float)BW).removeFromBottom(14.0f);
        if (p67::rendered)               /* (its body is in the panel's picture) */
            drawButtonLight(g, cap(), false, down, isMouseOver());
        else
            drawButton(g, cap(), false, down, isMouseOver());
        drawLegend(g, "SELECT", lg);
        for (int i = 0; i < 5; i++) {
            auto it = item(i);
            drawLed(g, {it.getX() + 4.5f, it.getCentreY()}, 3.0f, panel.fx == i ? 1.0f : 0.0f);
            if (lcd::active) {
                lcd::text(g, juce::String(FX_NAME[i]).toUpperCase(), it.withTrimmedLeft(12.0f), lcd::dotFor(10.5f * 0.82f * p67::printScale),
                          juce::Justification::centredLeft);
                continue;
            }
            g.setColour(col::legend);
            g.setFont(font(Face::label, 10.5f));
            g.drawText(FX_NAME[i], it.withTrimmedLeft(12.0f), juce::Justification::centredLeft, false);
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.position.x < (float)BW) {
            down = true;
            panel.selectFx((panel.fx + 1) % 5);
        } else
            for (int i = 0; i < 5; i++)
                if (item(i).contains(e.position))
                    panel.selectFx(i);
        repaint();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        down = false;
        repaint();
    }

    juce::Rectangle<float> cap() const
    {
        auto b = getLocalBounds().toFloat().removeFromLeft((float)BW);
        b.removeFromBottom(14.0f);
        return b.withSizeKeepingCentre(36.0f, 19.0f).withY(b.getY() + 34.0f);
    }

private:
    juce::Rectangle<float> item(int i) const { return {(float)BW + 4.0f, 14.0f + 13.0f * (float)i, (float)getWidth() - BW - 4.0f, 13.0f}; }
    Prophet67Panel &panel;
    bool down = false;
};

/* ------------------------------------------------- the program buttons, BANK and TENS (as the Prophet-6) ---
 * A key alone: the ones, loaded at once (the bank and tens kept). BANK or TENS clicked (the original holds them;
 * a mouse can't hold one and press another), its light blinks: the next key sets the hundreds (d00) or the tens
 * (the bank's d0) and loads. Clicked again: off */
class ProgButton : public juce::Component
{
public:
    ProgButton(Prophet67Panel &p, int digit) : panel(p), digit(digit) { setRepaintsOnMouseActivity(true); }
    int target() const
    {
        int cur = panel.tens * 10;
        return panel.armed == 1 ? digit * 100 : panel.armed == 2 ? cur / 100 * 100 + digit * 10 : cur + digit;
    }
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat();
        auto lg = r.removeFromBottom(14.0f);
        int prog = panel.tens * 10 + digit;
        bool on = !panel.armed && panel.proc.getCurrentProgram() == prog, there = target() < panel.proc.programCount();
        drawKeycap(g, r.withSizeKeepingCentre(44.0f, r.getHeight() - 6.0f), on, true, down, isMouseOver() && there);
        drawLegend(g, juce::String(digit), lg, 11.0f);
    }
    void mouseDown(const juce::MouseEvent &) override
    {
        int prog = target();
        down = true;
        if (panel.armed && prog >= panel.proc.programCount())
            prog = panel.proc.programCount() - 1;   /* (beyond the last: the last) */
        panel.armed = 0;
        if (prog < panel.proc.programCount()) {
            panel.tens = prog / 10;
            panel.proc.setCurrentProgram(prog);
        }
        panel.repaint();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        down = false;
        repaint();
    }

private:
    Prophet67Panel &panel;
    int digit;
    bool down = false;
};

class SelectButton : public juce::Component   /* BANK (1) or TENS (2) */
{
public:
    SelectButton(Prophet67Panel &p, int kind) : panel(p), kind(kind) { setRepaintsOnMouseActivity(true); }
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat();
        drawLegend(g, kind == 1 ? "BANK" : "TENS", r.removeFromTop(14.0f));
        r.removeFromBottom(14.0f);
        bool lit = panel.armed == kind && (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
        drawKeycap(g, r.withSizeKeepingCentre(44.0f, r.getHeight() - 6.0f), lit, true, down, isMouseOver());
    }
    void mouseDown(const juce::MouseEvent &) override
    {
        down = true;
        panel.armed = panel.armed == kind ? 0 : kind;
        panel.repaint();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        down = false;
        repaint();
    }

private:
    Prophet67Panel &panel;
    int kind;
    bool down = false;
};

/* INIT: a grey key; the INIT program (a saw, the filter open), to start a sound from */
class InitKey : public juce::Component
{
public:
    explicit InitKey(Prophet67Panel &p) : panel(p) { setRepaintsOnMouseActivity(true); }
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat();
        auto lg = r.removeFromBottom(14.0f);
        drawKeycap(g, r.withSizeKeepingCentre(44.0f, r.getHeight() - 6.0f), false, false, down, isMouseOver());
        drawLegend(g, "INIT", lg);
    }
    void mouseDown(const juce::MouseEvent &) override
    {
        down = true;
        panel.proc.setCurrentProgram(0);   /* (the INIT PATCH) */
        panel.repaint();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        down = false;
        repaint();
    }

private:
    Prophet67Panel &panel;
    bool down = false;
};

/* PREV / NEXT: under the name, a program back or on (in the menu's order, round at the ends); held, they run on */
class StepKey : public juce::Component, private juce::Timer
{
public:
    StepKey(Prophet67Panel &p, int d) : panel(p), dir(d) { setRepaintsOnMouseActivity(true); }
    void paint(juce::Graphics &g) override   /* a small dark panel button, as SELECT or SYNC, an arrow on it, its legend below */
    {
        auto r = getLocalBounds().toFloat();
        auto lg = r.removeFromBottom(13.0f);
        auto b = r.withSizeKeepingCentre(34.0f, 17.0f);
        drawButton(g, b, false, down, isMouseOver());
        juce::Path tri;
        float cx = b.getCentreX(), cy = b.getCentreY() + (down ? 0.5f : 0.0f), w = 3.2f, h = 3.6f;
        tri.addTriangle(cx - dir * w, cy - h, cx - dir * w, cy + h, cx + dir * w, cy);
        if (lcd::active)
            lcd::fill(g, tri, true);
        else {
            g.setColour(col::legend.withAlpha(0.85f));
            g.fillPath(tri);
        }
        drawLegend(g, dir < 0 ? "PREV" : "NEXT", lg, 9.5f);
    }
    void mouseDown(const juce::MouseEvent &) override
    {
        down = true;
        step();
        startTimer(450);
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        down = false;
        stopTimer();
        repaint();
    }

private:
    void timerCallback() override
    {
        step();
        startTimer(110);
    }
    void step()
    {
        int n = panel.proc.programCount();
        if (n <= 0)
            return;
        int cur = panel.proc.getCurrentProgram();
        panel.proc.setCurrentProgram(((cur + dir) % n + n) % n);
        panel.repaint();
    }
    Prophet67Panel &panel;
    int dir;
    bool down = false;
};

/* WRITE: the red key; asks a name, keeps the sound as a program of your own */
class WriteKey : public juce::Component
{
public:
    explicit WriteKey(Prophet67Panel &p) : panel(p) { setRepaintsOnMouseActivity(true); }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat();
        auto lg = r.removeFromBottom(14.0f);
        if (lcd::active) {               /* the LCD: a key's frame with a W in it */
            auto k = r.withSizeKeepingCentre(44.0f, r.getHeight() - 6.0f);
            drawKeycap(g, k, false, false, down, isMouseOver());
            lcd::text(g, "W", k.reduced(6.0f).withHeight(k.getHeight() * 0.45f).translated(0.0f, 4.0f), 2.2f);
            drawLegend(g, "WRITE", lg);
            return;
        }
        if (p67::rendered) {             /* (the classic: WRITE a red stepped key, its LED in it) */
            drawStepKey(g, r.withSizeKeepingCentre(44.0f, r.getHeight() - 6.0f), Colour(0xffc8281a), false, true, down, isMouseOver());
            drawLegend(g, "WRITE", lg);
            return;
        }
        auto key = r.withSizeKeepingCentre(44.0f, r.getHeight() - 6.0f).translated(0.0f, down ? 1.2f : 0.0f);
        g.setColour(Colour(0xff050505));
        g.fillRoundedRectangle(key.expanded(2.5f), 3.5f);
        float split = key.getY() + key.getHeight() * 0.64f;
        g.setGradientFill(ColourGradient(Colour(0xffb81d12), key.getX(), split, Colour(0xff8e140c), key.getX(), key.getBottom(), false));
        g.fillRoundedRectangle(key.withTop(split - 3.0f), 2.0f);
        g.setGradientFill(ColourGradient(Colour(0xffe8392a), key.getX(), key.getY(), Colour(0xffcc2a1c), key.getX(), split, false));
        g.fillRoundedRectangle(key.withBottom(split), 2.0f);
        g.setColour(Colours::white.withAlpha(0.35f));
        g.drawLine(key.getX() + 1.5f, split, key.getRight() - 1.5f, split, 1.0f);
        g.drawLine(key.getX() + 2.0f, key.getY() + 0.8f, key.getRight() - 2.0f, key.getY() + 0.8f, 1.0f);
        auto c = Point<float>(key.getCentreX(), key.getY() + (split - key.getY()) * 0.42f);
        g.setColour(Colour(0xff5a0c07));
        g.fillEllipse(Rectangle<float>(11.0f, 11.0f).withCentre(c));
        g.setColour(Colour(0xff9a1a10));
        g.fillEllipse(Rectangle<float>(8.0f, 8.0f).withCentre(c));
        if (isMouseOver() && !down) {
            g.setColour(Colours::white.withAlpha(0.07f));
            g.fillRoundedRectangle(key, 2.0f);
        }
        drawLegend(g, "WRITE", lg);
    }
    void mouseDown(const juce::MouseEvent &) override
    {
        down = true;
        repaint();
    }
    void mouseUp(const juce::MouseEvent &e) override
    {
        down = false;
        repaint();
        if (getLocalBounds().contains(e.getPosition()))
            ask();
    }

private:
    void ask()
    {
        auto *w = new juce::AlertWindow("WRITE PROGRAM", "Keep the sound as a program of your own.\nThe same name again replaces it.",
                                        juce::MessageBoxIconType::NoIcon, this);
        w->setLookAndFeel(&getLookAndFeel());
        w->addTextEditor("name", panel.proc.getProgramName(panel.proc.getCurrentProgram()), "NAME (up to 11 characters)");
        if (auto *t = w->getTextEditor("name")) {
            t->setInputRestrictions(NAME_LEN - 1);
            t->selectAll();
        }
        w->addButton("WRITE", 1, juce::KeyPress(juce::KeyPress::returnKey));
        w->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        pfio::addButtons(*w);   /* Folder, Import... */
        juce::Component::SafePointer<Prophet67Panel> self(&panel);
        pdlg::showInside(panel, w);
        w->enterModalState(true, juce::ModalCallbackFunction::create([self, w](int r) {
                               if (self && pfio::handle(r, *self, Prophet67Processor::presetFolder(), ".p67", "preset", [self] { if (self) { self->proc.rescanUser(); self->repaint(); } }))
                                   return;
                               if (self && r == 1) {
                                   int at = self->proc.writePreset(w->getTextEditorContents("name"));
                                   if (at < 0)
                                       pdlg::message(*self, "WRITE",
                                                                              "The program could not be written to\n"
                                                                                  + Prophet67Processor::presetFolder().getFullPathName());
                                   else
                                       self->tens = at / 10;
                                   self->repaint();
                               }
                           }),
                           true);
    }
    Prophet67Panel &panel;
    bool down = false;
};

/* ------------------------------------------------------------- LIGHT and GRAPHICS HQ's buttons --- */
/* PROBLEM 6's own: a button whose body is rendered with the panel, its legend printed under it */
/* the look's switch: a small flat key, its label the look it goes to */
class LookSwitch : public juce::Component
{
public:
    explicit LookSwitch(std::function<void()> press) : onPress(std::move(press)) { setRepaintsOnMouseActivity(true); }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        const String t = "SKIN";
        if (lcd::active) {
            lcd::outline(g, r, 1.3f, true, 3.0f);
            lcd::text(g, t, r.reduced(4.0f, 3.0f), 1.15f);
            return;
        }
        g.setColour(Colour(0xff1e1f22).brighter(isMouseOver() ? 0.12f : 0.0f));
        g.fillRoundedRectangle(r, 3.0f);
        g.setColour(Colour(0xff3a3b3f));
        g.drawRoundedRectangle(r, 3.0f, 1.0f);
        g.setColour(Colour(0xffe6e6e6));
        g.setFont(Font(FontOptions(12.0f, Font::bold)));
        g.drawText(t, r, Justification::centred, false);
    }
    void mouseUp(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu() && getLocalBounds().contains(e.getPosition()) && onPress)
            juce::MessageManager::callAsync([f = onPress] { f(); });
    }
private:
    std::function<void()> onPress;
};

class LookButton : public juce::Component
{
public:
    LookButton(juce::String name, std::function<void()> press, std::function<bool()> on) : onPress(std::move(press)), isOn(std::move(on))
    {
        label = std::move(name);
        setRepaintsOnMouseActivity(true);
    }
    juce::Rectangle<float> cap() const { return getLocalBounds().toFloat().withTrimmedBottom(15.0f).withSizeKeepingCentre(32.0f, 17.0f); }
    void setPress(std::function<void()> f) { onPress = std::move(f); }
    void setLabel(std::function<juce::String()> f) { labelOf = std::move(f); }
    void paint(juce::Graphics &g) override
    {
        if (labelOf)
            label = labelOf();
        drawButtonLight(g, cap(), isOn(), down, isMouseOver());
        drawLegend(g, label, getLocalBounds().toFloat().removeFromBottom(15.0f), 9.0f);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        down = true;
        repaint();
        if (onPress)
            onPress();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        down = false;
        repaint();
    }
    bool lit() const { return isOn(); }
    swtd::Found tip() { swtd::Found f; f.label = label; return f; }
    juce::String label;

private:
    std::function<void()> onPress;
    std::function<bool()> isOn;
    std::function<juce::String()> labelOf;
    bool down = false;
};

/* ------------------------------------------------------------------------- LIGHT's window --- */
/* the lamp's place (drag it over the small panel; a double-click: the scene's own place), SCENE (STUDIO, DAYLIGHT,
 * EVENING, STAGE, NIGHT), WARM / COOL and SOFT / HARD */
class LightPad : public juce::Component
{
public:
    explicit LightPad(Prophet67Panel &p) : panel(p)
    {
        setSize(300, 196);
        scene.setButtonText("SCENE");
        scene.onClick = [this] {
            panel.applyLight(rvart::scene((rvart::light().scene + 1) % rvart::NSCENES), true);
            sync();
        };
        addAndMakeVisible(scene);
        for (auto *sl : {&warm, &hard}) {
            sl->setSliderStyle(juce::Slider::LinearHorizontal);
            sl->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            sl->setRange(0.0, 1.0);
            addAndMakeVisible(*sl);
        }
        warm.onValueChange = [this] {
            if (syncing) return;
            auto l = rvart::light();
            l.warm = 1.0f - 2.0f * (float)warm.getValue();
            l.custom = true;
            panel.applyLight(l, false);
            repaint();
        };
        hard.onDragEnd = [this] {
            auto l = rvart::light();
            l.hard = (float)hard.getValue();
            l.custom = true;
            panel.applyLight(l, true);
            repaint();
        };
        sync();
    }
    void resized() override
    {
        scene.setBounds(176, 22, 112, 28);
        warm.setBounds(176, 86, 112, 22);
        hard.setBounds(176, 140, 112, 22);
    }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        g.fillAll(Colour(0xff111214));
        g.setColour(p67::col::legend);
        g.setFont(p67::font(p67::Face::title, 13.0f));
        g.drawText("LAMP", pad().withHeight(16.0f).translated(0.0f, -18.0f), Justification::centred, false);
        g.drawText(juce::String(rvart::sceneName(rvart::light().scene)) + (rvart::light().custom ? " *" : ""),
                   Rectangle<float>(176.0f, 54.0f, 112.0f, 16.0f), Justification::centred, false);
        g.drawText("WARM / COOL", Rectangle<float>(176.0f, 70.0f, 112.0f, 16.0f), Justification::centred, false);
        g.drawText("SOFT / HARD", Rectangle<float>(176.0f, 124.0f, 112.0f, 16.0f), Justification::centred, false);
        auto r = pad();
        g.setGradientFill(ColourGradient(Colour(0xff15171b), r.getX(), r.getY(), Colour(0xff23262c), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(Colours::black);
        g.drawRoundedRectangle(r, 6.0f, 1.0f);
        const auto c = r.getCentre();
        const float R = r.getWidth() * 0.42f;
        g.setColour(Colour(0x30dbe9f2));
        g.drawEllipse(c.x - R, c.y - R, 2 * R, 2 * R, 0.8f);
        auto mini = Rectangle<float>(R * 1.3f, R * 1.3f * (float)Prophet67Panel::H / (float)Prophet67Panel::W).withCentre(c);
        const auto &L = rvart::light();
        float u = dragging ? at.x : L.u, v = dragging ? at.y : L.v;
        float m = jmin(1.0f, std::hypot(u, v));
        g.setColour(Colour(0x90000000));
        g.fillRoundedRectangle(mini.translated(-u * (2.0f + 5.0f * m), -v * (2.0f + 5.0f * m)).expanded(0.5f), 1.5f);
        g.setColour(Colour(0xff26262a));
        g.fillRoundedRectangle(mini, 1.5f);
        g.setColour(Colour(0xff4a4c52));
        g.fillRect(mini.withWidth(3.0f));
        g.fillRect(mini.withLeft(mini.getRight() - 3.0f));
        auto lp = c + Point<float>(u, v) * R;
        Colour lc = L.warm >= 0 ? Colours::white.interpolatedWith(Colour(0xffffb060), L.warm) : Colours::white.interpolatedWith(Colour(0xff8cc4ff), -L.warm);
        g.setGradientFill(ColourGradient(lc.withAlpha(0.55f), lp.x, lp.y, lc.withAlpha(0.0f), lp.x + 12.0f + 6.0f * (1.0f - L.hard), lp.y, true));
        g.fillEllipse(lp.x - 18, lp.y - 18, 36, 36);
        g.setColour(lc);
        g.fillEllipse(lp.x - 3.5f, lp.y - 3.5f, 7.0f, 7.0f);
    }
    void mouseDown(const juce::MouseEvent &e) override { move(e.position); }
    void mouseDrag(const juce::MouseEvent &e) override { move(e.position); }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (!dragging) return;
        dragging = false;
        auto l = rvart::light();
        l.u = at.x;
        l.v = at.y;
        l.custom = true;
        panel.applyLight(l, true);
        repaint();
    }
    void mouseDoubleClick(const juce::MouseEvent &) override
    {
        dragging = false;
        panel.applyLight(rvart::scene(rvart::light().scene), true);
        sync();
    }

private:
    juce::Rectangle<float> pad() const { return {12.0f, 28.0f, 150.0f, 150.0f}; }
    void move(juce::Point<float> p)
    {
        if (!pad().contains(p) && !dragging) return;
        auto r = pad();
        auto q = (p - r.getCentre()) / (r.getWidth() * 0.42f);
        float m = std::hypot(q.x, q.y);
        if (m > 1.0f) q = q / m;
        at = q;
        dragging = true;
        repaint();
    }
    void sync()
    {
        syncing = true;
        warm.setValue(0.5 - 0.5 * rvart::light().warm, juce::dontSendNotification);
        hard.setValue(rvart::light().hard, juce::dontSendNotification);
        syncing = false;
        repaint();
    }
    Prophet67Panel &panel;
    juce::TextButton scene;
    juce::Slider warm, hard;
    juce::Point<float> at;
    bool dragging = false, syncing = false;
};

/* LIGHT's and GRAPHICS HQ's place (their legends under them) */
const juce::Rectangle<int> LIGHT_AT(1152, 601, 62, 36), HQ_AT(1314, 601, 76, 36);   /* (beside PREV and NEXT) */
} // namespace

/* =============================================================================== the panel === */
Prophet67Panel::Prophet67Panel(Prophet67Processor &p) : proc(p)
{
    p67::printScale = 1.35f;             /* (the desktop panel's print: larger, readable at the window's usual size) */
    lcd::active = winsize::setting("PROBLEM-6", "og", 0.0) < 0.5;   /* PROBLEM 6's look on the desktop: the car stereo's LCD (ui/Lcd.h); its parts draw */
    p67::rendered = !lcd::active;        /* themselves, as segments (the MPC skin's renderer, mpc/skin/, makes no panel) */
    lcd::dark = winsize::setting("PROBLEM-6", "lcdDark", 1.0) > 0.5;   /* (the LCD's mode and colour, as last left) */
    lcd::colour = juce::jlimit(0, 2, (int)winsize::setting("PROBLEM-6", "lcdColour", 1.0));
    /* the graphics and the light as they were left (any instance) */
    rvart::setHQ(winsize::setting("PROBLEM-6", "hq", 1.0) > 0.5);
    {
        auto l = rvart::scene((int)winsize::setting("PROBLEM-6", "lightScene", 0.0));
        l.u = (float)winsize::setting("PROBLEM-6", "lampU", l.u);
        l.v = (float)winsize::setting("PROBLEM-6", "lampV", l.v);
        l.warm = (float)winsize::setting("PROBLEM-6", "lightWarm", l.warm);
        l.hard = (float)winsize::setting("PROBLEM-6", "lightHard", l.hard);
        l.custom = winsize::setting("PROBLEM-6", "lightCustom", 0.0) > 0.5;
        rvart::setLight(l);
        rvart::releaseRendered();
    }
    setLookAndFeel(&look);
    setOpaque(true);
    fx = juce::jlimit(0, 4, proc.uiPage.load());
    tens = proc.getCurrentProgram() / 10;
    build();
    /* PHONE: the phone remote's QR code, under the swtdr34mz badge */
    makePhone();
    /* HW LINK: its window over the editor, opened from the program menu (the button itself is not shown) */
    hwLink = proc.hw.makeButton("HW LINK");
    addChildComponent(*hwLink);
    hwLink->setBounds(1394, 588, 98, 24);
    /* PROBLEM 6's own: LIGHT (the lamp, the scene) and GRAPHICS (lit: HQ, finest; dark: SQ, lighter for slower
     * computers) */
    {                                    /* the LCD's: MODE (LIGHT / DARK) and COLOR (three each), kept for every instance */
        auto keep = [] { winsize::remember("PROBLEM-6", {{"lcdDark", lcd::dark ? 1.0 : 0.0}, {"lcdColour", (double)lcd::colour}}); };
        auto *mb = new LookButton(lcd::dark ? "DARK" : "LIGHT", nullptr, [] { return lcd::dark; });
        mb->setPress([this, mb, keep] {
            lcd::dark = !lcd::dark;
            mb->label = lcd::dark ? "DARK" : "LIGHT";
            keep();
            makePhone();
            redrawPanel();
        });
        controls.add(mb);
        addChildComponent(mb);
        mb->setBounds(LIGHT_AT);
        lcdButtons.push_back(mb);
        auto *cb = new LookButton(juce::String("COLOR ") + lcd::colourName(lcd::dark, lcd::colour), nullptr, [] { return false; });
        cb->setPress([this, cb, keep] {
            lcd::colour = (lcd::colour + 1) % 3;
            keep();
            makePhone();
            redrawPanel();
        });
        cb->setLabel([] { return juce::String("COLOR ") + lcd::colourName(lcd::dark, lcd::colour); });
        controls.add(cb);
        addChildComponent(cb);
        cb->setBounds(HQ_AT);
        lcdButtons.push_back(cb);
    }
    {                                    /* OG's: LIGHT (the lamp) and GRAPHICS HQ */
        auto *lb = new LookButton("LIGHT", [this] { openLight(); }, [] { return false; });
        controls.add(lb);
        addChildComponent(lb);
        lb->setBounds(LIGHT_AT);
        ogButtons.push_back(lb);
        lightButton = lb;
        auto *gb = new LookButton("GRAPHICS HQ", [this] {
            bool hq = !rvart::isHQ();
            rvart::setHQ(hq);
            winsize::remember("PROBLEM-6", {{"hq", hq ? 1.0 : 0.0}});
            rvart::releaseRendered();
            redrawPanel();
        }, [] { return rvart::isHQ(); });
        controls.add(gb);
        addChildComponent(gb);
        gb->setBounds(HQ_AT);
        ogButtons.push_back(gb);
    }
    {                                    /* SKIN, under PHONE: the list of looks (the LCD's six, the classic last) */
        auto *sw = new LookSwitch([this] { skinMenu(); });
        controls.add(sw);
        addAndMakeVisible(sw);
        sw->setBounds(1394, 617, 98, 20);
    }
    setLook(!lcd::active);
    selectFx(fx);
    startTimerHz(15);
}

/* PHONE: the phone remote's QR code, under the swtdr34mz badge; on the LCD a flat key in the segments' colour (made
 * again when the colour changes) */
void Prophet67Panel::makePhone()
{
    if (phone)
        removeChildComponent(phone.get());
    if (lcd::active)
        phone = proc.remote.makeButton(lcd::seg(), lcd::seg().withAlpha(lcd::dark ? 0.10f : 0.12f), swtd::remote::Remote::Style::flat,
                                       juce::Font(juce::FontOptions(14.0f)));
    else
        phone = proc.remote.makeButton(juce::Colour(0xffe6e6e6), juce::Colour(0xff1e1f22));
    phone->setBounds(1394, 588, 98, 24);
    addAndMakeVisible(*phone);
}

/* SKIN: the looks in a list - the LCD in its light and dark colours, the classic panel last */
void Prophet67Panel::skinMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader("SKIN");
    for (int d = 0; d < 2; d++)
        for (int c = 0; c < 3; c++)
            m.addItem(1 + d * 3 + c, juce::String("LCD ") + (d ? "DARK " : "LIGHT ") + lcd::colourName(d == 1, c), true,
                      lcd::active && lcd::dark == (d == 1) && lcd::colour == c);
    m.addSeparator();
    m.addItem(7, "OG", true, !lcd::active);
    m.addSeparator();
    m.addItem(900000, "MPE", true, proc.mpeOn.load());
    juce::Component::SafePointer<Prophet67Panel> self(this);
    {   /* VCM: each voice its own small, fixed character, as on an instrument built from voice cards */
        juce::PopupMenu vm;
        const float vcur = proc.apvts.getRawParameterValue("vcm")->load();
        for (int k = 0; k <= 4; k++)
            vm.addItem(900100 + k, k == 0 ? juce::String("OFF") : juce::String(k * 25) + " %", true, std::abs(vcur - (float)(k * 25)) < 12.5f);
        m.addSubMenu("VCM (each voice its own character)", vm);
    }
    m.showMenuAsync(juce::PopupMenu::Options().withMinimumWidth(180), [self](int r) {
        if (!self || r <= 0)
            return;
        if (r >= 900100 && r <= 900104) {
            if (auto *vp = self->proc.apvts.getParameter("vcm")) vp->setValueNotifyingHost(vp->convertTo0to1((float)((r - 900100) * 25)));
            return;
        }
        if (r == 900000) {
            self->proc.mpeOn = !self->proc.mpeOn.load();
            return;
        }
        if (r == 7) {
            self->setLook(true);
            return;
        }
        lcd::dark = r > 3;
        lcd::colour = (r - 1) % 3;
        winsize::remember("PROBLEM-6", {{"lcdDark", lcd::dark ? 1.0 : 0.0}, {"lcdColour", (double)lcd::colour}});
        if (!self->lcdButtons.empty())
            if (auto *mb = dynamic_cast<LookButton *>(self->lcdButtons[0]))
                mb->label = lcd::dark ? "DARK" : "LIGHT";
        self->setLook(false);
    });
}

/* the look: OG, the classic panel (rendered knobs and keys, LIGHT, GRAPHICS HQ), or the car stereo's LCD (MODE, COLOR);
 * kept for every instance */
void Prophet67Panel::setLook(bool og)
{
    lcd::active = !og;
    p67::rendered = og;
    winsize::remember("PROBLEM-6", {{"og", og ? 1.0 : 0.0}});
    for (auto *c : lcdButtons) c->setVisible(!og);
    for (auto *c : ogButtons) c->setVisible(og);
    rvart::releaseRendered();
    makePhone();
    redrawPanel();
    for (auto *c : getChildren()) c->repaint();
}

Prophet67Panel::~Prophet67Panel()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void Prophet67Panel::build()
{
    auto &s = proc.apvts;
    auto P = [](int i) { return Prophet67Processor::paramId(i); };
    auto add = [&](juce::Component *c, juce::Rectangle<int> r) {
        controls.add(c);
        addAndMakeVisible(c);
        c->setBounds(r);
        return c;
    };

    /* a row of sections, each a run of items, spread over the panel's width */
    struct Item {
        int w;
        std::function<void(int x, int y)> place;
    };
    struct Sec {
        const char *title;
        std::vector<Item> items;
        int fixed = 0;                   /* a width of its own (the envelopes, one above the other) */
    };
    auto row = [&](int y, std::vector<Sec> secs) {   /* fixed gaps; the room left widens the sections, spreading their items */
        const float gap = 8.0f;
        float total = 0.0f;
        std::vector<float> nat, w;
        float flexible = 0.0f;
        for (auto &sc : secs) {
            float t = sc.title ? 20.0f : 0.0f;
            for (auto &it : sc.items)
                t += (float)it.w;
            nat.push_back(t);
            total += sc.fixed ? (float)sc.fixed : t;
            if (sc.title && !sc.fixed)
                flexible += t;
        }
        float extra = juce::jmax(0.0f, (float)(X1 - X0) - total - gap * (float)(secs.size() - 1));
        float x = (float)X0;
        for (size_t i = 0; i < secs.size(); i++) {
            float sw = secs[i].fixed ? (float)secs[i].fixed : nat[i] + (secs[i].title ? extra * nat[i] / flexible : 0.0f);
            int sx = (int)std::lround(x);
            if (secs[i].title)
                sections.push_back({{sx, y, (int)std::lround(sw), 120}, secs[i].title});
            float inner = nat[i] - (secs[i].title ? 20.0f : 0.0f), spare = sw - nat[i];
            float step = secs[i].items.empty() ? 0.0f : spare / (float)secs[i].items.size();
            float cx = (float)sx + (secs[i].title ? 10.0f : 0.0f) + step * 0.5f;
            juce::ignoreUnused(inner);
            for (auto &it : secs[i].items) {
                it.place((int)std::lround(cx), y);
                cx += (float)it.w + step;
            }
            x += sw + gap;
        }
    };
    auto K = [&](int i, const char *leg) {
        return Item{KW, [=, &s](int x, int y) {
                        auto *k = new Knob(s, P(i), leg, this);
                        k->getProperties().set("bipolar", bipolarKind(i));
                        add(k, {x, y + 22, KW, 80});
                    }};
    };
    auto BIGK = [&](int i, const char *leg) {   /* the low-pass CUTOFF: larger, the knob most played */
        return Item{80, [=, &s](int x, int y) { add(new Knob(s, P(i), leg, this), {x, y + 16, 80, 92}); }};
    };
    auto GK = [&](const char *id, const char *leg) { return Item{KW, [=, &s](int x, int y) { add(new Knob(s, id, leg, this), {x, y + 22, KW, 80}); }}; };
    auto L = [&](juce::String id, juce::StringArray names, int w, float rowH = 13.0f) {
        return Item{w, [=, &s](int x, int y) {
                        auto *l = new LedList(s, id, this, names);
                        l->rowH = rowH;
                        int h = juce::jmax(74, (int)std::ceil(rowH * (float)names.size()) + 4);
                        add(l, {x, y + 55 - h / 2, w, h});
                    }};
    };
    auto B = [&](juce::String id, const char *leg, int bit = 1) {
        return Item{BW, [=, &s](int x, int y) { add(new p67::Button(s, id, leg, this, bit), {x, y + 48, BW, 54}); }};
    };
    auto BR = [&](juce::String id, const char *leg, p67::Button::IsOn on, p67::Button::Next next) {
        return Item{BW, [=, &s](int x, int y) { add(new p67::Button(s, id, leg, this, on, next), {x, y + 48, BW, 54}); }};
    };
    /* VELOCITY as the P6's button: lit when it acts; off keeps the amount for when it comes back on */
    auto VEL = [&](juce::String id) {
        auto mem = std::make_shared<int>(100);
        return BR(id, "VELOCITY", [](int v) { return v > 0; }, [mem](int v) {
            if (v > 0) {
                *mem = v;
                return 0;
            }
            return *mem;
        });
    };
    /* KEYBOARD as the P6's: a button stepping OFF, HALF, FULL, its LEDs above */
    auto KB = [&](juce::String id) {
        return Item{BW + 6, [=, &s](int x, int y) {
                        auto *b = new p67::Button(s, id, "KEYBOARD", this, [](int) { return false; }, [](int v) { return (v + 1) % NKT; });
                        b->leds = {"Half", "Full"};
                        add(b, {x, y + 34, BW + 6, 70});
                    }};
    };
    auto SHAPE = [&](int i) {   /* with the waves around it: triangle, saw, pulse */
        return Item{80, [=, &s](int x, int y) {
                        auto *k = new Knob(s, P(i), "SHAPE", this);
                        k->getProperties().set("shapes", true);
                        add(k, {x, y + 18, 80, 84});
                    }};
    };

    /* OSC 2's mode as the P6's buttons: SYNC (osc 1 to osc 2), LOW FREQ, and KEYBOARD (LOW FREQ following the keys) */
    auto isSync = [](int v) { return v == O2M_SYNC; };
    auto sync = [](int v) { return v == O2M_SYNC ? O2M_NORMAL : O2M_SYNC; };
    auto isLow = [](int v) { return v == O2M_LOW || v == O2M_LOWFIX; };
    auto low = [](int v) { return v == O2M_LOW || v == O2M_LOWFIX ? O2M_NORMAL : O2M_LOW; };
    auto isKeyb = [](int v) { return v != O2M_LOWFIX; };
    auto keyb = [](int v) { return v == O2M_LOW ? O2M_LOWFIX : v == O2M_LOWFIX ? O2M_LOW : v; };
    const int fxSets[5][4] = {{P_CH_MIX, P_CH_RATE, P_CH_DEPTH, -1},
                              {P_RV_TYPE, P_RV_MIX, P_RV_DECAY, P_RV_TONE},
                              {P_SP_MOD, P_SP_SHIM, P_SP_SWELL, P_SP_PRE},
                              {P_DL_TIME_L, P_DL_TIME_R, P_DL_FB, P_DL_MIX},
                              {P_DL_DEPTH, P_DL_RATE, P_DL_TONE, -1}};
    const char *fxLegend[5][4] = {{"MIX", "RATE", "DEPTH", ""},
                                  {"TYPE", "MIX", "DECAY", "TONE"},
                                  {"MODULATE", "SHIMMER", "SWELL", "PRE-DELAY"},
                                  {"TIME L", "TIME R", "REPEATS", "MIX"},
                                  {"DEPTH", "RATE", "TONE", ""}};
    auto wideKnob = [&](int i, const char *leg, int w) {
        return Item{w, [=, &s](int x, int y) { add(new Knob(s, P(i), leg, this), {x, y + 22, w, 80}); }};
    };

    const int ENV_W = 306;               /* both envelopes: the same width, their knobs one above the other */

    /* ---- row 1: MASTER VOL, EFFECTS, CLOCK, ARPEGGIATOR, SLOP & VOICE SPREAD, DISTORT ---- */
    row(22, {
        {nullptr, {Item{60, [&](int x, int y) { add(new Knob(s, "volume", "MASTER VOL", this), {x, y + 22, 60, 80}); }}}},
        {"EFFECTS", {Item{106, [&](int x, int y) { add(new FxSelect(*this), {x, y + 22, 106, 82}); }},
                     Item{84, [&](int x, int y) {
                              add(new SegDisplay(3, [this] { return juce::String(FX_CODE[fx]); }), {x + 4, y + 26, 76, 36});
                              fxDisplay = add(new SegDisplay(3, [this] { return fxValueText(); }), {x + 4, y + 64, 76, 36});
                          }},
                     Item{KW * 4, [&](int x, int y) {
                              for (int f = 0; f < 5; f++)
                                  for (int k = 0; k < 4; k++)
                                      if (fxSets[f][k] >= 0) {
                                          auto *kn = new Knob(s, P(fxSets[f][k]), fxLegend[f][k], this);
                                          kn->getProperties().set("bipolar", bipolarKind(fxSets[f][k]));
                                          fxControls.push_back({add(kn, {x + KW * k, y + 22, KW, 80}), f});
                                      }
                          }},
                     Item{BW, [&](int x, int y) { fxControls.push_back({add(new p67::Button(s, P(P_DL_SYNC), "SYNC", this), {x, y + 48, BW, 54}), 3}); }}}},
        {"ARPEGGIATOR", {B("arp_on", "ON/OFF"), GK("arp_rate", "VALUE"), L("arp_rate", {"1/8", "1/8 T", "1/16", "1/16 T", "1/32"}, 46),
                         GK("arp_oct", "OCTAVES"), L("arp_oct", {"1", "2", "3", "4"}, 26), GK("arp_mode", "MODE"),
                         L("arp_mode", {"Up", "Down", "Up/Down", "Random", "Played"}, 58), GK("arp_gate", "GATE")}},
        {"SLOP & VOICE SPREAD", {wideKnob(P_VINTAGE, "SLOP", 64), wideKnob(P_SPREAD, "VOICE SPREAD", 72)}},
        {"DISTORT", {K(P_DIST, "AMOUNT")}},
    });

    /* ---- row 2: POLY MOD, LFO 1, LFO 2, AFTERTOUCH ---- */
    auto lfo = [&](int l) {
        return Sec{l ? "LFO 2" : "LFO 1",
                   {K(l ? P_L2_RATE : P_LFO_RATE, "FREQUENCY"), K(l ? P_L2_SYNC : P_L1_SYNC, "SYNC"),
                    L(P(l ? P_L2_SHAPE : P_LFO_SHAPE), {"Triangle", "Sawtooth", "Ramp", "Square", "Random"}, 64),
                    K(l ? P_L2_AMT : P_LFO_AMT, "INITIAL AMT"),
                    L(P(l ? P_L2_DEST : P_LFO_DEST), {"Freq 1+2", "Freq 1", "Freq 2", "PW 1+2", "Low-pass", "High-pass", "Amp"}, 70, 11.8f),
                    B(P(l ? P_L2_RETRIG : P_L1_RETRIG), "RETRIG")}};
    };
    row(148, {
        {"POLY MOD", {K(P_PM_FENV, "FILTER ENV"), K(P_PM_OSC2, "OSC 2"), B(P(P_PM_DOSC), "FREQ 1", PMO_FREQ),
                      B(P(P_PM_DOSC), "SHAPE 1", PMO_SHAPE), B(P(P_PM_DOSC), "PW 1", PMO_PW),
                      Item{BW, [&](int x, int y) {
                               auto *b = new p67::Button(s, P(P_PM_DFILT), "FILTER", this, [](int) { return false; },
                                                         [](int v) { return (v + 1) % 4; });
                               b->leds = {"LP", "HP"};
                               add(b, {x, y + 34, BW, 70});
                           }}}},
        lfo(0),
        lfo(1),
        {"AFTERTOUCH", {K(P_AT_AMT, "AMOUNT"), K(P_AT_CURVE, "CURVE"), K(P_AT_SMOOTH, "SMOOTH"), K(P_AT_DEST, "DEST"),
                        L(P(P_AT_DEST), {"Off", "Filter", "Swell", "Power", "Vibrato", "LFO 1", "Pitch", "Poly Mod"}, 70, 11.2f)}},
    });

    /* ---- row 3: OSCILLATOR 1, OSCILLATOR 2, LOW SPLIT, FILTER ENVELOPE ---- */
    row(274, {
        {"OSCILLATOR 1", {K(P_O1_FREQ, "FREQUENCY"), BR(P(P_O2_MODE), "SYNC", isSync, sync), SHAPE(P_O1_SHAPE),
                          K(P_O1_PW, "PULSE WIDTH")}},
        {"OSCILLATOR 2", {K(P_O2_FREQ, "FREQUENCY"), K(P_O2_FINE, "FINE"), SHAPE(P_O2_SHAPE), K(P_O2_PW, "PULSE WIDTH"),
                          Item{BW + 6, [&](int x, int y) {   /* LOW FREQ above KEYBOARD */
                              add(new p67::Button(s, P(P_O2_MODE), "LOW FREQ", this, isLow, low), {x, y + 16, BW + 6, 48});
                              add(new p67::Button(s, P(P_O2_MODE), "KEYBOARD", this, isKeyb, keyb), {x, y + 64, BW + 6, 48});
                          }}}},
        {"LOW SPLIT", {GK("split", "SPLIT"), L("split", {"Off", "-1 Oct", "-2 Oct", "-3 Oct"}, 42), Item{KW, [&](int x, int y) {   /* POINT: its note on a small display above the knob */
                           pointDisplay = add(new SegDisplay(3, [this] {
                               auto *p = proc.apvts.getParameter("split_point");
                               return p->getCurrentValueAsText();
                           }, true), {x + 5, y + 12, KW - 10, 24});
                           add(new Knob(s, "split_point", "POINT", this), {x, y + 36, KW, 66});
                       }},
                       B("low_hold", "LOW HOLD")}},
        {"FILTER ENVELOPE", {VEL("fenv_vel"), K(P_FA, "ATTACK"), K(P_FD, "DECAY"), K(P_FS, "SUSTAIN"), K(P_FR, "RELEASE")}, ENV_W},
    });

    /* ---- row 4: MIXER, LOW-PASS FILTER, HIGH-PASS FILTER, AMPLIFIER ENVELOPE ---- */
    row(400, {
        {"MIXER", {K(P_MIX_O1, "OSC 1"), K(P_MIX_O2, "OSC 2"), K(P_O1_SUB, "SUB OCTAVE"), K(P_NOISE, "NOISE")}},
        {"LOW-PASS FILTER", {BIGK(P_CUTOFF, "CUTOFF"), K(P_RESO, "RESONANCE"), K(P_ENV_AMT, "ENV AMOUNT"), VEL(P(P_FVEL)), KB(P(P_KEYTRK))}},
        {"HIGH-PASS FILTER", {K(P_HPF, "CUTOFF"), K(P_HP_RESO, "RESONANCE"), K(P_HP_ENV, "ENV AMOUNT"), VEL("hp_vel"), KB("hp_keytrk")}},
        {"AMPLIFIER ENVELOPE", {VEL(P(P_AVEL)), K(P_AA, "ATTACK"), K(P_AD, "DECAY"), K(P_AS, "SUSTAIN"), K(P_AR, "RELEASE")}, ENV_W},
    });

    /* ---- the program strip ---- */
    for (auto [id, leg, x] : {std::tuple<const char *, const char *, int>{"arp_hold", "HOLD", 68}, {"", "UNISON", 206}}) {
        auto *b = new p67::Button(s, juce::String(id).isEmpty() ? P(P_UNISON) : juce::String(id), leg, this);
        b->key = true;
        add(b, {x, 540, 54, 80});
    }
    add(new Knob(s, P(P_GLIDE), "GLIDE AMT", this), {134, 538, KW, 80});
    add(new Knob(s, P(P_BEND), "BEND RANGE", this), {268, 538, 64, 80});
    auto *prog = new SegDisplay(3, [this] { return juce::String(proc.getCurrentProgram()).paddedLeft('0', 3); });
    prog->onClick = [this] { presetMenu(); };
    add(prog, {342, 546, 108, 52});
    selButtons[0] = add(new SelectButton(*this, 1), {458, 528, 48, 94});
    selButtons[1] = add(new SelectButton(*this, 2), {506, 528, 48, 94});
    for (int d = 0; d < 10; d++)
        progButtons.add(add(new ProgButton(*this, d), {556 + 48 * d, 540, 48, 80}));
    add(new InitKey(*this), {1036, 540, 48, 80});
    auto *name = new SegDisplay(12, [this] {
        if (auto r = readout(); r.isNotEmpty())
            return r;
        auto n = proc.getProgramName(proc.getCurrentProgram()).toUpperCase();
        return shownEdited ? n.paddedRight(' ', 12).substring(0, 12) + "." : n;
    }, true);
    name->onClick = [this] { presetMenu(); };
    add(new WriteKey(*this), {1088, 540, 48, 80});
    nameDisplay = add(name, {1150, 546, 230, 52});
    add(new StepKey(*this, -1), {1222, 601, 40, 33});
    add(new StepKey(*this, 1), {1268, 601, 40, 33});
}

void Prophet67Panel::selectFx(int f)
{
    fx = f;
    proc.uiPage = f;
    fxShown = nullptr;
    for (auto &[c, ef] : fxControls)
        c->setVisible(ef == f);
    if (p67::rendered)                   /* (the OG skin: its knobs' bodies and scales are in the panel's picture) */
        redrawPanel();
    else
        repaint(juce::Rectangle<int>(X0, 400, X1 - X0, 124));
}

juce::String Prophet67Panel::fxValueText() const
{
    auto *p = fxShown;
    if (!p)
        for (auto &[c, ef] : fxControls)
            if (ef == fx)
                if (auto *kn = dynamic_cast<Knob *>(c)) {
                    p = &kn->param;
                    break;
                }
    if (!p)
        return {};
    int v = (int)std::lround(p->convertFrom0to1(p->getValue()));
    if (dynamic_cast<juce::AudioParameterChoice *>(p))
        return p->getCurrentValueAsText().toUpperCase().substring(0, 3);
    return juce::String(v).paddedLeft('0', 3);
}

/* ------------------------------------------------------------------------------ painting --- */
static void paintWood(juce::Graphics &g, juce::Rectangle<float> r, int seed)
{
    using namespace juce;
    ColourGradient base(Colour(0xff3a1f10), r.getX(), 0.0f, Colour(0xff3a1f10), r.getRight(), 0.0f, false);
    base.addColour(0.4, Colour(0xff6a3c1f));
    base.addColour(0.7, Colour(0xff57311a));
    g.setGradientFill(base);
    g.fillRect(r);
    Random rnd(seed);
    for (int i = 0; i < 30; i++) {
        float x0 = r.getX() + rnd.nextFloat() * r.getWidth(), amp = 1.0f + rnd.nextFloat() * 3.5f,
              f = 0.004f + rnd.nextFloat() * 0.01f, ph = rnd.nextFloat() * 6.28f;
        Path p;
        p.startNewSubPath(x0, r.getY());
        for (float y = r.getY(); y <= r.getBottom(); y += 12.0f)
            p.lineTo(x0 + amp * std::sin(y * f + ph) + 1.2f * std::sin(y * f * 3.7f + ph * 2.0f), y);
        bool dark = rnd.nextFloat() < 0.7f;
        g.setColour(dark ? Colour(0xff1e0f06).withAlpha(0.16f + 0.2f * rnd.nextFloat())
                         : Colour(0xff9a6a42).withAlpha(0.10f + 0.12f * rnd.nextFloat()));
        g.strokePath(p, PathStrokeType(0.5f + rnd.nextFloat() * 1.6f));
    }
}

void Prophet67Panel::paintSection(juce::Graphics &g, const Section &s) { drawSection(g, s.r, s.title); }

void Prophet67Panel::paintBackground(juce::Graphics &g)
{
    using namespace juce;
    auto all = Rectangle<float>(0.0f, 0.0f, (float)W, (float)H);
    if (lcd::active) {                   /* the car stereo: a black soft-touch bezel, the glass in it, the frames and legends on it */
        g.setGradientFill(ColourGradient(Colour(0xff23242a), 0.0f, 0.0f, Colour(0xff121316), 0.0f, (float)H, false));
        g.fillRect(all);
        Random rnd(6);
        for (int i = 0; i < 6000; i++) {
            float x = rnd.nextFloat() * (float)W, y = rnd.nextFloat() * (float)H;
            g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.04f + 0.04f * rnd.nextFloat()));
            g.fillRect(x, y, 1.0f, 1.0f);
        }
        for (float sx : {20.0f, (float)W - 20.0f})   /* the bezel's screws */
            for (float sy : {60.0f, (float)H - 60.0f}) {
                g.setColour(Colour(0xff0a0a0b));
                g.fillEllipse(sx - 7.0f, sy - 7.0f, 14.0f, 14.0f);
                g.setGradientFill(ColourGradient(Colour(0xff5a5c62), sx - 3.0f, sy - 3.0f, Colour(0xff1c1d20), sx + 5.0f, sy + 5.0f, true));
                g.fillEllipse(sx - 5.5f, sy - 5.5f, 11.0f, 11.0f);
                g.setColour(Colour(0xff0e0e10));
                g.drawLine(sx - 3.5f, sy, sx + 3.5f, sy, 1.6f);
                g.drawLine(sx, sy - 3.5f, sx, sy + 3.5f, 1.6f);
            }
        auto glass = Rectangle<float>(40.0f, 3.0f, (float)W - 80.0f, (float)H - 6.0f);
        g.setColour(Colour(0xff050505));
        g.fillRoundedRectangle(glass.expanded(5.0f), 9.0f);
        g.setColour(Colours::white.withAlpha(0.07f));
        g.drawRoundedRectangle(glass.expanded(5.5f), 9.5f, 1.0f);
        {
            Graphics::ScopedSaveState ss(g);
            Path clip;
            clip.addRoundedRectangle(glass, 6.0f);
            g.reduceClipRegion(clip);
            drawPanelFace(g, glass, 0);
            for (auto &sec : sections)
                paintSection(g, sec);
            drawLegend(g, "PROGRAM", Rectangle<float>(342.0f, 600.0f, 108.0f, 14.0f));
            drawLegend(g, "PROGRAM NAME", Rectangle<float>(1150.0f, 532.0f, 230.0f, 12.0f), 9.5f);
            drawTag(g, Rectangle<float>(1390.0f, 553.0f, 114.0f, 40.0f));
            /* the glass's inner shadow at its edges */
            for (int i = 0; i < 8; i++) {
                g.setColour(Colours::black.withAlpha(0.06f));
                g.drawRoundedRectangle(glass.reduced((float)i), 6.0f, 1.0f);
            }
        }
        return;
    }
    auto panel = all.reduced(40.0f, 0.0f);
    drawPanelFace(g, panel, 9000);
    rvart::lampFalloff(g, panel);

    /* the end cheeks: oiled walnut */
    drawWoodCheek(g, all.withWidth(40.0f), false, 1);
    drawWoodCheek(g, all.withLeft((float)W - 40.0f), true, 2);
    for (float x : {40.0f, (float)W - 40.0f}) {
        bool left = x < 100.0f;
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.55f), x, 0.0f, Colours::transparentBlack, x + (left ? 12.0f : -12.0f), 0.0f, false));
        g.fillRect(left ? Rectangle<float>(x, 0.0f, 12.0f, (float)H) : Rectangle<float>(x - 12.0f, 0.0f, 12.0f, (float)H));
    }

    for (auto &s : sections)
        paintSection(g, s);

    /* the strip's legends */
    drawLegend(g, "PROGRAM", Rectangle<float>(342.0f, 600.0f, 108.0f, 14.0f));
    drawLegend(g, "PROGRAM NAME", Rectangle<float>(1150.0f, 532.0f, 230.0f, 12.0f), 9.5f);

    /* the maker's tag, where a badge would be */
    drawTag(g, Rectangle<float>(1390.0f, 553.0f, 114.0f, 40.0f));

    /* a few years of use (worn round the knobs played most), and the lamp's reflection here and there */
    std::vector<Rectangle<float>> keepOut;
    std::vector<Point<float>> played;
    for (auto *c : getChildren())
        if (c->isVisible()) {
            keepOut.push_back(c->getBounds().toFloat());
            if (auto *kn = dynamic_cast<Knob *>(c)) {
                auto id = kn->param.getParameterID();
                if (id.contains("cutoff") || id.contains("reso") || id.contains("env_amt") || id.contains("volume"))
                    played.push_back(kn->getBounds().toFloat().getTopLeft() + kn->cap().getCentre());
            }
        }
    rvart::wear(g, panel, 1.0f / juce::jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), played, keepOut);   /* (its dust as fine as the screen) */
    /* (the powder coat is matte: no broken mirror of the lamp in it, only its fall-off) */
    /* the knobs and the buttons, rendered with their shadows on the sheet (each a little different); their lines,
     * lights and presses drawn by themselves on top */
    int seed = 1;
    for (auto *c : getChildren()) {
        if (!c->isVisible())
            continue;
        auto o = c->getBounds().toFloat().getTopLeft();
        if (auto *kn = dynamic_cast<Knob *>(c)) {
            auto rp = kn->getRotaryParameters();
            drawKnobScale(g, kn->dial() + o, rp.startAngleRadians, rp.endAngleRadians, (bool)kn->getProperties()["bipolar"]);
            rvart::knobBody(g, kn->cap() + o, 1 + kn->getX() * 7 + kn->getY() * 131, rvart::BLACK);   /* (its seed: its line's too) */
        } else if (auto *b = dynamic_cast<p67::Button *>(c)) {
            auto cp = b->cap();
            if (!cp.isEmpty())
                rvart::buttonBody(g, cp + o, 1, false, seed++);
        } else if (auto *lb = dynamic_cast<LookButton *>(c))
            rvart::buttonBody(g, lb->cap() + o, 1, false, seed++);
        else if (auto *fs = dynamic_cast<FxSelect *>(c))
            rvart::buttonBody(g, fs->cap() + o, 1, false, seed++);
    }
}

void Prophet67Panel::paint(juce::Graphics &g)
{
    float sc = g.getInternalContext().getPhysicalPixelScaleFactor();
    /* (under the section zoom: the whole panel at the size without the zoom, the shown section sharp on top) */
    float full = sharp.full(sc);
    if (sharp.remake(background, backgroundScale, full)) {
        backgroundScale = full;
        background = juce::Image(juce::Image::RGB, juce::jmax(1, (int)std::ceil(W * full)), juce::jmax(1, (int)std::ceil(H * full)), true);
        juce::Graphics bg(background);
        bg.addTransform(juce::AffineTransform::scale(full));
        paintBackground(bg);
    }
    g.drawImage(background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    sharp.draw(g, sc, backgroundScale, [this](juce::Graphics &zg, float d) { paintBackground(zg); });

}

void Prophet67Panel::applyLight(const rvart::Light &l, bool render)
{
    rvart::setLight(l);
    if (render) {
        rvart::releaseRendered();
        background = juce::Image();
    }
    winsize::remember("PROBLEM-6", {{"lightScene", (double)l.scene}, {"lampU", (double)l.u}, {"lampV", (double)l.v}, {"lightWarm", (double)l.warm},
                                 {"lightHard", (double)l.hard}, {"lightCustom", l.custom ? 1.0 : 0.0}});
    repaint();
}

void Prophet67Panel::openLight()
{
    auto pad = std::make_unique<LightPad>(*this);
    auto where = lightButton != nullptr ? lightButton->getScreenBounds() : getScreenBounds().withSize(20, 20);
    juce::CallOutBox::launchAsynchronously(std::move(pad), where, nullptr);
}

/* over everything: the light's colour (a pool round the lamp), the room's dark, the corners, and in a dim room the
 * LEDs', the lit buttons' and the display's glow on the black */
void Prophet67Panel::paintOverChildren(juce::Graphics &g)
{
    using juce::Colour;
    if (lcd::active) {                   /* the glass: the room's reflection, a soft band across it (a hint, it does not hide) */
        auto gl = juce::Rectangle<float>(40.0f, 3.0f, (float)W - 80.0f, (float)H - 6.0f);
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clip;
        clip.addRoundedRectangle(gl, 6.0f);
        g.reduceClipRegion(clip);
        juce::Path band;
        band.addQuadrilateral(gl.getX() + gl.getWidth() * 0.60f, gl.getY(), gl.getX() + gl.getWidth() * 0.69f, gl.getY(),
                              gl.getX() + gl.getWidth() * 0.55f, gl.getBottom(), gl.getX() + gl.getWidth() * 0.46f, gl.getBottom());
        g.setColour(juce::Colours::white.withAlpha(lcd::dark ? 0.018f : 0.05f));
        g.fillPath(band);
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(lcd::dark ? 0.03f : 0.09f), gl.getX(), gl.getY(),
                                               juce::Colours::transparentWhite, gl.getX() + gl.getWidth() * 0.35f, gl.getY() + gl.getHeight() * 0.6f, false));
        g.fillRect(gl);
        return;
    }
    const auto &L = rvart::light();
    const auto r = juce::Rectangle<float>(0, 0, (float)W, (float)H);
    const float m = juce::jmin(1.0f, std::hypot(L.u, L.v));
    const juce::Point<float> pool(r.getCentreX() + L.u * (float)W * 0.42f, r.getCentreY() + L.v * (float)H * 0.55f);
    if (std::abs(L.warm) > 0.01f) {
        Colour tc = L.warm > 0 ? Colour(0xffff9440) : Colour(0xff4f98ff);
        float a = std::abs(L.warm);
        g.setGradientFill(juce::ColourGradient(tc.withAlpha(0.10f * a), pool.x, pool.y, tc.withAlpha(0.03f * a), pool.x + (float)W * 0.9f, pool.y, true));
        g.fillRect(r);
    }
    if (L.room < 0.999f) {
        float d = 1.0f - L.room;
        g.setGradientFill(juce::ColourGradient(Colour(0xff050404).withAlpha(juce::jmin(0.5f, d * 0.45f)), pool.x, pool.y,
                                               Colour(0xff050404).withAlpha(juce::jmin(0.9f, d * 1.18f)), pool.x + (float)W * (0.55f + 0.3f * (1.0f - m)), pool.y, true));
        g.fillRect(r);
    }
    if (L.vignette > 0.001f) {
        juce::ColourGradient vg(Colour(0x00000000), r.getCentreX(), r.getCentreY(), Colour(0xff000000).withAlpha(L.vignette * 0.55f),
                                r.getCentreX() + (float)W * 0.62f, r.getCentreY(), true);
        vg.addColour(0.55, Colour(0x00000000));
        g.setGradientFill(vg);
        g.fillRect(r);
    }
    const float dark = 1.0f - L.room;
    if (dark > 0.05f) {
        auto glow = [&](juce::Point<float> p, float lvl, float size) {
            if (lvl < 0.05f) return;
            float rad = size + 16.0f * dark;
            g.setGradientFill(juce::ColourGradient(Colour(0xffff3a1e).withAlpha(juce::jmin(1.0f, 0.5f * lvl * dark)), p.x, p.y, Colour(0x00ff3a1e), p.x + rad, p.y, true));
            g.fillEllipse(p.x - rad, p.y - rad, 2 * rad, 2 * rad);
        };
        for (auto *c : getChildren()) {
            auto cb = c->getBounds().toFloat();
            if (auto *b = dynamic_cast<p67::Button *>(c)) {
                if (!b->cap().isEmpty() && b->leds.isEmpty() && b->isOn(b->value))
                    glow(b->cap().getCentre() + cb.getTopLeft(), 1.0f, 16.0f);
            } else if (auto *lb = dynamic_cast<LookButton *>(c)) {
                if (lb->lit())
                    glow(lb->cap().getCentre() + cb.getTopLeft(), 1.0f, 16.0f);
            } else if (dynamic_cast<SegDisplay *>(c) != nullptr) {   /* (the red displays' glow) */
                g.setGradientFill(juce::ColourGradient(Colour(0xffff2d1c).withAlpha(0.12f * dark), cb.getCentreX(), cb.getCentreY(), Colour(0x00ff2d1c),
                                                       cb.getCentreX() + cb.getWidth() * 0.9f, cb.getCentreY(), true));
                g.fillRect(cb.expanded(60.0f));
            }
        }
    }
}

/* ------------------------------------------------------------------------------- the rest --- */
juce::String Prophet67Panel::readout() const
{
    if (!shown || juce::Time::getMillisecondCounter() - shownAt > READOUT_MS)
        return {};
    auto id = shown->getParameterID();
    int i = id.startsWithChar('p') && id.substring(1).containsOnly("0123456789") ? id.substring(1).getIntValue() : -1;
    if (i < 0 || i >= NPARAM)
        return {};
    int v = (int)std::lround(proc.apvts.getRawParameterValue(id)->load());
    auto val = (PARAMS[i].kind == PK_CHOICE ? shown->getCurrentValueAsText() : Prophet67Processor::valueText(i, v)).toUpperCase();
    static const std::map<int, const char *> SHORT = {
        {P_VINTAGE, "SLOP"}, {P_O1_FREQ, "OSC1"}, {P_O2_FREQ, "OSC2"}, {P_O2_FINE, "OSC2 FINE"},
        {P_FA, "FLT A"}, {P_FD, "FLT D"}, {P_FS, "FLT S"}, {P_FR, "FLT R"},
        {P_AA, "AMP A"}, {P_AD, "AMP D"}, {P_AS, "AMP S"}, {P_AR, "AMP R"},
        {P_LFO_RATE, "LFO1"}, {P_L2_RATE, "LFO2"}, {P_RESO, "RESO"}, {P_SPREAD, "SPREAD"}};
    auto sh = SHORT.find(i);
    auto nm = juce::String(sh != SHORT.end() ? sh->second : PARAMS[i].name).toUpperCase();
    int room = 12 - val.length() - 1;
    return room < 1 ? val.substring(0, 12) : nm.substring(0, room).trimEnd() + " " + val;
}

void Prophet67Panel::touched(juce::RangedAudioParameter &p)
{
    if (!fromWatch) {                    /* turned on the panel: its value in the name display for a moment */
        shown = &p;
        shownAt = juce::Time::getMillisecondCounter();
        if (nameDisplay)
            nameDisplay->repaint();
    }
    for (auto &[c, ef] : fxControls)
        if (auto *kn = dynamic_cast<Knob *>(c); kn && &kn->param == &p) {
            fxShown = &p;
            if (fxDisplay)
                fxDisplay->repaint();
        }
    if (pointDisplay && p.getParameterID() == "split_point")
        pointDisplay->repaint();
}

void Prophet67Panel::timerCallback()
{
    if (int i = watch.poll(proc); i >= 0) if (auto *rp = dynamic_cast<juce::RangedAudioParameter *>(proc.getParameters()[i])) {
        fromWatch = true;
        touched(*rp);
        fromWatch = false;
    }
    if (armed)                           /* (BANK or TENS blinking) */
        for (auto *b : selButtons)
            if (b)
                b->repaint();
    if (shown && juce::Time::getMillisecondCounter() - shownAt > READOUT_MS) {
        shown = nullptr;
        if (nameDisplay)
            nameDisplay->repaint();
    }
    if (++tick % 3 == 0) {
        bool e = false;
        int prog = proc.getCurrentProgram();
        if (auto *d = proc.programData(prog))
            for (int i = 0; i < NPARAM && !e; i++)
                e = (int)std::lround(proc.apvts.getRawParameterValue(Prophet67Processor::paramId(i))->load()) != d[i];
        if (e != shownEdited || prog != shownProgram) {
            shownEdited = e;
            if (prog != shownProgram)
                tens = prog / 10;
            shownProgram = prog;
            repaint(juce::Rectangle<int>(330, 530, 1060, 100));
        }
        if (fxDisplay)
            fxDisplay->repaint();
    }
    if (pointDisplay) {                  /* (POINT turned by the host, automation, a MIDI learn) */
        int pt = (int)proc.apvts.getRawParameterValue("split_point")->load();
        if (pt != pointShown) {
            pointShown = pt;
            pointDisplay->repaint();
        }
    }
}

void Prophet67Panel::presetMenu()
{
    juce::PopupMenu m;
    auto item = [this](juce::PopupMenu &menu, int i) {
        menu.addItem(i + 1, juce::String(i).paddedLeft('0', 3) + "   " + proc.getProgramName(i), true, i == proc.getCurrentProgram());
    };
    m.addSectionHeader("FACTORY");               /* the INIT PATCH and the three SIGNATURE sounds */
    for (int i = 0; i < Prophet67Processor::NFACTORY; i++)
        item(m, i);
    m.addSectionHeader("YOUR PROGRAMS");
    std::vector<int> ownIdx;   /* WRITE's, by their subfolder (Bass, Pads ...) */
    std::vector<juce::String> ownCat;
    int ownCur = -1;
    for (int i = Prophet67Processor::NFACTORY; i < proc.programCount(); i++)
        if (proc.userPresets[(size_t)(i - Prophet67Processor::NFACTORY)].p6 < 0) {
            if (i == proc.getCurrentProgram())
                ownCur = (int)ownIdx.size();
            ownIdx.push_back(i);
            ownCat.push_back(proc.userCategories[(size_t)(i - Prophet67Processor::NFACTORY)]);
        }
    bool own = !ownIdx.empty();
    swtd::presets::addGrouped(m, ownCat, ownCur, [&](juce::PopupMenu &t, int k) { item(t, ownIdx[(size_t)k]); });
    if (!own)
        m.addItem(-1, "(WRITE keeps the sound as a program of your own)", false, false);
    /* LOAD P6 SYSEX's: by the Prophet-6's banks, numbered as on it */
    juce::PopupMenu bank[10];
    bool bankHere[10] = {}, any = false;
    for (int i = Prophet67Processor::NFACTORY; i < proc.programCount(); i++) {
        int num = proc.userPresets[(size_t)(i - Prophet67Processor::NFACTORY)].p6;
        if (num < 0)
            continue;
        int b = juce::jlimit(0, 9, num / 100);
        bank[b].addItem(i + 1, juce::String(num).paddedLeft('0', 3) + "   " + proc.getProgramName(i), true, i == proc.getCurrentProgram());
        bankHere[b] |= i == proc.getCurrentProgram();
        any = true;
    }
    if (any) {
        m.addSectionHeader("P6 LIBRARY");
        for (int b = 0; b < 10; b++)
            if (bank[b].getNumItems() > 0)
                m.addSubMenu(b == 9 ? juce::String("EDIT BUFFER") : "BANK " + juce::String(b) + "   (" + juce::String(b * 100).paddedLeft('0', 3) + "-"
                                 + juce::String(b * 100 + 99) + ")", bank[b], true, nullptr, bankHere[b]);
    }
    m.addSeparator();
    m.addItem(LOAD_P6, "LOAD P6 SYSEX...");
    m.addItem(HW_LINK, "HW LINK: YOUR PROPHET-6...");
    juce::Component::SafePointer<Prophet67Panel> self(this);
    auto area = nameDisplay ? nameDisplay->getScreenBounds() : getScreenBounds();
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(area).withMinimumWidth(240), [self](int r) {
        if (!self)
            return;
        if (r == LOAD_P6)
            self->loadP6();
        else if (r == HW_LINK && self->hwLink)
            self->proc.hw.showPanel(*self->hwLink);
        else if (r > 0) {
            self->proc.setCurrentProgram(r - 1);
            self->repaint();
        }
    });
}

void Prophet67Panel::loadP6()
{
    chooser = std::make_unique<juce::FileChooser>("LOAD P6 SYSEX: a Prophet-6 program file",
                                                  juce::File::getSpecialLocation(juce::File::userHomeDirectory), "*.syx");
    juce::Component::SafePointer<Prophet67Panel> self(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [self](const juce::FileChooser &fc) {
        if (!self)
            return;
        auto f = fc.getResult();
        if (f == juce::File())
            return;
        int n = self->proc.importP6(f);
        auto folder = Prophet67Processor::p6Folder();
        if (n <= 0) {
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "LOAD P6 SYSEX",
                                                   "No Prophet-6 programs could be read from this file or written to\n" + folder.getFullPathName());
            return;
        }
        /* straight to the first one, so it is on the display and under the keys at once */
        auto &proc = self->proc;
        for (int i = Prophet67Processor::NFACTORY; i < proc.programCount(); i++)
            if (proc.userPresets[(size_t)(i - Prophet67Processor::NFACTORY)].p6 == proc.lastImportedP6) {
                proc.setCurrentProgram(i);
                break;
            }
        juce::String msg = (n == 1 ? juce::String("1 Prophet-6 program is") : juce::String(n) + " Prophet-6 programs are")
                         + " now loaded and in the program menu, under P6 LIBRARY.\n\nThe files are in:\n" + folder.getFullPathName();
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::InfoIcon, "LOAD P6 SYSEX", msg, "OK", "OPEN FOLDER", nullptr,
                                           juce::ModalCallbackFunction::create([folder](int r) {
                                               if (r == 0)
                                                   folder.revealToUser();
                                           }));
        self->repaint();
    });
}

/* ============================================================================== the editor === */
Prophet67Editor::Prophet67Editor(Prophet67Processor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    addAndMakeVisible(panel);
    panel.setBounds(0, 0, Prophet67Panel::W, Prophet67Panel::H);
    zoom.setSections(panel.zoomSections());   /* (the section zoom: a click on a section's name) */
    const double W = Prophet67Panel::W, H = Prophet67Panel::H;
    /* the size it was left at, read before the limits below resize the empty window; a new instance (still at the
     * default size): the size last used anywhere */
    const float kept = proc.uiScale.load();
    setResizable(true, true);
    setResizeLimits((int)(W * 0.5), (int)(H * 0.5), (int)(W * 1.6), (int)(H * 1.6));
    getConstrainer()->setFixedAspectRatio(W / H);
    float s = juce::jlimit(0.5f, 1.6f, std::abs(kept - 0.82f) < 1e-4f ? (float)winsize::last("PROBLEM-6", 0.82) : kept);
    sized = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    help.withManual(kManual, juce::String::fromUTF8("PROBLEM 6"));
    addAndMakeVisible(help);
    help.place(0.9645f, 0.94f, 0.014f);
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        if (auto *k = dynamic_cast<p67::Knob *>(&c)) f = k->tip(); else if (auto *k = dynamic_cast<p67::ParamView *>(&c)) f = k->tip(); else if (auto *k = dynamic_cast<LookButton *>(&c)) f = k->tip();
        return f;
    });
    if (welcome::pending("PROBLEM-6")) {
        welcome::Card::Info wi;
        wi.plugin = "PROBLEM-6";
        wi.title = "PROBLEM 6";
        wi.glow = p67::col::redLed;
        for (int i = 1; i < Prophet67Processor::NFACTORY && i <= 3; i++)
            { juce::String n(Prophet67Processor::factoryPatch(i).name, (size_t)strnlen(Prophet67Processor::factoryPatch(i).name, NAME_LEN)); wi.signature.add(n.startsWith("SIG ") ? n.substring(4) : n); }
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<Prophet67Editor>(this)] {
            if (sp != nullptr)
                sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
}

void Prophet67Editor::resized()
{
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    help.place(0.9645f, 0.94f, 0.014f);
    float s = (float)getWidth() / (float)Prophet67Panel::W;
    zoom.resized();                          /* (the panel\'s scale, or the zoomed section\'s) */
    if (!sized)
        return;
    proc.uiScale = s;
    winsize::remember("PROBLEM-6", (double)s);
}

/* the section zoom's sections: each frame and its name, as the panel's picture draws them */
std::vector<szoom::Section> Prophet67Panel::zoomSections()
{
    return szoom::collect([this](juce::Graphics &g) { paintBackground(g); });
}
