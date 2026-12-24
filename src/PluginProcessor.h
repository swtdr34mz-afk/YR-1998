/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* JP8888 as a plugin (VST3; AU on the Mac; LV2 on Linux) and a standalone app: the engine (dsp/jp.h), its
 * parameters for the host (automation, MIDI learn through the host, saved with the project), the factory patches as
 * the host's programs, MIDI in, the host's tempo, the user's own patches, COMPARE. */
#pragma once
#include <memory>
#include "../common/SwtdSlide.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "jp.h"
#include "SwtdMidiLearn.h"
#include "presets.h"
#include "SwtdRemote.h"

class JpProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    swtd::MidiLearn midiLearn;                   /* the plugin's own MIDI learn (saved with the project) */
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    JpProcessor();
    ~JpProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "YR-1998"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    /* the host sees the factory patches only: its program list keeps its length when the user writes a patch
       (a longer list than the host knows made it pull the patch back to the last factory one) */
    int getNumPrograms() override { return JP_NPRESETS; }
    int getCurrentProgram() override { return program < JP_NPRESETS ? program : hostProgram; }
    void setCurrentProgram(int index) override;
    /* all patches, the user's too (the panel's list) */
    int numPatches() const { return JP_NPRESETS + (int)userPresets.size(); }
    int currentPatch() const { return program; }
    juce::String patchName(int index) { return getProgramName(index); }
    void loadPatch(int index);
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the user's own patches: files in Documents/JP8888/Patches, after the factory ones */
    struct UserPreset { juce::String name; std::vector<float> v; };
    std::vector<UserPreset> userPresets;
    std::vector<juce::String> userCategories;   /* the subfolder each one is in ("" = none) */
    static juce::File presetFolder();
    void loadUserPresets();
    void keepLegacyBank();
    int savePreset(const juce::String &name);
    void programValues(int index, std::vector<float> &v);
    /* COMPARE: the program as it was stored, against the one being edited */
    bool comparing = false;
    void toggleCompare();
    bool edited() const;

    juce::AudioProcessorValueTreeState apvts;
    static juce::String paramId(int i) { return jp_param_info(i)->id; }
    juce::RangedAudioParameter *param(int i) const { return params[(size_t)i]; }
    float value(int i) const { auto *p = params[(size_t)i]; return p->convertFrom0to1(p->getValue()); }
    void setValue(int i, float v);

    std::atomic<int> panicRequest{0};
    /* the phone remote (swtd-remote/): the main controls from a phone on the Wi-Fi */
    swtd::remote::Remote remote{"YR-1998", juce::Colour(0xff3e7bd6), this};
    void setupRemote();
    std::atomic<bool> mpeOn{false};            /* MPE: each note its own bend, pressure and slide (saved with the project) */
    swtd::MpeSlide mpeSlide;                     /* MPE slide: UP ONLY / AROUND KNOB / OFF, its depth (saved with the project) */
    int mpeHeld[17] = {}, mpeRpn[17][2] = {};   /* (MPE detection) */
    std::atomic<float> uiScale{0.5f};          /* the window's size, saved with the project (and as the next one's) */
    std::atomic<int> uiPalette{0};             /* the fader page instead of the panel */
    static float lastScale();
    static int lastPalette();
    static void rememberUi(float s, int palette);

    /* the editor's own playing (its keys, its wheels): queued, played in the next block */
    void uiNote(int note, float vel);           /* vel 0: off */
    void uiWheel(float v);
    void uiBend(float v);
    std::atomic<float> wheelShown{0.0f}, bendShown{0.0f}, pressShown{0.0f};

    /* for the panel (written each block) */
    std::atomic<float> meter{0.0f};
    static constexpr int SCOPE = 4096;
    float scope[SCOPE] = {};                 /* the last samples out (the studio view's screen; a torn read only shows) */
    std::atomic<int> scopeAt{0};
    std::atomic<int> voices{0}, overload{0}, arpStep{-1};
    std::atomic<float> lfoShown[2];
    std::atomic<int> midiActivity{0};
    std::atomic<bool> keyDown[128];
    double hostBpm = 0;

private:
    jp_t *engine = nullptr;
    std::vector<juce::RangedAudioParameter *> params;
    std::vector<std::atomic<float> *> raw;
    float sent[JP_NPARAM];
    std::vector<float> scratch, stored, edits;
    int program = 1, hostProgram = 1;
    juce::CriticalSection stateLock;
    juce::SpinLock uiLock;
    struct UiEvent { int type, a; float v; };
    std::vector<UiEvent> uiEvents;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleMidi(const juce::MidiMessage &m);
    void sendParams(bool all);
    void snapshotStored();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JpProcessor)
};
