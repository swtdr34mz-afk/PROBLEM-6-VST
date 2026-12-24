/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROPHET 67) */
#include "PluginProcessor.h"
#include "SwtdPresets.h"
#include "PanelDialog.h"
#include "SwtdWelcome.h"
#include "WindowSize.h"
#include "P6Import.h"
#include <cstring>
#include "PluginEditor.h"
#include "BinaryData.h"
#include "Sections.h"
#include "fastmath.h"
#include "envtab.h"
#include "SwtdFolder.h"

/* LOW SPLIT's scales and the rest: KeySplit.h (shared with the MPC plugin) */
using namespace p67split;
namespace {
juce::String noteName(int n) { return juce::String(NOTE[n % 12]) + juce::String(n / 12 - 2); }   /* 60: C3 (as Cubase and the MPC) */
} // namespace

/* ------------------------------------------------------------------------------- parameters --- */
juce::String Prophet67Processor::valueText(int i, int v)
{
    auto secs = [](float t) {
        return t < 1.0f ? juce::String(juce::roundToInt(t * 1000.0f)) + "ms"
                        : (t < 10.0f ? juce::String(t, 1) : juce::String(juce::roundToInt(t))) + "s";
    };
    switch (i) {
    case P_FA: case P_FD: case P_FR: case P_AA: case P_AD: case P_AR:
        return secs(eng_env_time(i, v));
    case P_LFO_RATE: case P_L2_RATE: {
        float hz = eng_lfo_hz(i, v);
        return (hz < 100.0f ? juce::String(hz, hz < 1.0f ? 2 : 1) : juce::String(juce::roundToInt(hz))) + "Hz";
    }
    case P_O1_SHAPE: case P_O2_SHAPE: {   /* the morph: TRI at 0, SAW in the middle, PULSE at the top (wave_set) */
        static const char *const W[3] = {"TRI", "SAW", "PULSE"};
        float x = (float)v / (float)PARAMS[i].max * 2.0f;
        int a = x < 1.0f ? 0 : 1, pct = juce::roundToInt((x - (float)a) * 100.0f);
        if (pct <= 0) return juce::String(W[a]);
        if (pct >= 100) return juce::String(W[a + 1]);
        return juce::String(W[a]) + " > " + W[a + 1] + " " + juce::String(pct) + "%";
    }
    default: break;
    }
    if (PARAMS[i].kind == PK_KNOB)
        return juce::String(juce::roundToInt(v * 100.0f / PARAMS[i].max)) + "%";
    char t[24];
    param_text(i, v, t);
    return juce::String(t);
}

juce::AudioProcessorValueTreeState::ParameterLayout Prophet67Processor::createLayout(std::atomic<bool> *dlSynced)
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < NPARAM; i++) {
        const param_t &d = PARAMS[i];
        juce::String sec(sectionOf(i)), name = sec == d.name ? sec : sec + " " + d.name;
        if (i == P_O2_MODE)
            name = "OSC 2 MODE";             /* (MIXER's OSC 2 is the level) */
        int def = d.kind == PK_BIPOLAR || d.kind == PK_FINE ? 64 : FACTORY[0].p[i];   /* (a double-click: the middle) */
        if (d.kind == PK_CHOICE) {
            juce::StringArray ch;
            for (int k = 0; k <= d.max; k++)
                ch.add(d.choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{paramId(i), 1}, name, ch, def));
        } else {
            layout.add(std::make_unique<juce::AudioParameterInt>(
                juce::ParameterID{paramId(i), 1}, name, 0, d.max, def,
                juce::AudioParameterIntAttributes().withStringFromValueFunction([i, dlSynced](int v, int) {
                    if (PARAMS[i].kind == PK_DTIME && dlSynced->load())
                        return juce::String(DL_SYNC_NAME[v * NDLS / 128]);
                    return valueText(i, v);
                })));
        }
    }
    auto choice = [&](const char *id, const char *name, juce::StringArray ch, int def) {
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{id, 1}, name, ch, def));
    };
    auto integer = [&](const char *id, const char *name, int lo, int hi, int def, std::function<juce::String(int)> txt) {
        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID{id, 1}, name, lo, hi, def,
            juce::AudioParameterIntAttributes().withStringFromValueFunction([txt](int v, int) { return txt(v); })));
    };
    auto num = [](int v) { return juce::String(v); };
    juce::StringArray rates{"1/8", "1/8T", "1/16", "1/16T", "1/32"};
    juce::StringArray scales{"CHROMA"};
    for (int i = 0; i < NSC; i++)
        scales.add(SCALES[i].name);
    juce::StringArray keys;
    for (int i = 0; i < 12; i++)
        keys.add(NOTE[i]);
    /* HIGH-PASS VELOCITY and KEYBOARD: the plugin's own (on the FM-1, the high-pass follows the low-pass's) */
    integer("hp_vel", "HIGH-PASS VELOCITY", 0, 127, FACTORY[0].p[P_FVEL], num);
    choice("hp_keytrk", "HIGH-PASS KEYBOARD", {"OFF", "HALF", "FULL"}, FACTORY[0].p[P_KEYTRK]);
    integer("fenv_vel", "FILTER ENV VELOCITY", 0, 127, 0, num);
    /* OSC 2 KEYBOARD as the P6's: its own switch, also without LOW FREQ (off: one pitch whatever the key) */
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"o2_keyb", 1}, "OSC 2 KEYBOARD", true));   /* velocity to the filter envelope (both filters); off in the factory programs */
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"arp_on", 1}, "ARP ON", false));
    choice("arp_mode", "ARP MODE", {"UP", "DOWN", "UP-DN", "RANDOM", "PLAYED"}, 0);
    choice("arp_rate", "ARP RATE", rates, 2);
    integer("arp_oct", "ARP OCTAVES", 1, 4, 1, num);
    integer("arp_gate", "ARP GATE", 5, 100, 50, [](int v) { return juce::String(v) + "%"; });
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"arp_hold", 1}, "ARP HOLD", false));
    integer("swing", "SWING", 0, 50, 0, [](int v) { return juce::String(v) + "%"; });
    choice("split", "SPLIT", {"OFF", "-1 OCT", "-2 OCT", "-3 OCT"}, 0);
    integer("split_point", "SPLIT POINT", 24, 96, 60, [](int v) { return noteName(v); });
    choice("scale_l", "SCALE L", scales, 0);
    choice("scale_r", "SCALE R", scales, 0);
    choice("key", "KEY", keys, 0);
    choice("follow", "FOLLOW", {"KEY", "ROOT", "WHITE"}, 1);
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"low_hold", 1}, "LOW HOLD", false));
    integer("balance", "BALANCE", -50, 50, 0, [](int v) { return (v > 0 ? "+" : "") + juce::String(v); });
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"volume", 1}, "VOLUME", juce::NormalisableRange<float>(0.0f, 1.0f), 0.7f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return v <= 0.0001f ? juce::String("-inf") : juce::String(20.0f * std::log10(v * v * 2.0f), 1) + " dB"; })));
    /* VCM (not part of a sound: the instrument's own voice cards, for every sound; 0 = off) */
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ "vcm", 1 }, "VCM", juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f,
                                                           juce::AudioParameterFloatAttributes().withLabel("%")));
    return layout;
}

Prophet67Processor::Prophet67Processor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PROPHET67", createLayout(&dlSynced))
{
    keepLegacyBank();
    loadUserPresets();
    setCurrentProgram(0);                    /* a new instance starts from the INIT PATCH (a saved state replaces it) */
    setupRemote();
    setupHardware();
}

/* the factory: the INIT PATCH and the SIGNATURE sounds to learn from (POLY PAD pad, BRASS 6 poly, FAT BASS bass, ARP1 LS) - the
 * rest is the player's to make. LEGACY: the sixteen factory programs and the 50 of the sound library, kept as their own
 * presets for players who had PROBLEM 6 before (written once to Presets/Legacy) */
const patch_t &Prophet67Processor::factoryPatch(int i)
{
    static const patch_t init = [] {
        patch_t p = FACTORY[NPRESETS - 1];
        std::memset(p.name, 0, sizeof p.name);
        std::memcpy(p.name, "INIT PATCH", 10);
        return p;
    }();
    static const patch_t arp1ls = {"ARP1 LS", {24, 64, 0, 72, 12, 66, 127, 0, 43, 42, 0, 0, 95, 42, 100, 5, 0, 1, 70, 64, 0, 70, 22, 42, 0, 83, 77, 24, 69, 0, 0, 0, 64, 64, 0, 0, 95, 30, 113, 0, 0, 0, 40, 64, 30, 0, 0, 20, 0, 0, 0, 0, 32, 118, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 64, 30, 40, 54, 81, 54, 30, 50, 64, 1}};   /* (made for the arp) */
    switch (i) {
    case 4: return arp1ls;
    case 1: return FACTORY[0];
    case 2: return FACTORY[1];
    case 3: return FACTORY[3];
    default: return init;
    }
}
const patch_t &Prophet67Processor::legacyPatch(int k)
{
    return k < NPRESETS ? FACTORY[k] : VST_PRESETS[k - NPRESETS];
}

void Prophet67Processor::keepLegacyBank()
{
    bool usedBefore = winsize::file("PROBLEM-6").existsAsFile() || swtd::folder::of("PROBLEM 6").isDirectory()
                      || swtd::folder::of("PROPHET 67").isDirectory();
    if (!welcome::firstRun("PROBLEM-6", usedBefore))
        return;
    auto folder = presetFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    for (int k = 0; k < NLEGACY; k++) {
        auto &pt = legacyPatch(k);
        juce::String name(pt.name, (size_t)strnlen(pt.name, NAME_LEN));
        juce::XmlElement xml("PROPHET67PRESET");
        xml.setAttribute("name", name);
        xml.setAttribute("version", 1);
        for (int i = 0; i < NPARAM; i++)
            xml.setAttribute("p" + juce::String(i), (int)pt.p[i]);
        xml.setAttribute("hp_vel", (int)pt.p[P_FVEL]);
        xml.setAttribute("hp_keytrk", (int)pt.p[P_KEYTRK]);
        xml.setAttribute("fenv_vel", 0);
        auto f = folder.getChildFile(juce::String(k + 1).paddedLeft('0', 3) + " " + juce::File::createLegalFileName(name) + ".p67");
        if (!f.existsAsFile())
            xml.writeTo(f);
    }
}

/* the hardware link: the Prophet-6's description (swtd-hw/synths/, shared with 0MN1), its bytes to PROBLEM 6's sound
 * and back (P6Import). The way out needs the bytes of a sound that came from the Prophet-6 (GET or LOAD first): what
 * PROBLEM 6 has no knob for is taken from there */
void Prophet67Processor::setupHardware()
{
    juce::String err;
    hw.setProfile(swtd::hw::Profile::fromJson(
        juce::String::fromUTF8(BinaryData::sequentialprophet6_json, BinaryData::sequentialprophet6_jsonSize), err));
    jassert(hw.profile() != nullptr);
    hw.hooks.load = [this](const swtd::hw::Dump &d) {
        P6Program pr;
        if (!p6FromRaw(d.raw, pr))
            return;
        for (int i = 0; i < NPARAM; i++)
            if (auto *p = apvts.getParameter(paramId(i)))
                p->setValueNotifyingHost(p->convertTo0to1((float)pr.p[i]));
        for (auto [id, v] : {std::pair{"hp_vel", pr.hpVel}, {"hp_keytrk", pr.hpKt}, {"fenv_vel", pr.fenvVel}, {"o2_keyb", pr.o2Kb}})
            if (auto *p = apvts.getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1((float)v));
    };
    hw.hooks.current = [this](const swtd::hw::Dump *base, std::vector<uint8_t> &raw) {
        if (base == nullptr || base->raw.size() < 127)
            return false;
        P6Program pr;
        for (int i = 0; i < NPARAM; i++)
            pr.p[i] = (uint8_t)juce::jlimit(0, 255, (int)std::lround(apvts.getRawParameterValue(paramId(i))->load()));
        pr.hpVel = (int)std::lround(apvts.getRawParameterValue("hp_vel")->load());
        pr.hpKt = (int)std::lround(apvts.getRawParameterValue("hp_keytrk")->load());
        pr.fenvVel = (int)std::lround(apvts.getRawParameterValue("fenv_vel")->load());
        P6Program was;
        p6FromRaw(base->raw, was);
        pr.name = was.name;
        /* the same sound over the same bytes as last time: the same answer */
        std::vector<uint8_t> key(pr.p, pr.p + NPARAM);
        key.push_back((uint8_t)pr.hpVel);
        key.push_back((uint8_t)pr.hpKt);
        key.push_back((uint8_t)pr.fenvVel);
        key.insert(key.end(), base->raw.begin(), base->raw.end());
        if (key != hwCacheFor) {
            hwCache = p6ToRaw(pr, base->raw);
            hwCacheFor = std::move(key);
        }
        raw = hwCache;
        return true;
    };
}

/* the phone remote: the filters, the envelopes, the effects, arp, glide and unison, and the programs (< >) */
void Prophet67Processor::setupRemote()
{
    using K = swtd::remote::Kind;
    auto id = [](int p) { return paramId(p); };
    for (auto [p, label] : {std::pair{(int)P_CUTOFF, "Cutoff"}, {(int)P_RESO, "Resonance"}, {(int)P_ENV_AMT, "Env Amount"}, {(int)P_HPF, "High-Pass"},
                            {(int)P_HP_RESO, "HP Reso"}, {(int)P_DIST, "Distortion"}})
        remote.addParam(id(p), label, "FILTER");
    for (auto [p, label] : {std::pair{(int)P_FA, "F Attack"}, {(int)P_FD, "F Decay"}, {(int)P_FS, "F Sustain"}, {(int)P_FR, "F Release"},
                            {(int)P_AA, "A Attack"}, {(int)P_AD, "A Decay"}, {(int)P_AS, "A Sustain"}, {(int)P_AR, "A Release"}})
        remote.addParam(id(p), label, "ENVELOPES");
    for (auto [p, label] : {std::pair{(int)P_CH_MIX, "Chorus"}, {(int)P_RV_MIX, "Reverb"}, {(int)P_RV_DECAY, "Rev Decay"}, {(int)P_DL_MIX, "Delay"},
                            {(int)P_DL_FB, "Feedback"}, {(int)P_LFO_AMT, "LFO Amount"}, {(int)P_LFO_RATE, "LFO Rate"}, {(int)P_VINTAGE, "Slop"}})
        remote.addParam(id(p), label, "FX");
    remote.addParam("arp_on", "Arp", "PERFORM", K::toggle);
    remote.addParam("arp_hold", "Arp Hold", "PERFORM", K::toggle);
    remote.addParam("arp_mode", "Arp Mode", "PERFORM", K::choice);
    remote.addParam("arp_rate", "Arp Rate", "PERFORM", K::choice);
    remote.addParam(id(P_UNISON), "Unison", "PERFORM");
    remote.addParam(id(P_GLIDE), "Glide", "PERFORM");
    remote.setPresetHooks([this](int d) {
                              const int n = programCount();
                              if (n > 0)
                                  setCurrentProgram((juce::jlimit(0, n - 1, program) + d + n) % n);
                          },
                          [this] { return getProgramName(program); });
    remote.start();
}


/* ------------------------------------------------------------------------- user presets --- */
juce::File Prophet67Processor::presetFolder()
{
    /* PROBLEM 6 (until 1.0.8 PROPHET 67): the old folder's programs come along once, the old folder left as it was */
    auto now = swtd::folder::of("PROBLEM 6").getChildFile("Presets"), old = swtd::folder::of("PROPHET 67").getChildFile("Presets");
    if (!now.isDirectory() && old.isDirectory())
        old.copyDirectoryTo(now);
    return now;
}

void Prophet67Processor::loadUserPresets()
{
    userPresets.clear();
    userCategories.clear();
    /* WRITE's (every subfolder a category: Bass, Pads ...; Legacy, the old bank, last), then the P6 LIBRARY */
    juce::Array<juce::File> files;
    for (auto &e : swtd::presets::scan(presetFolder(), "*.p67", {"PROPHET 67"}))
        if (!e.file.isAChildOf(p6Folder()))
            files.add(e.file);
    auto p6 = p6Folder().findChildFiles(juce::File::findFiles, false, "*.p67");   /* "000 NAME.p67" */
    p6.sort();
    files.addArray(p6);
    for (auto &f : files)
        if (auto xml = juce::XmlDocument::parse(f)) {
            if (!xml->hasTagName("PROPHET67PRESET"))
                continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            for (int i = 0; i < NPARAM; i++)   /* (a parameter the file lacks: the INIT program's) */
                u.p[i] = (uint8_t)juce::jlimit(0, (int)PARAMS[i].max, xml->getIntAttribute("p" + juce::String(i), FACTORY[NPRESETS - 1].p[i]));
            u.hpVel = juce::jlimit(0, 127, xml->getIntAttribute("hp_vel", u.p[P_FVEL]));
            u.hpKt = juce::jlimit(0, 2, xml->getIntAttribute("hp_keytrk", u.p[P_KEYTRK]));
            u.fenvVel = juce::jlimit(0, 127, xml->getIntAttribute("fenv_vel", 0));
            u.o2Kb = xml->getIntAttribute("o2_keyb", 1) != 0;
            for (int k = 0; k < 5; k++)   /* (the arp is saved with a program: on, mode, rate ...) */
                u.arp[k] = xml->getIntAttribute(ARP_IDS[k], -1);
            u.p6 = f.getParentDirectory() == p6Folder() ? juce::jlimit(-1, 999, xml->getIntAttribute("p6_program", -1)) : -1;
            userPresets.push_back(u);
            userCategories.push_back(swtd::presets::categoryOf(f, presetFolder()));
        }
}

int Prophet67Processor::writePreset(const juce::String &name)
{
    auto clean = name.trim().toUpperCase().substring(0, NAME_LEN - 1);
    if (clean.isEmpty())
        return -1;
    juce::XmlElement xml("PROPHET67PRESET");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    for (int i = 0; i < NPARAM; i++)
        xml.setAttribute("p" + juce::String(i), (int)std::lround(apvts.getRawParameterValue(paramId(i))->load()));
    xml.setAttribute("hp_vel", (int)std::lround(apvts.getRawParameterValue("hp_vel")->load()));
    xml.setAttribute("hp_keytrk", (int)std::lround(apvts.getRawParameterValue("hp_keytrk")->load()));
    xml.setAttribute("fenv_vel", (int)std::lround(apvts.getRawParameterValue("fenv_vel")->load()));
    xml.setAttribute("o2_keyb", apvts.getRawParameterValue("o2_keyb")->load() > 0.5f ? 1 : 0);
    for (auto *id : ARP_IDS)
        xml.setAttribute(id, (int)std::lround(apvts.getRawParameterValue(id)->load()));
    auto folder = presetFolder();
    folder.createDirectory();
    auto file = folder.getChildFile(juce::File::createLegalFileName(clean) + ".p67");
    if (!xml.writeTo(file))
        return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean && userPresets[i].p6 < 0) {
            program = NFACTORY + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

const uint8_t *Prophet67Processor::programData(int index) const
{
    if (index >= 0 && index < NFACTORY)
        return factoryPatch(index).p;
    if (index >= NFACTORY && index < NFACTORY + (int)userPresets.size())
        return userPresets[(size_t)(index - NFACTORY)].p;
    return nullptr;
}

bool Prophet67Processor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Prophet67Processor::prepareToPlay(double sampleRate, int)
{
    rate = sampleRate;
    uiMidi.reset(sampleRate);
    engine.prepare(sampleRate);
    patched = false;
    hpVelSent = hpKtSent = fenvVelSent = -1;
    arpSent = false;
    split.reset();
    pedal = susSent = false;
    lastGain = -1.0f;
    std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
}

void Prophet67Processor::setCurrentProgram(int index)
{
    auto *d = programData(index);
    if (!d)
        return;
    program = index;
    for (int i = 0; i < NPARAM; i++)
        if (auto *p = apvts.getParameter(paramId(i)))
            p->setValueNotifyingHost(p->convertTo0to1((float)d[i]));
    int hv = d[P_FVEL], hk = d[P_KEYTRK];      /* the high-pass's: a program of your own keeps them, else as the low-pass's */
    if (index >= NFACTORY) {
        hv = userPresets[(size_t)(index - NFACTORY)].hpVel;
        hk = userPresets[(size_t)(index - NFACTORY)].hpKt;
    }
    if (auto *p = apvts.getParameter("hp_vel"))
        p->setValueNotifyingHost(p->convertTo0to1((float)hv));
    if (auto *p = apvts.getParameter("hp_keytrk"))
        p->setValueNotifyingHost(p->convertTo0to1((float)hk));
    if (auto *p = apvts.getParameter("fenv_vel"))
        p->setValueNotifyingHost(p->convertTo0to1(index >= NFACTORY ? (float)userPresets[(size_t)(index - NFACTORY)].fenvVel : 0.0f));
    if (auto *p = apvts.getParameter("o2_keyb"))   /* (a factory program: on; one of your own: as saved) */
        p->setValueNotifyingHost(index >= NFACTORY && !userPresets[(size_t)(index - NFACTORY)].o2Kb ? 0.0f : 1.0f);
    /* the arp as the program has it: a SIGNATURE arp sound turns it on, the other factory sounds off; a program of
     * your own as saved (an older file without: as it is) */
    auto setArp = [&](int k, int val) {
        if (auto *p = apvts.getParameter(ARP_IDS[k]))
            p->setValueNotifyingHost(p->convertTo0to1((float)val));
    };
    if (index < NFACTORY)
        setArp(0, index == 4 ? 1 : 0);
    else
        for (int k = 0; k < 5; k++)
            if (int a = userPresets[(size_t)(index - NFACTORY)].arp[k]; a >= 0)
                setArp(k, a);
}

const juce::String Prophet67Processor::getProgramName(int index)
{
    if (index >= 0 && index < NFACTORY)   /* (a name of 12 has no nought) */
        return juce::String(factoryPatch(index).name, (size_t)strnlen(factoryPatch(index).name, NAME_LEN));
    if (index >= NFACTORY && index < NFACTORY + (int)userPresets.size())
        return userPresets[(size_t)(index - NFACTORY)].name;
    return {};
}

void Prophet67Processor::readGlobals()
{
    auto v = [&](const char *id) { return apvts.getRawParameterValue(id)->load(); };
    g.arpOn = v("arp_on") > 0.5f;
    g.arpHold = v("arp_hold") > 0.5f;
    g.arpMode = (int)v("arp_mode");
    g.arpRate = (int)v("arp_rate");
    g.arpOct = (int)v("arp_oct");
    g.arpGate = (int)v("arp_gate");
    g.swing = (int)v("swing");
    sp.split = (int)v("split");
    sp.point = (int)v("split_point");
    sp.scaleL = (int)v("scale_l");
    sp.scaleR = (int)v("scale_r");
    sp.key = (int)v("key");
    sp.follow = (int)v("follow");
    sp.lowHold = v("low_hold") > 0.5f;
    sp.balance = (int)v("balance");
    g.volume = v("volume");
}

void Prophet67Processor::handleMidi(const juce::MidiMessage &m)
{
    /* a learned CC comes first (the fixed CCs below skip it); an MPE note's own CCs stay the note's */
    if (midiLearn.handle(m, *this, mpeOn && m.getChannel() >= 2))
        return;
    const int ch = m.getChannel();
    /* MPE switches itself on: the controller's MPE message (RPN 6 on channel 1), or notes held on two member
       channels (2..16) at once */
    if (ch >= 1 && ch <= 16) {
        if (m.isController()) {
            const int c = m.getControllerNumber(), v = m.getControllerValue();
            if (c == 101) mpeRpn[ch][0] = v;
            else if (c == 100) mpeRpn[ch][1] = v;
            else if (c == 6 && ch == 1 && mpeRpn[1][0] == 0 && mpeRpn[1][1] == 6) mpeOn = v > 0;
        } else if (ch >= 2 && m.isNoteOn()) {
            for (int c = 2; c <= 16; c++) if (c != ch && mpeHeld[c] > 0) mpeOn = true;
            mpeHeld[ch]++;
        } else if (ch >= 2 && m.isNoteOff() && mpeHeld[ch] > 0) mpeHeld[ch]--;
    }
    const bool own = mpeOn.load() && ch >= 2 && ch <= 16;   /* MPE lower zone: channels 2..16 are single notes */
    if (m.isNoteOn()) {
        if (own)
            chNote[ch] = m.getNoteNumber();
        engine.noteBend(m.getNoteNumber(), own ? chBend[ch] * 48.0f : 0.0f);
        split.noteDown(engine, m.getNoteNumber(), m.getFloatVelocity());
    }
    else if (m.isNoteOff())
        split.noteUp(engine, m.getNoteNumber());
    else if (m.isPitchWheel() && own) {
        chBend[ch] = (float)(m.getPitchWheelValue() - 8192) / 8192.0f;
        if (chNote[ch] >= 0)
            engine.noteBend(chNote[ch], chBend[ch] * 48.0f);
    }
    else if (m.isChannelPressure() && own) {
        if (chNote[ch] >= 0)
            engine.press(chNote[ch], (float)m.getChannelPressureValue() / 127.0f);
    }
    else if (m.isPitchWheel())
        engine.bend((float)(m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isChannelPressure())
        engine.pressAll((float)m.getChannelPressureValue() / 127.0f);
    else if (m.isAftertouch())
        engine.press(m.getNoteNumber(), (float)m.getAfterTouchValue() / 127.0f);
    else if (m.isSustainPedalOn() || m.isSustainPedalOff()) {
        pedal = m.isSustainPedalOn();
        sustainUpdate();
    }
    else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 1)
            engine.modWheel((float)v / 127.0f);
        else if (cc == 74)   /* brightness: around the CUTOFF knob, 64 the knob as it is (FL Studio sends Mod X as
                              * CC 74 with every note, 64 unless drawn; an MPE key's slide too), +-4.5 octaves */
            engine.cutoffMod(mpeOn.load() && m.getChannel() >= 2   /* (an MPE key's slide: as MPE SLIDE says) */
                                 ? (mpeSlide.map((float)juce::jlimit(0, 127, v) / 127.0f) - 0.5f) * 2.0f * 4.5f
                                 : (float)(juce::jlimit(0, 127, v) - 64) * (4.5f / 63.0f));
        else if (cc == 120 || cc == 123) {   /* ALL SOUND OFF: silent at once; ALL NOTES OFF: let go (their release) */
            if (cc == 120) {
                engine.panic();
                std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
            }
            else {
                engine.allOff();
                std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
            }
            split.forget(true);
        } else if (cc == 121) {          /* RESET ALL CONTROLLERS: the wheels, the pedal, the pressure, CC 74 */
            engine.bend(0.0f);
            engine.modWheel(0.0f);
            pedal = false;                 /* (HOLD, if on, still holds) */
            sustainUpdate();
            engine.pressAll(0.0f);
            engine.cutoffMod(0.0f);
        }
    } else if (m.isAllNotesOff() || m.isAllSoundOff())
        engine.allOff();
        std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
}

/* the sustain: the pedal (CC 64), or HOLD while the arp is off (with the arp on, HOLD is the arp's own) */
void Prophet67Processor::sustainUpdate()
{
    bool want = pedal || (g.arpHold && !g.arpOn);
    if (want != susSent) {
        engine.sustain(want);
        susSent = want;
    }
}

/* ------------------------------------------------------------------------------ the block --- */
void Prophet67Processor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    if (auto *vcmp = apvts.getRawParameterValue("vcm")) engine.vcm(vcmp->load() / 100.0f);   /* (VCM) */
    const int n = buffer.getNumSamples();
    float *L = buffer.getWritePointer(0), *R = buffer.getWritePointer(buffer.getNumChannels() > 1 ? 1 : 0);

    /* the sound: the parameters, when they change */
    {
        uint8_t p[NPARAM];
        bool change = !patched;
        for (int i = 0; i < NPARAM; i++) {
            float v = apvts.getRawParameterValue(paramId(i))->load();
            int iv = (int)(v + 0.5f);
            p[i] = (uint8_t)juce::jlimit(0, (int)PARAMS[i].max, iv);
            change |= p[i] != sent[i];
        }
        dlSynced.store(p[P_DL_SYNC] != 0);
        int hv = (int)(apvts.getRawParameterValue("hp_vel")->load() + 0.5f), hk = (int)(apvts.getRawParameterValue("hp_keytrk")->load() + 0.5f),
            fv = (int)(apvts.getRawParameterValue("fenv_vel")->load() + 0.5f);
        int kb = apvts.getRawParameterValue("o2_keyb")->load() > 0.5f ? 1 : 0;
        if (kb != o2KbSent) {
            engine.o2Keyb(kb != 0);
            o2KbSent = kb;
        }
        if (hv != hpVelSent || hk != hpKtSent || fv != fenvVelSent) {
            engine.hpExtra(hv, hk, fv);
            hpVelSent = hv;
            hpKtSent = hk;
            fenvVelSent = fv;
            change = true;
        }
        rampSteps = rampStep = 0;
        if (change) {
            /* a big host block (over 256 samples): a knob's move is spread over it in steps of 256, as small blocks
             * would have it - one jump per block of 2048 clicked in the delay's time and the reverb's tail */
            int steps = (n + RAMP_N - 1) / RAMP_N;
            if (patched && steps > 1) {
                std::memcpy(rampFrom, sent, sizeof rampFrom);
                std::memcpy(rampTo, p, sizeof rampTo);
                rampSteps = steps;
                rampStep = 1;
                for (int i = 0; i < NPARAM; i++)
                    if (PARAMS[i].kind != PK_CHOICE)   /* (a switch goes at once) */
                        p[i] = rampAt(i, 1);
            }
            engine.patch(p);
            std::memcpy(sent, rampSteps ? rampTo : p, sizeof sent);
            patched = true;
        }
    }
    readGlobals();
    if (!arpSent || g.arpOn != gSent.arpOn || g.arpMode != gSent.arpMode || g.arpRate != gSent.arpRate
        || g.arpOct != gSent.arpOct || g.arpGate != gSent.arpGate) {
        if (g.arpOn != gSent.arpOn || !arpSent) {   /* the arp on or off: what sounds lets go */
            engine.allOff();
            std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
            split.forget(false);
        }
        engine.arp(g.arpOn, g.arpMode, g.arpRate, g.arpOct, (float)g.arpGate * 0.01f);
    }
    if (!arpSent || g.arpHold != gSent.arpHold)
        engine.arpHold(g.arpHold);
    sustainUpdate();                       /* HOLD without the arp: the notes held, as by the pedal */
    split.set(engine, sp);                 /* (LOW HOLD off: what only it held goes) */
    arpSent = true;
    gSent = g;

    /* the host's tempo and position */
    float bpm = 120.0f;
    if (auto *ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm())
                bpm = (float)*b;
            bool playing = pos->getIsPlaying();
            if (playing)
                if (auto ppq = pos->getPpqPosition())
                    engine.clockPos(*ppq);
            if (hostWasPlaying && !playing)
                engine.arpStop();          /* stop in the DAW: the held arp stops too */
            hostWasPlaying = playing;
        }
    }
    engine.tempo(bpm, (float)g.swing * 0.01f);
    hostBpm.store(bpm, std::memory_order_relaxed);

    uiMidi.removeNextBlockOfMessages(midi, n);

    /* MIDI on time: the block rendered up to each event */
    int done = 0;
    auto renderTo = [&](int at) {          /* (with a knob's move spread: the next step at each 256) */
        while (done < at) {
            int next = at;
            if (rampSteps && rampStep < rampSteps)
                next = juce::jmin(at, rampStep * RAMP_N);
            engine.render(L + done, R + done, next - done);
            done = next;
            if (rampSteps && rampStep < rampSteps && done == rampStep * RAMP_N) {
                rampStep++;
                uint8_t q[NPARAM];
                for (int i = 0; i < NPARAM; i++)
                    q[i] = PARAMS[i].kind != PK_CHOICE ? rampAt(i, rampStep) : rampTo[i];
                engine.patch(q);
            }
        }
    };
    for (const auto meta : midi) {
        renderTo(juce::jlimit(0, n, meta.samplePosition));
        handleMidi(meta.getMessage());
    }
    renderTo(n);
    for (int v = 0; v < 7; v++)
        voiceLevel[v].store(engine.voiceEnv(v), std::memory_order_relaxed);
    arpSteps.store(engine.arpSteps(), std::memory_order_relaxed);
    float gain = g.volume * g.volume * 2.0f;   /* (0.7: about 0 dB) */
    if (lastGain < 0.0f)
        lastGain = gain;
    /* VOLUME moves in a ramp over the block, never a step */
    buffer.applyGainRamp(0, 0, n, lastGain, gain);
    if (buffer.getNumChannels() > 1)
        buffer.applyGainRamp(1, 0, n, lastGain, gain);
    lastGain = gain;
    for (int c = 2; c < buffer.getNumChannels(); c++)
        buffer.clear(c, 0, n);
}

/* ------------------------------------------------------------------------------ state --- */
void Prophet67Processor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    mpeSlide.save(state);
    state.setProperty("program", program, nullptr);
    state.setProperty("programName", getProgramName(program), nullptr);   /* (found by name if the list changed) */
    state.setProperty("uiScale", (double)uiScale.load(), nullptr);
    state.setProperty("mpe", mpeOn.load(), nullptr);
    state.setProperty("uiPage", uiPage.load(), nullptr);
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void Prophet67Processor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType())) {
        auto state = juce::ValueTree::fromXml(*xml);
        program = (int)state.getProperty("program", 0);
        if (state.hasProperty("programName")) {   /* (a preset added or removed keeps the right one) */
            const auto want = state.getProperty("programName").toString();
            if (getProgramName(program) != want)
                for (int i = 0; i < programCount(); i++)
                    if (getProgramName(i) == want) {
                        program = i;
                        break;
                    }
        }
        state.removeProperty("programName", nullptr);
        program = juce::jlimit(0, juce::jmax(0, programCount() - 1), program);   /* (never past the list: COMPARE reads it) */
        uiScale = (float)(double)state.getProperty("uiScale", 0.82);
        uiPage = (int)state.getProperty("uiPage", 0);
        mpeOn = (bool)state.getProperty("mpe", false);
        mpeSlide.load(state);
        midiLearn.load(state, *this);
        apvts.replaceState(state);
    }
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<swtdkeep::Face> r0;
    juce::SharedResourcePointer<p67::UiResources> r1;
    juce::SharedResourcePointer<Prophet67Editor::Rendered> r2;
};

} // namespace

juce::AudioProcessorEditor *Prophet67Processor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new Prophet67Editor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Prophet67Processor(); }
