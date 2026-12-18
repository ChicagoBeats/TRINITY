#include "UniverseGenerator.h"
using namespace juce;

namespace Universe
{
const StringArray characters   { "Pristine Focused", "Soft Airy", "Hollow Resonant", "Bright Crystalline", "Cold Metallic",
                                 "Warm Velvet", "Liquid Elastic", "Smoky Diffused", "Dark Subterranean", "Dense Monumental" };
const StringArray behaviors    { "Fine Flutter", "Rolling Undulation", "Fragmenting Evolution", "Shimmering Motion", "Gliding Drift", "Slow Breathing", "Stable Sustain" };
const StringArray spaces       { "Cavernous Expansive", "Orbital Moving", "Intimate Near-Field", "Wide Enveloping", "Distant Cinematic" };
const StringArray articulations{ "Expressive Playable", "Continuous Generative", "Short Tonal Gesture", "Slow Evolving Sustain" };

String fidelityText(int dept)
{
    static const char g[28] = { 'B','A','A','B','B','B','B','B','A','A','A','A','A','B','A','B','B','A','A','B','B','A','A','B','A','C','C','B' };
    switch (g[jlimit(0, 27, dept)])
    {
        case 'A': return "Fidelity A: convincing synth tone on this engine.";
        case 'B': return "Fidelity B: recognizable approximation. For realism, layer a sample from your one-shot folder.";
        default:  return "Fidelity C: loose approximation. True granular / spectral / vocoder processing needs features Trinity does not have.";
    }
}

std::map<String, float> build(int si, int ch, int bh, int sp, int ar, int seed)
{
    static const std::map<String, float> D = {
        {"osc1Wave",1},{"osc1Level",.8f},{"osc2Wave",1},{"osc2Level",.5f},{"osc2Semi",0},{"osc2Detune",8},{"transpose",0},{"vibDepth",0},{"vibRate",5},
        {"fType",0},{"cutoff",9000},{"reso",.8f},{"fEnvAmt",.3f},{"fAtk",.005f},{"fDec",.4f},{"fSus",.4f},{"fRel",.3f},{"aAtk",.005f},{"aDec",.3f},
        {"aSus",.8f},{"aRel",.25f},{"velocity",.7f},{"chorusMix",0},{"chorusRate",.8f},{"delayMix",0},{"delayTime",.35f},{"delayFb",.35f},
        {"reverbMix",.15f},{"reverbSize",.6f},{"eqLow",0},{"eqHigh",0} };

    auto& src = sources()[(size_t) jlimit(0, (int) sources().size() - 1, si)];
    auto p = D;
    for (auto& kv : src.v) p[kv.first] = kv.second;

    auto mul = [&](const char* k, float f) { p[k] *= f; };
    auto add = [&](const char* k, float a) { p[k] += a; };
    auto mx  = [&](const char* k, float v) { p[k] = jmax(p[k], v); };
    auto mn  = [&](const char* k, float v) { p[k] = jmin(p[k], v); };
    auto set = [&](const char* k, float v) { p[k] = v; };
    const bool noise2 = p["osc2Wave"] == 4.f;

    switch (ch)
    {
        case 0: mul("reso", .9f); mul("chorusMix", .6f); add("eqHigh", 1); mul("osc2Detune", .6f); break;
        case 1: mul("cutoff", .85f); add("eqHigh", 2); mul("aAtk", 1.5f); add("reverbMix", .1f); mul("velocity", .9f); break;
        case 2: set("reso", jmin(8.f, p["reso"] * 1.5f + .5f)); mul("cutoff", .75f); add("eqHigh", -1); break;
        case 3: mul("cutoff", 1.7f); add("eqHigh", 4); add("reso", .4f);
                if (!noise2) { add("osc2Level", .1f); if (p["osc2Level"] < .55f) set("osc2Semi", 19); } break;
        case 4: if (!noise2) { set("osc2Wave", 0); set("osc2Semi", 19); }
                add("osc2Detune", 15); mul("cutoff", 1.3f); add("eqHigh", 2); mul("chorusMix", .3f); break;
        case 5: mul("cutoff", .72f); mul("reso", .8f); add("eqLow", 2); add("eqHigh", -2); mul("osc2Detune", .8f); break;
        case 6: mx("vibDepth", .25f); if (p["vibDepth"] < .3f) set("vibRate", 3.2f); add("chorusMix", .25f); add("delayMix", .05f); break;
        case 7: mul("cutoff", .6f); add("reverbMix", .18f); add("chorusMix", .15f); add("eqHigh", -3); mul("aAtk", 1.3f); break;
        case 8: mul("cutoff", .4f); add("eqHigh", -5); add("eqLow", 3); if (p["transpose"] > -13.f) add("transpose", -12); add("reverbMix", .1f); break;
        case 9: add("osc2Detune", 14); add("chorusMix", .3f); add("reverbMix", .2f); set("reverbSize", .9f); mul("aRel", 1.5f); add("eqLow", 2); break;
        default: break;
    }
    switch (bh)
    {
        case 0: mx("vibDepth", .3f); set("vibRate", 9.f); break;
        case 1: mx("vibDepth", .35f); set("vibRate", 2.2f); break;
        case 2: add("delayMix", .25f); set("delayFb", .55f); set("delayTime", .29f); add("osc2Detune", 20); add("reso", .8f); break;
        case 3: add("chorusMix", .3f); set("chorusRate", 2.5f); mx("vibDepth", .15f); set("vibRate", 6.5f); add("eqHigh", 2); break;
        case 4: mx("vibDepth", .2f); set("vibRate", .6f); add("chorusMix", .1f); break;
        case 5: mx("fAtk", 1.2f); mx("fDec", 1.5f); mn("fSus", .4f); mx("fEnvAmt", .5f); if (p["vibDepth"] < .1f) { set("vibDepth", .06f); set("vibRate", .25f); } break;
        case 6: mul("vibDepth", .3f); mul("chorusMix", .8f); break;
        default: break;
    }
    switch (sp)
    {
        case 0: mx("reverbMix", .65f); set("reverbSize", .95f); add("delayMix", .1f); set("delayTime", .5f); set("delayFb", .45f); break;
        case 1: add("chorusMix", .25f); set("chorusRate", .4f); mx("delayMix", .25f); set("delayTime", .43f); set("delayFb", .4f); mx("reverbMix", .4f); break;
        case 2: mn("reverbMix", .07f); set("reverbSize", .25f); mn("delayMix", .05f); break;
        case 3: mx("chorusMix", .5f); mx("reverbMix", .35f); set("reverbSize", .75f); add("osc2Detune", 4); break;
        case 4: mx("reverbMix", .6f); set("reverbSize", .9f); mul("cutoff", .75f); add("eqHigh", -3); break;
        default: break;
    }
    switch (ar)
    {
        case 0: set("velocity", .9f); break;
        case 1: mx("aAtk", 1.f); mx("aRel", 2.f); mx("aSus", .9f); mx("fAtk", 1.2f); break;
        case 2: mn("aAtk", .01f); mn("aDec", .35f); set("aSus", 0.f); mn("aRel", .35f); set("fSus", 0.f); break;
        case 3: mx("aAtk", .8f); mx("aSus", .9f); mx("aRel", 1.5f); mx("fAtk", 1.f); break;
        default: break;
    }
    if (seed >= 0)
    {
        Random r(seed * 131 + si * 7919 + jmax(ch, 0) * 31 + jmax(bh, 0) * 17 + jmax(sp, 0) * 7 + jmax(ar, 0));
        mul("cutoff", .94f + .12f * r.nextFloat());
        add("osc2Detune", (r.nextFloat() - .5f) * 4.f);
        add("reverbMix", (r.nextFloat() - .5f) * .04f);
    }
    auto lim = [&](const char* k, float lo, float hi) { p[k] = jlimit(lo, hi, p[k]); };
    lim("cutoff", 60, 19000); lim("reso", .2f, 9); lim("chorusMix", 0, 1); lim("delayMix", 0, .8f); lim("delayFb", 0, .85f);
    lim("delayTime", .02f, 1); lim("chorusRate", .1f, 5); lim("reverbMix", 0, 1); lim("reverbSize", 0, 1); lim("vibDepth", 0, 1); lim("vibRate", .1f, 12);
    for (auto k : { "aAtk", "aDec", "aRel", "fAtk", "fDec", "fRel" }) lim(k, .001f, 5);
    for (auto k : { "aSus", "fSus", "velocity", "osc1Level", "osc2Level" }) lim(k, 0, 1);
    lim("eqLow", -12, 12); lim("eqHigh", -12, 12); lim("osc2Semi", -24, 24); lim("osc2Detune", -100, 100); lim("transpose", -24, 24); lim("fEnvAmt", -1, 1);
    return p;
}

void appendCore(std::vector<Preset>& out)
{
    auto& src = sources();
    for (size_t i = 0; i < src.size(); ++i)
    {
        Preset p; p.name = src[i].name; p.category = "Universe Core: " + deptNames[src[i].dept];
        p.values = build((int) i, -1, -1, -1, -1, -1);
        out.push_back(std::move(p));
    }
}
}
