/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROPHET 67) */
/* PROPHET 67 as a plugin (VST3, AU) and a standalone app: the FM-1 firmware's engine (P67Engine.h), its parameters for
 * the host (automation, saved with the project), its 16 presets as the host's programs, MIDI in (notes, velocity,
 * channel and poly pressure, pitch bend, mod wheel, sustain, CC 74), the host's tempo and position for the arp and
 * the synced LFOs and delay, and the firmware's LOW SPLIT on the MIDI notes. */
#pragma once
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include "../common/SwtdSlide.h"
#include <atomic>
#include "P67Engine.h"
#include "SwtdMidiLearn.h"
#include "KeySplit.h"
#include "vst_presets.h"
#include "SwtdRemote.h"
#include "SwtdHw.h"

class Prophet67Processor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MpeSlide mpeSlide;                     /* MPE slide: UP ONLY / AROUND KNOB / OFF, its depth (saved with the project) */
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    swtd::MidiLearn midiLearn;                   /* the plugin's own MIDI learn (saved with the project) */
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    Prophet67Processor();
    ~Prophet67Processor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PROBLEM 6"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    /* the programs: the 16 factory programs (the FM-1's and the MPC's), the VST's own 50, then the user's own */
    static constexpr int NFACTORY = 5;                       /* INIT PATCH + the SIGNATURE sounds */
    static constexpr int NLEGACY = NPRESETS + NVST_PRESETS;  /* the old bank: Presets/Legacy for earlier players */
    static const patch_t &factoryPatch(int i);
    static const patch_t &legacyPatch(int k);
    void keepLegacyBank();
    /* A VST3 host (Cubase, FL Studio) sizes its program parameter when the plugin opens: a patch saved later lay
     * past that size, so the host answered the save with another patch. The VST3 host is told a fixed number
     * of slots instead; the slots past the real patches are empty. */
    static constexpr int HOST_PROGRAMS = 1024;
    int getNumPrograms() override { return wrapperType == wrapperType_VST3 ? juce::jmax(HOST_PROGRAMS, programCount()) : programCount(); }
    int programCount() const { return NFACTORY + (int)userPresets.size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    juce::MidiKeyboardState keyboardState;   /* the editor's keyboard */
    juce::MidiMessageCollector uiMidi;        /* the editor's wheels */
    std::atomic<float> voiceLevel[8] = {};    /* each voice's amp envelope, for the editor's LEDs */
    std::atomic<uint32_t> arpSteps{0};      /* for the editor: the arp's steps, the host's tempo */
    std::atomic<float> hostBpm{120.0f};
    std::atomic<float> uiScale{0.82f};        /* the editor's size, kept with the project */
    std::atomic<int> uiPage{0};
    std::atomic<bool> dlSynced{false};
    std::atomic<bool> mpeOn{false};          /* MPE: channels 2..16 each carry one note's bend and pressure */
    int mpeHeld[17] = {}, mpeRpn[17][2] = {};   /* (MPE detection) */

    /* the user's own programs (WRITE): files in Documents/PROBLEM 6/Presets, after the 16 factory programs */
    struct UserPreset {
        juce::String name;
        uint8_t p[NPARAM];
        int hpVel = 0, hpKt = 0, fenvVel = 0;
        bool o2Kb = true;
        int arp[5] = {-1, -1, -1, -1, -1};   /* ARPEGGIATOR (on, mode, rate, octaves, gate) as saved; -1: an older file without */
        int p6 = -1;                      /* LOAD P6 SYSEX's: the Prophet-6's program number (else -1, WRITE's) */
    };
    std::vector<UserPreset> userPresets;
    std::vector<juce::String> userCategories;   /* the subfolder each one is in ("" = none) */
    static constexpr const char *ARP_IDS[5] = {"arp_on", "arp_mode", "arp_rate", "arp_oct", "arp_gate"};
    static juce::File presetFolder();
    void loadUserPresets();
    /* the folder read again (after an import): the sound playing keeps its number */
    void rescanUser()
    {
        auto cur = getProgramName(program);
        loadUserPresets();
        if (getProgramName(program) != cur)
            for (int i = programCount(); --i >= 0;)
                if (getProgramName(i) == cur) {
                    program = i;
                    break;
                }
        updateHostDisplay(ChangeDetails().withProgramChanged(true));
    }
    int writePreset(const juce::String &name);   /* the sound as it is now, kept under this name: its program number */
    static juce::File p6Folder() { return presetFolder().getChildFile("P6 LIBRARY"); }
    const uint8_t *programData(int index) const;   /* DELAY SYNC on: TIME shows notes (for the host's and the editor's text) */
    juce::AudioProcessorValueTreeState apvts;
    static juce::String valueText(int i, int v);   /* a knob's value as the panel shows it */
    static juce::String paramId(int i) { return "p" + juce::String(i); }
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout(std::atomic<bool> *dlSynced);

private:
    P67Engine engine;
    uint8_t sent[NPARAM] = {};
    uint8_t rampFrom[NPARAM] = {}, rampTo[NPARAM] = {};   /* a big host block: the knobs' moves spread over it */
    int rampSteps = 0, rampStep = 0;
    static constexpr int RAMP_N = 256;
    uint8_t rampAt(int i, int step) const
    {
        return (uint8_t)(rampFrom[i] + ((int)rampTo[i] - (int)rampFrom[i]) * step / rampSteps);
    }
    bool patched = false;
    int hpVelSent = -1, hpKtSent = -1, fenvVelSent = -1, o2KbSent = -1;
    int program = 0;
    double rate = 44100.0;
    float lastGain = -1.0f;              /* VOLUME as the last block ended (its ramp) */

    /* the plugin's own settings, read each block */
    struct Globals {
        bool arpOn = false, arpHold = false;
        int arpMode = 0, arpRate = 2, arpOct = 1, arpGate = 50, swing = 0;
        float volume = 0.7f;
    } g, gSent;
    p67split::Settings sp;               /* LOW SPLIT's, read each block */
    bool arpSent = false;
    bool hostWasPlaying = false;       /* (its stop ends a held arp) */
    void readGlobals();
    int chNote[17] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
    float chBend[17] = {};
    bool pedal = false, susSent = false;  /* the sustain pedal; the sustain the engine has */
    void sustainUpdate();

    p67split::KeySplit split;            /* the LOW SPLIT on MIDI notes (KeySplit.h) */
    void handleMidi(const juce::MidiMessage &m);

public:
    /* the phone remote (swtd-remote/): the main controls from a phone on the Wi-Fi */
    swtd::remote::Remote remote{"PROBLEM 6", juce::Colour(0xffe8382f), this};
    /* the hardware link (swtd-hw/): a real Prophet-6's sounds into a library and back, FOLLOW turns its knobs */
    swtd::hw::Session hw{"PROBLEM 6"};

private:
    void setupRemote();
    void setupHardware();
    std::vector<uint8_t> hwCache;        /* (FOLLOW asks often: the last answer, for the sound it was for) */
    std::vector<uint8_t> hwCacheFor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Prophet67Processor)
};
