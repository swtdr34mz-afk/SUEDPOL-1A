/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SÜDPOL 1A) */
#include "PluginProcessor.h"
#include "SwtdGesture.h"
#include "SwtdPresets.h"
#include "PanelDialog.h"
#include "SwtdWelcome.h"
#include "WindowSize.h"
#include "PluginEditor.h"
#include "SwtdFolder.h"
#include "../common/SwtdReachXml.h"
#include "../dsp/EnvReach.h"

/* the ENV AMOUNT knobs: a project or a preset from before their longer reach is converted when it is read */
static bool isEnvAmount(const juce::String &id) { return id == "flt_menv"; }

using namespace nq;

juce::AudioProcessorValueTreeState::ParameterLayout NiqueProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < NPARAMS; i++) {
        const ParamDef &d = PARAMS[i];
        juce::ParameterID pid{d.id, 1};
        if (d.kind == K_CH) {
            juce::StringArray ch;
            for (int k = 0; k < d.nChoices; k++)
                ch.add(d.choices[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(pid, d.name, ch, (int)d.def));
        } else if (d.kind == K_SW) {     /* (a choice of two: its value always 0 or 1, whatever a host sets) */
            layout.add(std::make_unique<juce::AudioParameterChoice>(pid, d.name, juce::StringArray{"OFF", "ON"}, d.def >= 0.5f ? 1 : 0));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                pid, d.name, juce::NormalisableRange<float>(0.0f, 1.0f), d.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) {
                    char t[32];
                    paramText(i, v, t, sizeof t);
                    return juce::String(t);
                })));
        }
    }
    /* VOICE LIMIT (not part of a sound: kept with the project; at the end of the list, so older projects and automation stay) */
    layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ "voice_limit", 1 }, "Voice Limit", 1, NVOICES, NVOICES,
                                                         juce::AudioParameterIntAttributes().withStringFromValueFunction(
                                                             [](int v, int) { return v >= NVOICES ? juce::String("Off") : juce::String(v); })));
    return layout;
}

NiqueProcessor::NiqueProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "NIQUED0", createLayout())
{
    for (int i = 0; i < NPARAMS; i++)
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
    keepLegacyBank();
    loadUserPresets();
    setCurrentProgram(0);                /* (a new instance starts from the INIT PATCH) */
    setupRemote();
}

/* the phone remote: the filter, both envelopes, the oscillator and LFO, the effects, arp / hold / glide and the
 * presets (< >) */
void NiqueProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    for (auto [id, label] : {std::pair{"flt_freq", "Frequency"}, {"flt_res", "Resonance"}, {"flt_menv", "Mod Env"}, {"flt_drive", "Drive"},
                             {"flt_kb", "Kbd Track"}, {"flt_lfo", "LFO"}})
        remote.addParam(id, label, "FILTER");
    remote.addParam("vcm", "VCM", "FILTER");
    for (auto [id, label] : {std::pair{"menv_a", "Mod Attack"}, {"menv_d", "Mod Decay"}, {"menv_r", "Mod Release"},
                             {"aenv_a", "Amp Attack"}, {"aenv_d", "Amp Decay"}, {"aenv_r", "Amp Release"}})
        remote.addParam(id, label, "ENVELOPES");
    for (auto [id, label] : {std::pair{"osc_ctrl", "Osc Control"}, {"osc_menv", "Osc Mod Env"}, {"osc_lfo", "Osc LFO"}, {"lfo_rate", "LFO Rate"},
                             {"vib_amt", "Vibrato"}, {"glide", "Glide"}})
        remote.addParam(id, label, "OSC / LFO");
    for (auto [id, label] : {std::pair{"fx_amt", "FX Amount"}, {"dly_mix", "Delay"}, {"dly_fb", "Feedback"}, {"rev_mix", "Reverb"},
                             {"out_level", "Level"}})
        remote.addParam(id, label, "FX");
    remote.addParam("fx_on", "FX On", "FX", K::toggle);
    remote.addParam("arp_run", "Arp", "PERFORM", K::toggle);
    remote.addParam("hold", "Hold", "PERFORM", K::toggle);
    remote.addParam("arp_rate", "Arp Rate", "PERFORM");
    remote.addParam("arp_range", "Arp Range", "PERFORM");
    remote.setPresetHooks([this](int d) {
                              const int n = programCount();
                              if (n > 0)
                                  setCurrentProgram((juce::jlimit(0, n - 1, program) + d + n) % n);
                          },
                          [this] { return getProgramName(program); });
    remote.start();
}


/* ------------------------------------------------------------------------------------------ programs --- */
juce::File NiqueProcessor::presetFolder()
{
    /* (until 2.12.2026 the plugin was NIQUE D0: its folder, if there is one, moves over once, presets and all) */
    auto now = swtd::folder::of("SUEDPOL 1A"), before = swtd::folder::of("NIQUE D0");
    if (!now.exists() && before.isDirectory())
        before.copyDirectoryTo(now);
    return now.getChildFile("Presets");
}

/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had SUEDPOL 1A (NIQUE D0) before keeps
 * the old bank, written once as their own presets into Presets/Legacy (new players start without it). Their own presets
 * are never touched. */
void NiqueProcessor::keepLegacyBank()
{
    bool usedBefore = winsize::file("NIQUE-D0").existsAsFile() || winsize::file("NIQUE-D0-compact").existsAsFile()
                      || swtd::folder::of("SUEDPOL 1A").isDirectory() || swtd::folder::of("NIQUE D0").isDirectory();
    if (!welcome::firstRun("SUEDPOL 1A", usedBefore))
        return;
    auto folder = presetFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    std::vector<float> v((size_t)NPARAMS);
    for (int k = 0; k < numLegacy(); k++) {
        legacyValues(k, v.data());
        juce::XmlElement xml("NIQUED0PRESET");
        xml.setAttribute("name", juce::String(legacyName(k)));
        xml.setAttribute("version", 1);
        swtd::reach::mark(xml);
        for (int i = 0; i < NPARAMS; i++)
            xml.setAttribute(PARAMS[i].id, v[(size_t)i]);
        auto f = folder.getChildFile(juce::String(k + 1).paddedLeft('0', 3) + " " + juce::File::createLegalFileName(legacyName(k)) + ".nq0");
        if (!f.existsAsFile())
            xml.writeTo(f);
    }
}

void NiqueProcessor::loadUserPresets()
{
    userPresets.clear();
    userCategories.clear();
    /* every subfolder is a category (Bass, Pads ...); loose files first, the old bank (Legacy) last */
    auto files = swtd::presets::files(presetFolder(), "*.nq0", {"NIQUE D0"});
    for (auto &f : files)
        if (auto xml = swtd::reach::upgraded(juce::XmlDocument::parse(f), ENV_REACH, isEnvAmount)) {
            if (!xml->hasTagName("NIQUED0PRESET"))
                continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize(NPARAMS);
            for (int i = 0; i < NPARAMS; i++)   /* (a parameter the file lacks: its default) */
                u.v[(size_t)i] = juce::jlimit(0.0f, paramMax(i), (float)xml->getDoubleAttribute(PARAMS[i].id, PARAMS[i].def));
            userPresets.push_back(std::move(u));
            userCategories.push_back(swtd::presets::categoryOf(f, presetFolder()));
        }
}

int NiqueProcessor::writePreset(const juce::String &name)
{
    auto clean = name.trim().toUpperCase().substring(0, 16);
    if (clean.isEmpty())
        return -1;
    juce::XmlElement xml("NIQUED0PRESET");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    swtd::reach::mark(xml);
    for (int i = 0; i < NPARAMS; i++)
        xml.setAttribute(PARAMS[i].id, raw[(size_t)i]->load());
    auto folder = presetFolder();
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".nq0")))
        return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = numPresets() + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

std::vector<float> NiqueProcessor::programValues(int index)
{
    std::vector<float> v((size_t)NPARAMS);
    if (index >= 0 && index < numPresets())
        presetValues(index, v.data());
    else if (index >= numPresets() && index < programCount())
        v = userPresets[(size_t)(index - numPresets())].v;
    else
        v.clear();
    return v;
}

void NiqueProcessor::setCurrentProgram(int index)
{
    auto v = programValues(index);
    if (v.empty())
        return;
    program = index;
    setValues(v);
}

const juce::String NiqueProcessor::getProgramName(int index)
{
    if (index >= 0 && index < numPresets())
        return presetName(index);
    if (index >= numPresets() && index < programCount())
        return userPresets[(size_t)(index - numPresets())].name;
    return {};
}

/* -------------------------------------------------------------------------------- the sound's tools --- */
std::vector<float> NiqueProcessor::values()
{
    std::vector<float> v((size_t)NPARAMS);
    for (int i = 0; i < NPARAMS; i++)
        v[(size_t)i] = raw[(size_t)i]->load();
    return v;
}

void NiqueProcessor::setValues(const std::vector<float> &v)
{
    for (int i = 0; i < NPARAMS && i < (int)v.size(); i++)
        if (auto *p = apvts.getParameter(paramId(i))) {
            float n = p->convertTo0to1(v[(size_t)i]);
            if (std::fabs(p->getValue() - n) > 1e-7f) {
                swtd::gestureBegin(p);
                p->setValueNotifyingHost(n);
                swtd::gestureEnd(p);
            }
        }
}

void NiqueProcessor::initSound()
{
    std::vector<float> v((size_t)NPARAMS);
    nq::initSound(v.data());
    auto now = values();                 /* (as on the instrument: the output level stays) */
    v[OUT_LEVEL] = now[OUT_LEVEL];
    setValues(v);
}

void NiqueProcessor::mutate(int morph)
{
    auto v = values();
    nq::mutate(v.data(), seed++ * 7919u + (uint32_t)juce::Time::getMillisecondCounter(), (MorphSel)morph);
    setValues(v);
}

void NiqueProcessor::randomize(int morph)
{
    auto v = values();
    nq::randomize(v.data(), seed++ * 104729u + (uint32_t)juce::Time::getMillisecondCounter(), (MorphSel)morph);
    setValues(v);
}

void NiqueProcessor::clearMorph(int morph)
{
    auto v = values();
    for (int m = 0; m < NMORPH; m++) {
        if (morph != 2 && MORPHS[m].wheel >= 0)
            v[(size_t)MORPHS[m].wheel] = 0.5f;
        if (morph != 1 && MORPHS[m].vel >= 0)
            v[(size_t)MORPHS[m].vel] = 0.5f;
    }
    setValues(v);
}

void NiqueProcessor::like()
{
    auto v = values();
    for (auto &l : likes)                /* (the same again: kept once) */
        if (l == v)
            return;
    if (likes.size() >= 50)
        likes.erase(likes.begin());
    likes.push_back(v);
    likePos = (int)likes.size() - 1;
}

void NiqueProcessor::recallLike(int k)
{
    if (k < 0 || k >= (int)likes.size())
        return;
    likePos = k;
    setValues(likes[(size_t)k]);
}

/* ---------------------------------------------------------------------------------------------- audio --- */
bool NiqueProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void NiqueProcessor::prepareToPlay(double sampleRate, int)
{
    engine.prepare(sampleRate);
    fresh = true;
    std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
}

void NiqueProcessor::handleMidi(const juce::MidiMessage &m)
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
    engine.setMpe(mpeOn.load());
    engine.setVoiceLimit((int)std::lround(apvts.getRawParameterValue("voice_limit")->load()));
    if (m.isNoteOn()) {
        engine.noteChannel(ch);
        engine.noteOn(m.getNoteNumber(), m.getFloatVelocity());
        engine.noteChannel(0);
    }
    else if (m.isNoteOff())
        engine.noteOff(m.getNoteNumber());
    else if (m.isPitchWheel()) {
        float b = (float)(m.getPitchWheelValue() - 8192) / 8192.0f;
        engine.mpeBend(ch, b);
        bendPos = 0.5f + 0.5f * b;
    } else if (m.isChannelPressure())
        engine.mpePressure(ch, (float)m.getChannelPressureValue() / 127.0f);   /* (MPE only) */
    else if (m.isAllSoundOff()) {
        engine.panic();
        std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
    }
    else if (m.isAllNotesOff())
        engine.allNotesOff();
    else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 74 && mpeOn.load() && ch >= 2)
            engine.mpeSlide(ch, (float)v / 127.0f);   /* (MPE slide: that note's) */
        else if (cc == 1) {
            engine.modWheel((float)v / 127.0f);
            wheelPos = (float)v / 127.0f;
        } else if (cc == 64)
            engine.sustain(v >= 64);
        else if (cc == 121) {
            engine.bend(0.0f);
            engine.modWheel(0.0f);
            engine.sustain(false);
            bendPos = 0.5f;
            wheelPos = 0.0f;
        }
    }
}

void NiqueProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    float *L = buffer.getWritePointer(0), *R = buffer.getWritePointer(buffer.getNumChannels() > 1 ? 1 : 0);
    for (int i = 0; i < NPARAMS; i++) {  /* the parameters, when they change */
        float v = raw[(size_t)i]->load();
        if (fresh || v != sent[i]) {
            engine.set(i, v);
            sent[i] = v;
        }
    }
    fresh = false;
    if (panicRequest.exchange(false)) {
        engine.panic();
        std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
    }
    float w = uiWheel.load(), b = uiBend.load();   /* the panel's wheel and stick */
    if (w >= 0.0f && w != lastWheelUi) {
        engine.modWheel(w);
        wheelPos = w;
        lastWheelUi = w;
    }
    if (b >= 0.0f && b != lastBendUi) {
        engine.bend(b * 2.0f - 1.0f);
        bendPos = b;
        lastBendUi = b;
    }
    if (auto *ph = getPlayHead())        /* the host's tempo and position (MST CLK) */
        if (auto pos = ph->getPosition()) {
            if (auto bpm = pos->getBpm())
                engine.tempo(*bpm);
            auto ppq = pos->getPpqPosition();
            engine.position(ppq ? *ppq : 0.0, pos->getIsPlaying() && ppq.hasValue());
        }
    int done = 0;
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > done) {
            engine.render(L + done, R + done, at - done);
            done = at;
        }
        handleMidi(meta.getMessage());
    }
    if (n > done)
        engine.render(L + done, R + done, n - done);
    for (int c = 2; c < buffer.getNumChannels(); c++)
        buffer.clear(c, 0, n);
    lfoLevel = engine.lfoLevel();
    outLevel = engine.outLevel();
    voices = engine.voicesSounding();
}

/* ---------------------------------------------------------------------------------------------- state --- */
void NiqueProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    state.setProperty("program", program, nullptr);
    state.setProperty("programName", getProgramName(program), nullptr);   /* (found by name if the list changed) */
    state.setProperty("uiScale", uiScale.load(), nullptr);
    state.setProperty("mpe", mpeOn.load(), nullptr);
    state.setProperty("uiVersion", 2, nullptr);
    state.setProperty("uiLayout", uiLayout.load(), nullptr);
    state.setProperty("uiPalette", uiPalette.load(), nullptr);   /* (2: the larger print; an older size is not kept) */
    juce::MemoryOutputStream likeData;   /* the likes: how many values each, then the sounds' values */
    likeData.writeInt(NPARAMS);
    for (auto &l : likes)
        for (float x : l)
            likeData.writeFloat(x);
    state.setProperty("likes", likeData.getMemoryBlock().toBase64Encoding(), nullptr);
    state.setProperty("likePos", likePos, nullptr);
    midiLearn.save(state, *this);
    if (auto xml = state.createXml()) {
        swtd::reach::mark(*xml);
        copyXmlToBinary(*xml, destData);
    }
}

void NiqueProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    auto read = getXmlFromBinary(data, sizeInBytes);
    const bool oldReach = read && !swtd::reach::isMarked(*read);
    if (auto xml = swtd::reach::upgraded(std::move(read), ENV_REACH, isEnvAmount))
        if (xml->hasTagName(apvts.state.getType())) {
            auto state = juce::ValueTree::fromXml(*xml);
            program = juce::jlimit(0, juce::jmax(0, programCount() - 1), (int)state.getProperty("program", 0));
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
            mpeOn = (bool)state.getProperty("mpe", false);
            {
                float u = (int)state.getProperty("uiVersion", 1) >= 2 ? (float)state.getProperty("uiScale", -1.0f) : -1.0f;
                uiScale = u < 0.0f ? -1.0f : juce::jlimit(0.4f, 1.5f, u);
            }
            uiLayout = juce::jlimit(0, 1, (int)state.getProperty("uiLayout", 0));
            uiPalette = juce::jlimit(0, 1, (int)state.getProperty("uiPalette", 0));
            likes.clear();
            juce::MemoryBlock mb;
            if (mb.fromBase64Encoding(state.getProperty("likes", "").toString())) {
                juce::MemoryInputStream in(mb, false);
                const int per = in.getNumBytesRemaining() >= 4 ? in.readInt() : 0;
                while (per > 0 && per < 10000 && in.getNumBytesRemaining() >= (juce::int64)(per * 4)) {
                    std::vector<float> v((size_t)NPARAMS);   /* (a value an older version lacked: its default) */
                    for (int i = 0; i < NPARAMS; i++)
                        v[(size_t)i] = PARAMS[i].def;
                    for (int i = 0; i < per; i++) {
                        float x = in.readFloat();
                        if (i < NPARAMS)
                            v[(size_t)i] = juce::jlimit(0.0f, paramMax(i), x);
                    }
                    if (oldReach)
                        v[(size_t)FLT_MENV] = swtd_reach_upgrade(&ENV_REACH, v[(size_t)FLT_MENV]);
                    likes.push_back(std::move(v));
                }
            }
            likePos = juce::jlimit(-1, (int)likes.size() - 1, (int)state.getProperty("likePos", -1));
            state.removeProperty("likes", nullptr);
            midiLearn.load(state, *this);
            apvts.replaceState(state);
        }
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new NiqueProcessor(); }
