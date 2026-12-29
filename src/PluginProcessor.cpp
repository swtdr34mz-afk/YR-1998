/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
#include "PluginProcessor.h"
#include "SwtdPresets.h"
#include "PluginEditor.h"
#include "SwtdWelcome.h"
#include <cmath>
#include "SwtdFolder.h"

/* ------------------------------------------------------------------------------- parameters --- */
juce::String jpValueText(int i, float v)
{
    char t[48];
    jp_value_text(i, v, t, (int)sizeof t);
    return juce::String(t);
}

/* (settings of the instrument, not of the sound: a new program keeps them) */
static bool instrumentParam(int i) { return i >= P_INSTRUMENT; }

juce::AudioProcessorValueTreeState::ParameterLayout JpProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    std::vector<float> def((size_t)JP_NPARAM);
    jp_preset_values(0, def.data());          /* (a new instance opens with the INIT PATCH) */
    for (int i = 0; i < JP_NPARAM; i++) {
        const jp_param_t *d = jp_param_info(i);
        juce::ParameterID id{ d->id, 1 };
        float dv = instrumentParam(i) ? d->def : def[(size_t)i];
        if (d->kind == PK_CHOICE || d->kind == PK_SWITCH) {
            juce::StringArray ch;
            for (int k = 0; k < d->count; k++) ch.add(d->choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, ch, (int)std::lround(dv)));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                id, d->name, juce::NormalisableRange<float>(0.0f, 1.0f), dv,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return jpValueText(i, v); })));
        }
    }
    return layout;
}

JpProcessor::JpProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "JP8888", createLayout())
{
    for (int i = 0; i < JP_NPARAM; i++) {
        params.push_back(apvts.getParameter(paramId(i)));
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
        sent[i] = -1.0f;
    }
    for (auto &l : lfoShown) l.store(0);
    for (auto &k : keyDown) k.store(false);
    engine = jp_new(44100.0f);
    program = 0;
    uiScale.store(lastScale());
    uiPalette.store(lastPalette());
    keepLegacyBank();
    loadUserPresets();
    snapshotStored();
    setupRemote();
}

/* the phone remote: the oscillators' controls, the filter, both envelopes, the effects, the arpeggio, ALL OFF and the
 * patches (< >) */
void JpProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    for (auto [id, label] : {std::pair{"o1_ctrl1", "Osc 1 Ctrl 1"}, {"o1_ctrl2", "Osc 1 Ctrl 2"}, {"o2_ctrl1", "Osc 2 Ctrl 1"},
                             {"o2_ctrl2", "Osc 2 Ctrl 2"}, {"balance", "Balance"}, {"xmod", "X-Mod"}})
        remote.addParam(id, label, "OSCILLATORS");
    for (auto [id, label] : {std::pair{"f_cutoff", "Cutoff"}, {"f_reso", "Resonance"}, {"f_env", "Env Amount"}, {"f_key", "Keytrack"},
                             {"f_lfo1", "LFO 1"}})
        remote.addParam(id, label, "FILTER");
    remote.addParam("vcm", "VCM", "FILTER");
    for (auto [id, label] : {std::pair{"f_env_a", "F Attack"}, {"f_env_d", "F Decay"}, {"f_env_s", "F Sustain"}, {"f_env_r", "F Release"},
                             {"a_env_a", "A Attack"}, {"a_env_d", "A Decay"}, {"a_env_s", "A Sustain"}, {"a_env_r", "A Release"}})
        remote.addParam(id, label, "ENVELOPES");
    for (auto [id, label] : {std::pair{"mfx_level", "Multi-FX"}, {"dly_level", "Delay"}, {"dly_fb", "Feedback"}, {"volume", "Volume"}})
        remote.addParam(id, label, "FX", K::fader);
    remote.addParam("arp_on", "Arp", "PERFORM", K::toggle);
    remote.addParam("arp_tempo", "Arp Tempo", "PERFORM");
    remote.addParam("porta_time", "Glide", "PERFORM");
    remote.addParam("uni_detune", "Detune", "PERFORM");
    remote.addParam("l1_rate", "LFO 1 Rate", "PERFORM");
    remote.addAction("alloff", "All Off", "PERFORM", [this] { panicRequest = 1; }, K::pad);
    remote.setPresetHooks([this](int d) {
                              const int n = numPatches();
                              if (n > 0)
                                  loadPatch((juce::jlimit(0, n - 1, program) + d + n) % n);
                          },
                          [this] { return getProgramName(program); });
    remote.start();
}


/* the user's folder: Documents/YR-1998 (until 0.3 Documents/ACHTACHT, until 0.1 Documents/JP8888 - the newest old one
 * comes along once, the old folders are left as they were) */
static juce::File userFolder()
{
    auto now = swtd::folder::of("YR-1998");
    if (!now.isDirectory())
        for (auto* name : { "ACHTACHT", "JP8888" })
            if (auto old = swtd::folder::of(name); old.isDirectory()) { old.copyDirectoryTo(now); break; }
    return now;
}

static juce::File settingsFile()
{
    return userFolder().getChildFile("settings.xml");
}
float JpProcessor::lastScale()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile())) if (xml->getDoubleAttribute("uiScale", 0.0) > 0.0) return (float)juce::jlimit(0.25, 1.2, xml->getDoubleAttribute("uiScale"));
    return 0.0f;   /* (0: never set - the editor then takes 70 % of the screen at most) */
}
int JpProcessor::lastPalette()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile())) return juce::jlimit(0, 1, xml->getIntAttribute("uiPalette", 0));
    return 0;
}
void JpProcessor::rememberUi(float s, int palette)
{
    juce::XmlElement xml("JP8888SETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    if (s > 0.0f) xml.setAttribute("uiScale", (double)juce::jlimit(0.25f, 1.2f, s));
    xml.setAttribute("uiPalette", palette);
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

JpProcessor::~JpProcessor() { jp_free(engine); }

bool JpProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void JpProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock sl(stateLock);
    scratch.assign((size_t)juce::jmax(samplesPerBlock, 4096), 0.0f);
    jp_set_rate(engine, (float)sampleRate);
    for (int i = 0; i < JP_NPARAM; i++) sent[i] = -1.0f;
    sendParams(true);
    std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
}

void JpProcessor::sendParams(bool all)
{
    for (int i = 0; i < JP_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[i]) { jp_param(engine, i, v); sent[i] = v; }
    }
}

void JpProcessor::setValue(int i, float v)
{
    auto *p = params[(size_t)i];
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(0.0f, jp_param_max(i), v)));
}

void JpProcessor::uiNote(int note, float vel)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiEvents.size() < 128) uiEvents.push_back({ 0, note, vel });
}
void JpProcessor::uiWheel(float v)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiEvents.size() < 128) uiEvents.push_back({ 1, 0, v });
}
void JpProcessor::uiBend(float v)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiEvents.size() < 128) uiEvents.push_back({ 2, 0, v });
}

/* ------------------------------------------------------------------------------------ MIDI --- */
void JpProcessor::handleMidi(const juce::MidiMessage &m)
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
    jp_mpe(engine, mpeOn.load() ? 1 : 0);
    if (m.isNoteOn()) { jp_note_on_ch(engine, m.getNoteNumber(), m.getFloatVelocity(), ch); keyDown[m.getNoteNumber() & 127].store(true); midiActivity.store(1); }
    else if (m.isNoteOff()) { jp_note_off(engine, m.getNoteNumber()); keyDown[m.getNoteNumber() & 127].store(false); }
    else if (m.isPitchWheel()) { float b = (float)(m.getPitchWheelValue() - 8192) / 8192.0f; jp_bend_ch(engine, b, ch); bendShown.store(b); }
    else if (m.isChannelPressure()) { float p = (float)m.getChannelPressureValue() / 127.0f; jp_pressure_ch(engine, p, ch); pressShown.store(p); }
    else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 1) { jp_modwheel(engine, (float)v / 127.0f); wheelShown.store((float)v / 127.0f); }
        else if (cc == 64) jp_sustain(engine, v >= 64);
        else if (cc == 74 && mpeOn.load() && ch >= 2) jp_slide(engine, ch, mpeSlide.map((float)v / 127.0f));   /* (MPE slide: that note's) */
        else if (cc == 74) jp_brightness(engine, (float)v / 127.0f);   /* (moves the cutoff around its knob: never holds it) */
        else if (cc == 121) jp_sustain(engine, 0);   /* (all controllers back: the pedal is up) */
        else if (cc == 120) { jp_all_off(engine); for (auto &k : keyDown) k.store(false); }
        else if (cc == 123) { jp_notes_off(engine); for (auto &k : keyDown) k.store(false); }
    } else if (m.isAllNotesOff()) jp_notes_off(engine);
}

void JpProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::ScopedTryLock sl(stateLock);
    int n = buffer.getNumSamples();
    if (!sl.isLocked()) { buffer.clear(); return; }
    sendParams(false);
    if (panicRequest.exchange(0)) { jp_all_off(engine); for (auto &k : keyDown) k.store(false); }
    /* the host's tempo and place (the arpeggio, the synced LFO and delay) */
    double bpm = 0, ppq = 0; bool playing = false;
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    hostBpm = bpm;
    jp_transport(engine, bpm, ppq, playing ? 1 : 0);
    {
        const juce::SpinLock::ScopedTryLockType ul(uiLock);
        if (ul.isLocked()) {
            for (auto &e : uiEvents) {
                if (e.type == 0) {
                    if (e.v > 0) { jp_note_on(engine, e.a, e.v); keyDown[e.a & 127].store(true); }
                    else { jp_note_off(engine, e.a); keyDown[e.a & 127].store(false); }
                } else if (e.type == 1) { jp_modwheel(engine, e.v); wheelShown.store(e.v); }
                else { jp_bend(engine, e.v); bendShown.store(e.v); }
            }
            uiEvents.clear();
        }
    }
    float *l = buffer.getWritePointer(0);
    float *r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    if (!r) { if (scratch.size() < (size_t)n) scratch.resize((size_t)n); r = scratch.data(); }
    int pos = 0;
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { jp_render(engine, l + pos, r + pos, at - pos); pos = at; }
        handleMidi(meta.getMessage());
    }
    if (pos < n) jp_render(engine, l + pos, r + pos, n - pos);
    if (buffer.getNumChannels() == 1) for (int i = 0; i < n; i++) l[i] = 0.5f * (l[i] + r[i]);
    for (int c = 2; c < buffer.getNumChannels(); c++) buffer.clear(c, 0, n);
    meter.store(jp_level(engine));
    {
        int at = scopeAt.load(std::memory_order_relaxed);
        for (int i = 0; i < n; i++) { scope[at] = r != nullptr && r != l ? 0.5f * (l[i] + r[i]) : l[i]; at = (at + 1) % SCOPE; }
        scopeAt.store(at, std::memory_order_release);
    }
    voices.store(jp_active(engine));
    overload.store(jp_overload(engine));
    arpStep.store(jp_arp_step(engine));
    for (int k = 0; k < 2; k++) lfoShown[k].store(jp_lfo_now(engine, k));
}

/* -------------------------------------------------------------------------------- programs --- */
void JpProcessor::programValues(int index, std::vector<float> &v)
{
    v.resize((size_t)JP_NPARAM);
    if (index < JP_NPRESETS) jp_preset_values(index, v.data());
    else if (index - JP_NPRESETS < (int)userPresets.size()) v = userPresets[(size_t)(index - JP_NPRESETS)].v;
    else jp_preset_values(0, v.data());
}

void JpProcessor::setCurrentProgram(int index)
{
    /* from the host: the program it already shows is no change (it echoes its own value back, after a state too) */
    if (index < 0 || index >= JP_NPRESETS || index == getCurrentProgram()) return;
    loadPatch(index);
}

void JpProcessor::loadPatch(int index)
{
    if (index < 0 || index >= numPatches()) return;
    program = index;
    if (index < JP_NPRESETS) hostProgram = index;
    comparing = false;
    std::vector<float> v;
    programValues(index, v);
    for (int i = 0; i < JP_NPARAM; i++) {
        if (instrumentParam(i)) continue;
        auto *p = params[(size_t)i];
        p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
    }
    snapshotStored();
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

void JpProcessor::snapshotStored()
{
    stored.resize((size_t)JP_NPARAM);
    for (int i = 0; i < JP_NPARAM; i++) stored[(size_t)i] = value(i);
}

bool JpProcessor::edited() const
{
    if (stored.size() != (size_t)JP_NPARAM) return false;
    for (int i = 0; i < P_INSTRUMENT; i++) if (std::abs(value(i) - stored[(size_t)i]) > 1e-4f) return true;
    return false;
}

void JpProcessor::toggleCompare()
{
    if (!comparing) {
        edits.resize((size_t)JP_NPARAM);
        for (int i = 0; i < JP_NPARAM; i++) edits[(size_t)i] = value(i);
        for (int i = 0; i < P_INSTRUMENT; i++) setValue(i, stored[(size_t)i]);
        comparing = true;
    } else {
        for (int i = 0; i < P_INSTRUMENT; i++) setValue(i, edits[(size_t)i]);
        comparing = false;
    }
}

const juce::String JpProcessor::getProgramName(int index)
{
    if (index >= 0 && index < JP_NPRESETS) return JP_PRESETS[index].name;
    if (index >= JP_NPRESETS && index < numPatches()) return userPresets[(size_t)(index - JP_NPRESETS)].name;
    return {};
}

juce::File JpProcessor::presetFolder()
{
    return userFolder().getChildFile("Patches");
}

/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had YR-1998 before keeps the old bank,
 * written once as their own patches into Presets/Legacy (new players start without it). Their own patches are never
 * touched. */
void JpProcessor::keepLegacyBank()
{
    bool usedBefore = settingsFile().existsAsFile() || swtd::folder::of("YR-1998").isDirectory()
                      || swtd::folder::of("ACHTACHT").isDirectory() || swtd::folder::of("JP8888").isDirectory();
    if (!welcome::firstRun("YR-1998", usedBefore))
        return;
    auto folder = presetFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    std::vector<float> v((size_t)JP_NPARAM);
    for (int k = 0; k < JP_NLEGACY; k++) {
        jp_legacy_values(k, v.data());
        juce::XmlElement xml("JP8888PATCH");
        xml.setAttribute("name", juce::String(JP_LEGACY[k].name));
        xml.setAttribute("version", JP_LAWS);
        for (int i = 0; i < P_INSTRUMENT; i++) xml.setAttribute(jp_param_info(i)->id, (double)v[(size_t)i]);
        auto f = folder.getChildFile(juce::String(k + 1).paddedLeft('0', 3) + " " + juce::File::createLegalFileName(JP_LEGACY[k].name) + ".jp8888");
        if (!f.existsAsFile())
            xml.writeTo(f);
    }
}

void JpProcessor::loadUserPresets()
{
    userPresets.clear();
    userCategories.clear();
    /* every subfolder is a category (Bass, Pads ...); loose files first, the old bank (Legacy) last */
    auto files = swtd::presets::files(presetFolder(), "*.jp8888");
    std::vector<float> def((size_t)JP_NPARAM);
    jp_preset_values(0, def.data());
    for (auto &f : files)
        if (auto xml = juce::XmlDocument::parse(f)) {
            if (!xml->hasTagName("JP8888PATCH")) continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize((size_t)JP_NPARAM);
            /* (by the parameters' ids: a later version's new parameters take INIT's values) */
            for (int i = 0; i < JP_NPARAM; i++)
                u.v[(size_t)i] = juce::jlimit(0.0f, jp_param_max(i), (float)xml->getDoubleAttribute(jp_param_info(i)->id, def[(size_t)i]));
            if (xml->getIntAttribute("version", 1) < JP_LAWS) jp_upgrade_values(u.v.data());   /* (saved up to 1.4) */
            userPresets.push_back(std::move(u));
            userCategories.push_back(swtd::presets::categoryOf(f, presetFolder()));
        }
}

int JpProcessor::savePreset(const juce::String &name)
{
    auto clean = name.trim().substring(0, 16);
    if (clean.isEmpty()) return -1;
    juce::XmlElement xml("JP8888PATCH");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", JP_LAWS);
    for (int i = 0; i < P_INSTRUMENT; i++) xml.setAttribute(jp_param_info(i)->id, (double)value(i));
    auto folder = presetFolder();
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".jp8888"))) return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = JP_NPRESETS + (int)i;
            comparing = false;
            snapshotStored();
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ----------------------------------------------------------------------------------- state --- */
void JpProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto state = apvts.copyState();
    mpeSlide.save(state);
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("laws", JP_LAWS);
    xml->setAttribute("program", program);
    xml->setAttribute("hostProgram", hostProgram);
    xml->setAttribute("patchName", patchName(program));
    if (uiScale.load() > 0.0f) xml->setAttribute("uiScale", (double)uiScale.load());
    xml->setAttribute("mpe", mpeOn.load());
    xml->setAttribute("uiPalette", uiPalette.load());
    copyXmlToBinary(*xml, dest);
}

/* a project saved up to 1.4: its knobs turned to where they do now what they did then */
static void upgradeState(juce::ValueTree &state)
{
    std::vector<float> v((size_t)JP_NPARAM);
    jp_preset_values(0, v.data());
    for (int i = 0; i < JP_NPARAM; i++) {
        auto c = state.getChildWithProperty("id", juce::String(jp_param_info(i)->id));
        if (c.isValid()) v[(size_t)i] = juce::jlimit(0.0f, jp_param_max(i), (float)c.getProperty("value", v[(size_t)i]));
    }
    jp_upgrade_values(v.data());
    for (int i = 0; i < JP_NPARAM; i++) {
        auto c = state.getChildWithProperty("id", juce::String(jp_param_info(i)->id));
        if (c.isValid()) c.setProperty("value", v[(size_t)i], nullptr);
    }
}

void JpProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    program = juce::jlimit(0, numPatches() - 1, xml->getIntAttribute("program", 1));
    mpeOn.store(xml->getBoolAttribute("mpe", false));
    hostProgram = juce::jlimit(0, JP_NPRESETS - 1, xml->getIntAttribute("hostProgram", program < JP_NPRESETS ? program : 0));
    if (program < JP_NPRESETS) hostProgram = program;
    /* a user patch: found by its name (the folder may have changed since) */
    auto savedName = xml->getStringAttribute("patchName");
    if (savedName.isNotEmpty() && program >= JP_NPRESETS && patchName(program) != savedName)
        for (int i = JP_NPRESETS; i < numPatches(); i++)
            if (patchName(i) == savedName) { program = i; break; }
    uiScale.store(xml->getDoubleAttribute("uiScale", 0.0) > 0.0 ? (float)juce::jlimit(0.25, 1.2, xml->getDoubleAttribute("uiScale")) : lastScale());
    uiPalette.store(juce::jlimit(0, 1, xml->getIntAttribute("uiPalette", lastPalette())));
    auto mlState = juce::ValueTree::fromXml(*xml);
    mpeSlide.load(mlState);
    midiLearn.load(mlState, *this);
    if (xml->getIntAttribute("laws", 1) < JP_LAWS) upgradeState(mlState);
    apvts.replaceState(mlState);
    comparing = false;
    std::vector<float> v;
    programValues(program, v);
    stored = v;
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<jp_ui::UiResources> r0;
};

} // namespace

juce::AudioProcessorEditor *JpProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new JpEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new JpProcessor(); }
