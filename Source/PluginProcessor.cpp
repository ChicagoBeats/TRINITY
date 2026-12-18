#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

TrinityProcessor::TrinityProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "TRINITY", TrinityParams::createLayout())
{
    pc.bind(apvts);
    formatManager.registerBasicFormats();
    for (int i = 0; i < 16; ++i) synth.addVoice(new TrinityVoice(pc, slot));
    synth.addSound(new TrinitySound());
    for (int i = 0; i < 32; ++i) { const float x = ((float) i + 0.5f) / 32.f; scCurve[(size_t) i].store(std::pow(1.f - x, 3.f)); }
    presets = buildFactoryPresets();
    applyPreset(0);
}

void TrinityProcessor::prepareToPlay(double sampleRate, int block)
{
    sr = sampleRate;
    synth.setCurrentPlaybackSampleRate(sampleRate);
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<TrinityVoice*>(synth.getVoice(i))) v->prepare(sampleRate, block);
    dsp::ProcessSpec spec { sampleRate, (uint32) block, 2 };
    chorus.prepare(spec); chorus.reset();
    reverb.setSampleRate(sampleRate); reverb.reset();
    revBuf.setSize(2, jmax(block, 1)); revBuf.clear();
    delayBuf.setSize(2, (int) (sampleRate * 1.2) + 4); delayBuf.clear();
    delayWrite = 0;
    delaySmoothL = pc.delayTime->load() * (float) sampleRate; delaySmoothR = pc.delayTimeR->load() * (float) sampleRate;
    lastLow = lastHigh = 999.f;
    eqLowL.reset(); eqLowR.reset(); eqHighL.reset(); eqHighR.reset();
    fxHp.reset(); fxLp.reset(); outHp.reset(); dlHpF.reset(); dlLpF.reset();
    collector.reset(sampleRate);
    arpNextStep = 0.0; arpSounding = -1; arpOffCountdown = -1;
}

void TrinityProcessor::getTransport(double& bpm, double& ppq, bool& playing)
{
    bpm = 120.0; ppq = 0.0; playing = false;
    if (auto* ph = getPlayHead())
    {
        AudioPlayHead::CurrentPositionInfo info;
        if (ph->getCurrentPosition(info)) { if (info.bpm > 0.0) bpm = info.bpm; ppq = info.ppqPosition; playing = info.isPlaying; }
    }
}

int TrinityProcessor::pickArpNote()
{
    std::vector<int> seq = arpHeld;
    const int pattern = (int) pc.arpPattern->load();
    if (pattern != 4) std::sort(seq.begin(), seq.end());
    const auto base = seq;
    for (int o = 1; o < (int) pc.arpOct->load(); ++o) for (int nn : base) seq.push_back(nn + 12 * o);
    if (seq.empty()) return 60;
    const int m = (int) seq.size();
    int idx = 0;
    switch (pattern)
    {
        case 1:  idx = m - 1 - (arpIndex % m); ++arpIndex; break;
        case 2:  if (m > 1) { const int cyc = 2 * m - 2, k = arpIndex % cyc; idx = k < m ? k : cyc - k; ++arpIndex; } break;
        case 3:  idx = arpRand.nextInt(m); break;
        default: idx = arpIndex % m; ++arpIndex; break;
    }
    return jlimit(0, 127, seq[(size_t) idx]);
}

void TrinityProcessor::runArp(MidiBuffer& midi, int n)
{
    const bool hold = pc.arpHold->load() > 0.5f;
    MidiBuffer out;
    for (const auto meta : midi)
    {
        auto msg = meta.getMessage(); const int pos = meta.samplePosition;
        if (msg.isNoteOn())
        {
            if (arpDown.empty() && hold) arpHeld.clear();
            arpDown.insert(msg.getNoteNumber());
            if (std::find(arpHeld.begin(), arpHeld.end(), msg.getNoteNumber()) == arpHeld.end()) arpHeld.push_back(msg.getNoteNumber());
        }
        else if (msg.isNoteOff())
        {
            arpDown.erase(msg.getNoteNumber());
            if (!hold) arpHeld.erase(std::remove(arpHeld.begin(), arpHeld.end(), msg.getNoteNumber()), arpHeld.end());
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) { arpHeld.clear(); arpDown.clear(); out.addEvent(msg, pos); }
        else out.addEvent(msg, pos);
    }
    double bpm, ppq; bool playing; getTransport(bpm, ppq, playing);
    static const double beats[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    const double stepSamples = beats[jlimit(0, 5, (int) pc.arpTime->load())] * 60.0 / bpm * sr;
    for (int i = 0; i < n; ++i)
    {
        if (arpOffCountdown >= 0)
        {
            if (arpOffCountdown == 0 && arpSounding >= 0) { out.addEvent(MidiMessage::noteOff(1, arpSounding), i); arpSounding = -1; }
            --arpOffCountdown;
        }
        if (arpNextStep <= 0.0)
        {
            arpNextStep += stepSamples;
            if (arpSounding >= 0) { out.addEvent(MidiMessage::noteOff(1, arpSounding), i); arpSounding = -1; }
            if (!arpHeld.empty())
            {
                const int note = pickArpNote();
                out.addEvent(MidiMessage::noteOn(1, note, (uint8) 100), i);
                arpSounding = note; arpOffCountdown = (int) (stepSamples * 0.55);
            }
        }
        arpNextStep -= 1.0;
    }
    midi.swapWith(out);
}

void TrinityProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    collector.removeNextBlockOfMessages(midi, n);
    keyboardState.processNextMidiBuffer(midi, 0, n, true);

    if (pc.arpOn->load() > 0.5f) runArp(midi, n);
    else if (arpSounding >= 0) { midi.addEvent(MidiMessage::noteOff(1, arpSounding), 0); arpSounding = -1; arpHeld.clear(); arpDown.clear(); }

    bool noteOnSeen = false;
    for (const auto m : midi)
    {
        auto msg = m.getMessage();
        if (msg.isController() && msg.getControllerNumber() == 1) modWheel.store(msg.getControllerValue() / 127.f);
        if (msg.isNoteOn()) noteOnSeen = true;
    }
    if (noteOnSeen) scSamples = 0.0;

    synth.mono.store(pc.mono->load() > 0.5f);
    synth.renderNextBlock(buffer, midi, 0, n);

    auto* l = buffer.getWritePointer(0);
    auto* r = buffer.getWritePointer(buffer.getNumChannels() > 1 ? 1 : 0);

    // ---- Chorus (Juno-style voicings in modes 1-3)
    if (pc.rcOn->load() > 0.5f)
    {
        const int cmode = (int) pc.chorusMode->load();
        float cRate = pc.chorusRate->load(), cDepth = pc.chorusDepth->load(), cCentre = 7.f;
        if (cmode == 1)      { cRate = 0.513f; cDepth = 0.25f; cCentre = 5.f; }
        else if (cmode == 2) { cRate = 0.863f; cDepth = 0.30f; cCentre = 5.f; }
        else if (cmode == 3) { cRate = 9.75f;  cDepth = 0.12f; cCentre = 4.f; }
        const float cm = cmode > 0 ? 0.5f : pc.chorusMix->load();
        chorus.setRate(cRate); chorus.setDepth(cDepth); chorus.setCentreDelay(cCentre); chorus.setFeedback(0.1f); chorus.setMix(cm);
        if (cm > 0.001f) { dsp::AudioBlock<float> blk(buffer); dsp::ProcessContextReplacing<float> ctx(blk); chorus.process(ctx); }
    }

    // ---- Stereo delay with L/R time, L/R feedback, spread and filtered feedback
    if (pc.dlOn->load() > 0.5f)
    {
        const float dm = pc.delayMix->load(), fbL = pc.delayFb->load(), fbR = pc.delayFbR->load(), spread = pc.delaySpread->load();
        const float tL = pc.delayTime->load() * (float) sr, tR = pc.delayTimeR->load() * (float) sr;
        const float hpF = pc.dlHpf->load(), lpF = pc.dlLpf->load();
        const bool useHp = hpF > 21.f, useLp = lpF < 19900.f;
        dlHpF.setHP(sr, hpF); dlLpF.setLP(sr, lpF);
        const int dl = delayBuf.getNumSamples();
        auto* bl = delayBuf.getWritePointer(0); auto* br = delayBuf.getWritePointer(1);
        for (int i = 0; i < n; ++i)
        {
            delaySmoothL += (tL - delaySmoothL) * 0.0008f; delaySmoothR += (tR - delaySmoothR) * 0.0008f;
            auto readAt = [&](const float* b, float d)
            {
                float rp = (float) delayWrite - d; if (rp < 0.f) rp += (float) dl;
                const int i0 = (int) rp, i1 = (i0 + 1) % dl; const float fr = rp - (float) i0;
                return b[i0] * (1.f - fr) + b[i1] * fr;
            };
            const float dL = readAt(bl, delaySmoothL), dR = readAt(br, delaySmoothR);
            float fL = dL * (1.f - spread) + dR * spread, fR = dR * (1.f - spread) + dL * spread;
            if (useHp) { fL = dlHpF.l.processSingleSampleRaw(fL); fR = dlHpF.r.processSingleSampleRaw(fR); }
            if (useLp) { fL = dlLpF.l.processSingleSampleRaw(fL); fR = dlLpF.r.processSingleSampleRaw(fR); }
            const float inL = l[i], inR = r[i];
            bl[delayWrite] = inL + fL * fbL; br[delayWrite] = inR + fR * fbR;
            l[i] = inL + dL * dm; if (r != l) r[i] = inR + dR * dm;
            delayWrite = (delayWrite + 1) % dl;
        }
    }

    // ---- Reverb: wet-only path so its HPF/LPF only colour the reverb
    if (pc.rcOn->load() > 0.5f)
    {
        const float rm = pc.reverbMix->load();
        revBuf.setSize(2, n, false, false, true);
        auto* wl = revBuf.getWritePointer(0); auto* wr = revBuf.getWritePointer(1);
        FloatVectorOperations::copy(wl, l, n); FloatVectorOperations::copy(wr, r, n);
        Reverb::Parameters rp; rp.roomSize = pc.reverbSize->load(); rp.damping = pc.revDamp->load(); rp.width = pc.revWidth->load();
        rp.wetLevel = 0.45f; rp.dryLevel = 0.f; rp.freezeMode = 0.f;
        reverb.setParameters(rp);
        reverb.processStereo(wl, wr, n);
        const float hpF = pc.fxHpf->load(), lpF = pc.fxLpf->load();
        if (hpF > 21.f) { fxHp.setHP(sr, hpF); fxHp.l.processSamples(wl, n); fxHp.r.processSamples(wr, n); }
        if (lpF < 19900.f) { fxLp.setLP(sr, lpF); fxLp.l.processSamples(wl, n); fxLp.r.processSamples(wr, n); }
        for (int i = 0; i < n; ++i) { l[i] += wl[i] * rm; r[i] += wr[i] * rm; }
    }

    // ---- EQ
    const float lo = pc.eqLow->load(), hi = pc.eqHigh->load();
    if (lo != lastLow || hi != lastHigh)
    {
        lastLow = lo; lastHigh = hi;
        auto cl = IIRCoefficients::makeLowShelf(sr, 200.0, 0.7, Decibels::decibelsToGain(lo));
        auto ch = IIRCoefficients::makeHighShelf(sr, 4000.0, 0.7, Decibels::decibelsToGain(hi));
        eqLowL.setCoefficients(cl); eqLowR.setCoefficients(cl); eqHighL.setCoefficients(ch); eqHighR.setCoefficients(ch);
    }
    eqLowL.processSamples(l, n); eqHighL.processSamples(l, n);
    if (r != l) { eqLowR.processSamples(r, n); eqHighR.processSamples(r, n); }

    // ---- Sidechain: drawable curve, run from BPM, from each note-on, or from the mod wheel
    {
        const int mode = (int) pc.scMode->load(); const float depth = pc.duckDepth->load();
        double bpm, ppq; bool playing; getTransport(bpm, ppq, playing);
        static const double beats[5] = { 4.0, 2.0, 1.0, 0.5, 0.25 };
        const double cycle = beats[jlimit(0, 4, (int) pc.duckRate->load())], perSample = bpm / 60.0 / sr;
        if (!playing) ppq = duckPhase;
        float cv[32]; for (int i = 0; i < 32; ++i) cv[i] = scCurve[(size_t) i].load();
        auto curveAt = [&](double pos)
        {
            const float f = (float) jlimit(0.0, 1.0, pos) * 31.f; const int i0 = (int) f, i1 = jmin(31, i0 + 1);
            return cv[i0] * (1.f - (f - (float) i0)) + cv[i1] * (f - (float) i0);
        };
        if (depth > 0.001f)
        {
            const double cycleSamples = cycle / perSample;
            const float wheelTarget = 1.f - depth * curveAt(1.0 - (double) modWheel.load());
            for (int i = 0; i < n; ++i)
            {
                float g;
                if (mode == 0)      { double pos = std::fmod((ppq + i * perSample) / cycle, 1.0); if (pos < 0.0) pos += 1.0; g = 1.f - depth * curveAt(pos); }
                else if (mode == 1) g = 1.f - depth * curveAt((scSamples + i) / cycleSamples);
                else                { wheelGain += (wheelTarget - wheelGain) * 0.002; g = (float) wheelGain; }
                l[i] *= g; if (r != l) r[i] *= g;
            }
        }
        scSamples += n; duckPhase += n * perSample;
    }

    // ---- Saturation
    if (pc.satOn->load() > 0.5f)
    {
        const float pre = Decibels::decibelsToGain(pc.satPre->load()), post = Decibels::decibelsToGain(pc.satPost->load());
        const float wet = pc.satWet->load(), k = 1.f + pc.satAmt->load() * 7.f, comp = 1.f / std::sqrt(k);
        for (int c = 0; c < buffer.getNumChannels(); ++c)
        {
            auto* p = buffer.getWritePointer(c);
            for (int i = 0; i < n; ++i) { const float x = p[i] * pre; p[i] = (x * (1.f - wet) + std::tanh(x * k) * comp * wet) * post; }
        }
    }

    // ---- Output HPF + limiter
    const float oh = pc.outHpf->load();
    if (oh > 21.f) { outHp.setHP(sr, oh); outHp.l.processSamples(l, n); if (r != l) outHp.r.processSamples(r, n); }
    const float ceil = Decibels::decibelsToGain(pc.limLevel->load());
    for (int c = 0; c < buffer.getNumChannels(); ++c)
    {
        auto* p = buffer.getWritePointer(c);
        for (int i = 0; i < n; ++i) p[i] = ceil * std::tanh(p[i] / ceil);
    }
    outLevel.store(jmax(buffer.getRMSLevel(0, 0, n) * 2.f, outLevel.load() * 0.92f));
}

void TrinityProcessor::loadSampleFile(const File& f)
{
    std::unique_ptr<AudioFormatReader> rd(formatManager.createReaderFor(f));
    if (rd == nullptr || rd->lengthInSamples <= 0 || rd->lengthInSamples > (int64) (rd->sampleRate * 90.0)) return;
    SampleData::Ptr d = new SampleData();
    d->buf.setSize((int) rd->numChannels, (int) rd->lengthInSamples);
    rd->read(&d->buf, 0, (int) rd->lengthInSamples, 0, true, true);
    d->sr = rd->sampleRate; d->name = f.getFileNameWithoutExtension();
    slot.set(d);
    currentSampleName = d->name; currentSamplePath = f.getFullPathName();
    if (auto* p = apvts.getParameter("sampleLevel"))
        if (pc.sampleLevel->load() < 0.01f) p->setValueNotifyingHost(p->convertTo0to1(0.9f));
}

void TrinityProcessor::clearSample()
{
    slot.set(nullptr); currentSampleName = {}; currentSamplePath = {};
    if (auto* p = apvts.getParameter("sampleLevel")) p->setValueNotifyingHost(0.f);
}

void TrinityProcessor::resetForPreset()
{
    const bool lockSc = pc.scLock->load() > 0.5f;
    static const StringArray keep { "skin", "shine", "sampleLevel", "sampleTrack", "mono", "velCurve", "arpOn", "arpHold", "arpOct", "arpTime", "arpPattern", "scLock" };
    static const StringArray scKeep { "duckDepth", "duckRate", "scMode" };
    for (auto* ap : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*>(ap))
        {
            auto id = rp->paramID;
            if (keep.contains(id) || (lockSc && scKeep.contains(id))) continue;
            rp->setValueNotifyingHost(rp->getDefaultValue());
        }
}

void TrinityProcessor::applyValues(const std::map<String, float>& values)
{
    const bool lockSc = pc.scLock->load() > 0.5f;
    for (auto& kv : values)
    {
        if (lockSc && (kv.first == "duckDepth" || kv.first == "duckRate" || kv.first == "scMode")) continue;
        if (auto* rp = apvts.getParameter(kv.first)) rp->setValueNotifyingHost(rp->convertTo0to1(kv.second));
    }
}

void TrinityProcessor::applyPreset(int idx)
{
    if (idx < 0 || idx >= (int) presets.size()) return;
    currentPreset = idx; univActive = false;
    resetForPreset();
    applyValues(presets[(size_t) idx].values);
}

void TrinityProcessor::applyUniverse()
{
    univActive = true; currentPreset = -1;
    resetForPreset();
    applyValues(Universe::build(univSource, univChar, univBeh, univSpace, univArt, univSeed));
}

void TrinityProcessor::getStateInformation(MemoryBlock& dest)
{
    auto xml = apvts.copyState().createXml();
    xml->setAttribute("samplePath", currentSamplePath);
    xml->setAttribute("presetIndex", currentPreset);
    xml->setAttribute("uiZoom", (double) uiZoom);
    xml->setAttribute("univ", String(univSource) + "," + String(univChar) + "," + String(univBeh) + "," + String(univSpace) + "," + String(univArt) + "," + String(univSeed) + "," + String(univActive ? 1 : 0));
    String sc; for (int i = 0; i < 32; ++i) sc += String(getScPoint(i), 3) + (i < 31 ? "," : "");
    xml->setAttribute("scCurve", sc);
    copyXmlToBinary(*xml, dest);
}

void TrinityProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<XmlElement> xml(getXmlFromBinary(data, size));
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType())) return;
    apvts.replaceState(ValueTree::fromXml(*xml));
    currentPreset = xml->getIntAttribute("presetIndex", -1);
    uiZoom = jlimit(0.2f, 1.0f, (float) xml->getDoubleAttribute("uiZoom", 0.30));
    auto u = StringArray::fromTokens(xml->getStringAttribute("univ"), ",", "");
    if (u.size() == 7)
    {
        univSource = jlimit(0, (int) Universe::sources().size() - 1, u[0].getIntValue()); univChar = jlimit(0, 9, u[1].getIntValue());
        univBeh = jlimit(0, 6, u[2].getIntValue()); univSpace = jlimit(0, 4, u[3].getIntValue()); univArt = jlimit(0, 3, u[4].getIntValue());
        univSeed = u[5].getIntValue(); univActive = u[6].getIntValue() != 0;
    }
    auto sc = StringArray::fromTokens(xml->getStringAttribute("scCurve"), ",", "");
    if (sc.size() == 32) for (int i = 0; i < 32; ++i) setScPoint(i, sc[i].getFloatValue());
    File f(xml->getStringAttribute("samplePath"));
    if (f.existsAsFile()) loadSampleFile(f);
}

AudioProcessorEditor* TrinityProcessor::createEditor() { return new TrinityEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TrinityProcessor(); }
