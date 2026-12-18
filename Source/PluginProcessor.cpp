#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

TrinityProcessor::TrinityProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TRINITY", TrinityParams::createLayout())
{
    pc.bind(apvts);
    formatManager.registerBasicFormats();
    for (int i = 0; i < 16; ++i) synth.addVoice(new TrinityVoice(pc, slot));
    synth.addSound(new TrinitySound());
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
    delayBuf.setSize(2, (int) (sampleRate * 1.2) + 4); delayBuf.clear();
    delayWrite = 0; delaySmooth = pc.delayTime->load() * (float) sampleRate;
    lastLow = lastHigh = 999.f;
    eqLowL.reset(); eqLowR.reset(); eqHighL.reset(); eqHighR.reset();
}

void TrinityProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);
    synth.renderNextBlock(buffer, midi, 0, n);

    // Chorus
    const float cm = pc.chorusMix->load();
    chorus.setRate(pc.chorusRate->load()); chorus.setDepth(0.35f); chorus.setCentreDelay(7.f);
    chorus.setFeedback(0.1f); chorus.setMix(cm);
    if (cm > 0.001f) { dsp::AudioBlock<float> blk(buffer); dsp::ProcessContextReplacing<float> ctx(blk); chorus.process(ctx); }

    auto* l = buffer.getWritePointer(0);
    auto* r = buffer.getWritePointer(buffer.getNumChannels() > 1 ? 1 : 0);

    // Delay
    const float dm = pc.delayMix->load(), fb = pc.delayFb->load();
    const float target = pc.delayTime->load() * (float) sr;
    const int dl = delayBuf.getNumSamples();
    auto* bl = delayBuf.getWritePointer(0); auto* br = delayBuf.getWritePointer(1);
    for (int i = 0; i < n; ++i)
    {
        delaySmooth += (target - delaySmooth) * 0.0008f;
        float rp = (float) delayWrite - delaySmooth; if (rp < 0.f) rp += (float) dl;
        const int i0 = (int) rp, i1 = (i0 + 1) % dl; const float fr = rp - (float) i0;
        const float dL = bl[i0] * (1.f - fr) + bl[i1] * fr, dR = br[i0] * (1.f - fr) + br[i1] * fr;
        const float inL = l[i], inR = r[i];
        bl[delayWrite] = inL + dR * fb; br[delayWrite] = inR + dL * fb;   // ping-pong
        l[i] = inL + dL * dm; if (r != l) r[i] = inR + dR * dm;
        delayWrite = (delayWrite + 1) % dl;
    }

    // Reverb
    {
        const float rm = pc.reverbMix->load();
        Reverb::Parameters rp; rp.roomSize = pc.reverbSize->load(); rp.damping = 0.5f; rp.width = 1.f;
        rp.wetLevel = rm * 0.45f; rp.dryLevel = 1.f - rm * 0.3f; rp.freezeMode = 0.f;
        reverb.setParameters(rp);
        if (buffer.getNumChannels() > 1) reverb.processStereo(l, r, n); else reverb.processMono(l, n);
    }

    // EQ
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

    for (int c = 0; c < buffer.getNumChannels(); ++c)
    {
        auto* p = buffer.getWritePointer(c);
        for (int i = 0; i < n; ++i) p[i] = std::tanh(p[i]);
    }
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
    for (auto* ap : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*>(ap))
        {
            auto id = rp->paramID;
            if (id == "skin" || id == "shine" || id == "sampleLevel" || id == "sampleTrack") continue;
            rp->setValueNotifyingHost(rp->getDefaultValue());
        }
}

void TrinityProcessor::applyValues(const std::map<String, float>& values)
{
    for (auto& kv : values)
        if (auto* rp = apvts.getParameter(kv.first)) rp->setValueNotifyingHost(rp->convertTo0to1(kv.second));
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
    File f(xml->getStringAttribute("samplePath"));
    if (f.existsAsFile()) loadSampleFile(f);
}

AudioProcessorEditor* TrinityProcessor::createEditor() { return new TrinityEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TrinityProcessor(); }
