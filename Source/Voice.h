#pragma once
#include <JuceHeader.h>
#include "Params.h"
#include "SampleLibrary.h"

struct TrinitySound : public juce::SynthesiserSound
{
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class TrinityVoice : public juce::SynthesiserVoice
{
public:
    TrinityVoice(const ParamCache& p, SampleSlot& s) : pc(p), slot(s) {}

    bool canPlaySound(juce::SynthesiserSound* s) override { return dynamic_cast<TrinitySound*>(s) != nullptr; }

    void prepare(double sr, int block)
    {
        sampleRate = sr;
        amp.setSampleRate(sr); fenv.setSampleRate(sr);
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 1 };
        svf.prepare(spec);
    }

    void startNote(int midi, float vel, juce::SynthesiserSound*, int pitchWheel) override
    {
        note = midi; velocity = vel; bend = (pitchWheel - 8192) / 8192.0f * 2.0f;
        phase1 = phase2 = lfo = 0.f;
        sample = slot.get(); samplePos = 0.0; sampleActive = sample != nullptr;
        svf.reset();
        updateEnv();
        amp.noteOn(); fenv.noteOn();
    }

    void stopNote(float, bool allowTailOff) override
    {
        if (allowTailOff) { amp.noteOff(); fenv.noteOff(); }
        else { amp.reset(); fenv.reset(); sample = nullptr; clearCurrentNote(); }
    }

    void pitchWheelMoved(int v) override { bend = (v - 8192) / 8192.0f * 2.0f; }
    void controllerMoved(int, int) override {}

    void renderNextBlock(juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (!isVoiceActive()) return;
        updateEnv();

        const int w1 = (int) pc.osc1Wave->load(), w2 = (int) pc.osc2Wave->load();
        const float l1 = pc.osc1Level->load(), l2 = pc.osc2Level->load(), sl = pc.sampleLevel->load();
        const bool track = pc.sampleTrack->load() > 0.5f;
        const float semi2 = pc.osc2Semi->load(), det2 = pc.osc2Detune->load() / 100.f;
        const float base = pc.transpose->load() + pc.tune->load() / 100.f + bend;
        const float vibD = pc.vibDepth->load() * 0.6f, vibR = pc.vibRate->load();
        const float cutoff = pc.cutoff->load(), envAmt = pc.fEnvAmt->load();
        const float vs = pc.velocity->load();
        const float gain = ((1.f - vs) + vs * velocity) * pc.level->load() * 0.5f * 1.4142f;
        const float pan = pc.pan->load();
        const float ang = (pan + 1.f) * juce::MathConstants<float>::pi * 0.25f;
        const float gL = std::cos(ang), gR = std::sin(ang);
        const float maxCut = (float) sampleRate * 0.45f;

        const int ft = (int) pc.fType->load();
        svf.setType(ft == 0 ? juce::dsp::StateVariableTPTFilterType::lowpass
                  : ft == 1 ? juce::dsp::StateVariableTPTFilterType::bandpass
                            : juce::dsp::StateVariableTPTFilterType::highpass);
        svf.setResonance(pc.reso->load());

        const int nch = out.getNumChannels();
        for (int i = 0; i < num; ++i)
        {
            lfo += vibR / (float) sampleRate; if (lfo >= 1.f) lfo -= 1.f;
            const float st = (float) note + base + vibD * std::sin(lfo * juce::MathConstants<float>::twoPi);

            const float f1 = 440.f * std::exp2((st - 69.f) / 12.f);
            const float f2 = 440.f * std::exp2((st + semi2 + det2 - 69.f) / 12.f);
            const float dt1 = juce::jmin(0.45f, f1 / (float) sampleRate), dt2 = juce::jmin(0.45f, f2 / (float) sampleRate);
            phase1 += dt1; if (phase1 >= 1.f) phase1 -= 1.f;
            phase2 += dt2; if (phase2 >= 1.f) phase2 -= 1.f;

            float s = osc(w1, phase1, dt1) * l1 + osc(w2, phase2, dt2) * l2;

            if (sampleActive && sl > 0.f)
            {
                auto& b = sample->buf; const int len = b.getNumSamples(); const int i0 = (int) samplePos;
                if (i0 >= len - 1) sampleActive = false;
                else
                {
                    const float fr = (float) (samplePos - i0); float v = 0.f; const int sc = b.getNumChannels();
                    for (int c = 0; c < sc; ++c) v += b.getSample(c, i0) * (1.f - fr) + b.getSample(c, i0 + 1) * fr;
                    s += (v / (float) sc) * sl;
                    const double ratio = sample->sr / sampleRate;
                    samplePos += track ? ratio * std::exp2(((double) st - sample->rootNote) / 12.0) : ratio;
                }
            }

            const float fe = fenv.getNextSample();
            if ((i & 7) == 0)
                svf.setCutoffFrequency(juce::jlimit(20.f, maxCut, cutoff * std::exp2(envAmt * fe * 6.f)));
            s = svf.processSample(0, s);

            s *= amp.getNextSample() * gain;
            out.addSample(0, start + i, s * gL);
            if (nch > 1) out.addSample(1, start + i, s * gR);

            if (!amp.isActive()) { sample = nullptr; clearCurrentNote(); break; }
        }
    }

private:
    static float polyBlep(float t, float dt)
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
        if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
        return 0.f;
    }

    float osc(int w, float ph, float dt)
    {
        const float tp = juce::MathConstants<float>::twoPi;
        switch (w)
        {
            case 0: return std::sin(ph * tp);
            case 1: return (2.f * ph - 1.f) - polyBlep(ph, dt);
            case 2: { float v = ph < 0.5f ? 1.f : -1.f; v += polyBlep(ph, dt); v -= polyBlep(std::fmod(ph + 0.5f, 1.f), dt); return v; }
            case 3: return 4.f * std::abs(ph - 0.5f) - 1.f;
            case 4: return rng.nextFloat() * 2.f - 1.f;
            default: return 0.45f * std::sin(ph * tp) + 0.25f * std::sin(2 * ph * tp) + 0.18f * std::sin(3 * ph * tp)
                          + 0.12f * std::sin(4 * ph * tp) + 0.08f * std::sin(6 * ph * tp) + 0.06f * std::sin(8 * ph * tp);
        }
    }

    void updateEnv()
    {
        amp.setParameters({ pc.aAtk->load(), pc.aDec->load(), pc.aSus->load(), pc.aRel->load() });
        fenv.setParameters({ pc.fAtk->load(), pc.fDec->load(), pc.fSus->load(), pc.fRel->load() });
    }

    const ParamCache& pc; SampleSlot& slot;
    juce::ADSR amp, fenv;
    juce::dsp::StateVariableTPTFilter<float> svf;
    juce::Random rng;
    SampleData::Ptr sample;
    double sampleRate = 44100.0, samplePos = 0.0;
    bool sampleActive = false;
    int note = 60; float velocity = 1.f, bend = 0.f, phase1 = 0.f, phase2 = 0.f, lfo = 0.f;
};
