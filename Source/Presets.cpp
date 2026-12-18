#include "Presets.h"
#include "UniverseGenerator.h"
using namespace juce;

namespace
{
    enum { Sine, Saw, Sq, Tri, Noise, Organ };
    using KV = std::vector<std::pair<const char*, float>>;
    struct Tpl { const char* cat; std::vector<const char*> names; KV base; };

    const std::vector<Tpl>& templates()
    {
        static const std::vector<Tpl> t = {
            { "Trinity: Keyboard", { "Concert Grand","Studio Piano","Bright Upright","Felt Mellow","Honky Tine","E-Piano Tines","Warm Rhodes","Wurly Bite","Clav Funk","Harpsichord" },
              { {"osc1Wave",Tri},{"osc2Wave",Sine},{"osc2Semi",12},{"osc2Level",0.35f},{"cutoff",4500},{"fEnvAmt",0.5f},{"fDec",0.6f},{"fSus",0.1f},{"aAtk",0.002f},{"aDec",1.8f},{"aSus",0.05f},{"aRel",0.4f},{"velocity",0.9f},{"chorusMix",0.15f},{"reverbMix",0.25f} } },
            { "Trinity: Organ", { "Drawbar Full","Jazz Perc","Rock Grit","Church Pipe","Reed Organ","Combo Vox","Soft Flute 8","Theater Wurl" },
              { {"osc1Wave",Organ},{"osc2Wave",Organ},{"osc2Semi",12},{"osc2Level",0.4f},{"cutoff",12000},{"fEnvAmt",0},{"aAtk",0.005f},{"aSus",1},{"aRel",0.08f},{"vibDepth",0.2f},{"chorusMix",0.3f},{"reverbMix",0.2f} } },
            { "Trinity: Mallet & Bell", { "Marimba Wood","Vibes Motor","Glass Bell","Music Box","Celesta","Kalimba","Tubular","Steel Drum" },
              { {"osc1Wave",Sine},{"osc2Wave",Sine},{"osc2Semi",19},{"osc2Level",0.3f},{"cutoff",9000},{"aAtk",0.001f},{"aDec",1.5f},{"aSus",0},{"aRel",1.2f},{"reverbMix",0.35f} } },
            { "Trinity: Guitar & Pluck", { "Nylon Pick","Steel Strum","Clean Electric","Muted Chug","Harp Gliss","Banjo Twang","Sitar Buzz","Koto Pluck" },
              { {"osc1Wave",Saw},{"osc2Wave",Tri},{"osc2Detune",6},{"cutoff",2800},{"fEnvAmt",0.6f},{"fDec",0.25f},{"fSus",0},{"aDec",0.8f},{"aSus",0},{"aRel",0.3f},{"chorusMix",0.2f},{"reverbMix",0.2f} } },
            { "Trinity: Bass", { "Fingered Bass","Slap Pop","Upright Wood","Fretless Sing","Sub Weight","Pick Bass","Synth Pluck Bass","Acid Squelch" },
              { {"osc1Wave",Saw},{"osc2Wave",Sq},{"osc2Semi",-12},{"osc2Level",0.6f},{"transpose",-12},{"cutoff",700},{"reso",1.5f},{"fEnvAmt",0.5f},{"fDec",0.2f},{"fSus",0.2f},{"aAtk",0.002f},{"aSus",0.9f},{"aRel",0.1f},{"reverbMix",0.05f} } },
            { "Trinity: Strings", { "Full Ensemble","Slow Violins","Cello Section","Pizz Strings","Tremolo Bed","Chamber Quartet","Solo Violin","Harp Strings" },
              { {"osc1Wave",Saw},{"osc2Wave",Saw},{"osc2Detune",14},{"cutoff",3500},{"aAtk",0.5f},{"aDec",1},{"aSus",0.85f},{"aRel",0.8f},{"vibDepth",0.15f},{"chorusMix",0.5f},{"reverbMix",0.35f} } },
            { "Trinity: Brass", { "Trumpet Section","Trombone Warm","French Horn","Brass Stabs","Tuba Low","Sax Section","Solo Trumpet","Fanfare" },
              { {"osc1Wave",Saw},{"osc2Wave",Saw},{"osc2Detune",6},{"cutoff",1800},{"fEnvAmt",0.6f},{"fAtk",0.08f},{"fDec",0.3f},{"fSus",0.6f},{"aAtk",0.06f},{"aSus",0.9f},{"aRel",0.2f},{"reverbMix",0.2f} } },
            { "Trinity: Woodwind", { "Flute Breath","Oboe Reed","Clarinet Dark","Bassoon Low","Piccolo","Pan Pipes","Shakuhachi","Recorder" },
              { {"osc1Wave",Tri},{"osc2Wave",Sine},{"osc2Semi",12},{"osc2Level",0.25f},{"cutoff",3000},{"reso",1},{"aAtk",0.08f},{"aSus",0.9f},{"aRel",0.2f},{"vibDepth",0.25f},{"vibRate",5.5f},{"reverbMix",0.25f} } },
            { "Trinity: Vocal & Choir", { "Choir Aah","Boys Ooh","Gregorian","Vox Pad","Soprano Solo","Whisper Choir","Gospel Mass","Angel Breath" },
              { {"osc1Wave",Saw},{"osc2Wave",Tri},{"cutoff",1400},{"reso",2.5f},{"aAtk",0.45f},{"aSus",0.9f},{"aRel",0.9f},{"chorusMix",0.4f},{"reverbMix",0.5f} } },
            { "Trinity: Synth Lead", { "Classic Sync Lead","Fat Mono","Screamer","Soft Sine Lead","PWM Lead","Trance Saw","Retro Square","Whistle Lead" },
              { {"osc1Wave",Saw},{"osc2Wave",Sq},{"osc2Detune",10},{"cutoff",5000},{"reso",2},{"fEnvAmt",0.4f},{"aAtk",0.005f},{"aSus",0.9f},{"aRel",0.2f},{"vibDepth",0.15f},{"delayMix",0.25f},{"reverbMix",0.2f} } },
            { "Trinity: Synth Pad", { "Warm Analog Pad","Glass Pad","Evolving Space","Sweep Pad","Dark Atmosphere","Ice Cathedral","Soft Wash","Aurora" },
              { {"osc1Wave",Saw},{"osc2Wave",Saw},{"osc2Detune",18},{"cutoff",2500},{"fEnvAmt",0.3f},{"fAtk",1.0f},{"aAtk",1.2f},{"aDec",1},{"aSus",0.9f},{"aRel",1.8f},{"chorusMix",0.5f},{"reverbMix",0.5f} } },
            { "Trinity: Sequence & Arp", { "Pulse Arp","Rubber Seq","Trance Gate","Pluck Seq","Bleep Run","Chime Arp","Hypno Loop","Echo Stepper" },
              { {"osc1Wave",Saw},{"osc2Wave",Sq},{"cutoff",3000},{"fEnvAmt",0.5f},{"fDec",0.15f},{"fSus",0},{"aAtk",0.001f},{"aDec",0.15f},{"aSus",0},{"aRel",0.1f},{"delayMix",0.45f},{"delayTime",0.375f},{"delayFb",0.5f} } },
            { "Trinity: Sound FX", { "Wind Rise","Ocean Wash","Laser Zap","Engine Idle","Space Drone","Thunder Roll","Rain Hiss","Sci-Fi Sweep" },
              { {"osc1Wave",Noise},{"osc1Level",0.6f},{"osc2Wave",Saw},{"osc2Semi",-5},{"osc2Level",0.2f},{"cutoff",1500},{"reso",4},{"fEnvAmt",0.8f},{"fAtk",1.5f},{"aAtk",0.5f},{"aSus",1},{"aRel",2},{"reverbMix",0.6f} } },
            { "Trinity: Ethnic", { "Sitar Drone","Oud Pluck","Shamisen","Didgeridoo","Bagpipe Drone","Erhu","Balafon","Tabla Tone" },
              { {"osc1Wave",Tri},{"osc2Wave",Saw},{"osc2Detune",5},{"cutoff",3000},{"fEnvAmt",0.4f},{"fDec",0.3f},{"aDec",0.7f},{"aSus",0.3f},{"aRel",0.4f},{"vibDepth",0.1f},{"reverbMix",0.3f} } },
            { "Trinity: Drums & Perc", { "Kick Soft","Snare Crack","Hat Closed","Tom Deep","Conga Slap","Rimshot","Clap Room","Cowbell" },
              { {"osc1Wave",Sine},{"osc2Wave",Noise},{"osc2Level",0.3f},{"transpose",-12},{"cutoff",5000},{"fEnvAmt",0.4f},{"fDec",0.1f},{"fSus",0},{"aAtk",0.001f},{"aDec",0.12f},{"aSus",0},{"aRel",0.08f},{"reverbMix",0.1f} } },
            { "Nord: Piano", { "Grand Mellow","Grand Bright","Upright Dry","Studio Close","Stage Ballad","Pop Grand","Soft Felt","Hall Concert" },
              { {"osc1Wave",3},{"osc2Wave",0},{"osc2Semi",12},{"osc2Level",0.3f},{"cutoff",6000},{"fEnvAmt",0.4f},{"fDec",0.8f},{"fSus",0.2f},{"aDec",2.2f},{"aSus",0.02f},{"aRel",0.35f},{"velocity",0.95f},{"reverbMix",0.2f},{"chorusMix",0.08f} } },
            { "Nord: E-Piano", { "Tine Mellow","Tine Bark","Reed Soft","Reed Bite","Suitcase Phase","Dyno Warm","Vintage Stage","Bell Tine" },
              { {"osc1Wave",0},{"osc2Wave",3},{"osc2Semi",12},{"osc2Level",0.45f},{"cutoff",5000},{"fEnvAmt",0.3f},{"aDec",1.4f},{"aSus",0.1f},{"aRel",0.4f},{"velocity",0.9f},{"chorusMix",0.35f},{"reverbMix",0.2f} } },
            { "Nord: Organ", { "Tonewheel Full","Perc Funk","Jazz 888","Gospel Drive","Rotary Slow","Rotary Fast","Combo Brit","Pipe Soft" },
              { {"osc1Wave",5},{"osc2Wave",5},{"osc2Semi",12},{"osc2Level",0.5f},{"cutoff",12000},{"fEnvAmt",0},{"aSus",1},{"aRel",0.06f},{"vibDepth",0.3f},{"vibRate",6.5f},{"chorusMix",0.45f},{"reverbMix",0.15f} } },
            { "Nord: Clav & Harpsi", { "Clav Funk A","Clav Muted","Clav Wah","Harpsichord 8","Harpsichord Dbl","Pianet Bite","Toy Piano","Spinet" },
              { {"osc1Wave",2},{"osc2Wave",1},{"cutoff",3500},{"fEnvAmt",0.5f},{"fDec",0.15f},{"fSus",0.1f},{"aDec",0.5f},{"aSus",0.05f},{"aRel",0.15f},{"reverbMix",0.12f} } },
            { "Nord: Tape Strings", { "Tape Strings","Tape Flute","Tape Choir","Tape Cello","Tape Brass","Tape Violins","Tape Voices","Tape Pad" },
              { {"osc1Wave",1},{"osc2Wave",3},{"osc2Detune",12},{"cutoff",2200},{"aAtk",0.08f},{"aSus",0.85f},{"aRel",0.5f},{"vibDepth",0.3f},{"vibRate",4.5f},{"chorusMix",0.3f},{"reverbMix",0.3f} } },
            { "Nord: Lead", { "Virtual Analog Lead","Sync Scream","Mono Fat","Soft Pluck Lead","PWM Pad Lead","Fifth Stack","Whistle Mono","Rez Sweep" },
              { {"osc1Wave",1},{"osc2Wave",1},{"osc2Detune",12},{"osc2Semi",7},{"osc2Level",0.4f},{"cutoff",4500},{"reso",3},{"fEnvAmt",0.5f},{"aAtk",0.004f},{"aSus",0.9f},{"aRel",0.15f},{"vibDepth",0.1f},{"delayMix",0.2f},{"reverbMix",0.15f} } },
            { "Nord: Pad", { "Analog Warm","Poly Glass","Choir Swell","String Wash","Slow Evolve","Air Breath","Dark Sweep","Sunrise" },
              { {"osc1Wave",1},{"osc2Wave",1},{"osc2Detune",16},{"cutoff",3000},{"fEnvAmt",0.3f},{"fAtk",0.8f},{"aAtk",0.9f},{"aSus",0.9f},{"aRel",1.5f},{"chorusMix",0.45f},{"reverbMix",0.4f} } },
            { "Nord: Brass & Stab", { "Synth Brass","Stab Hit","Horn Pad","Section Mono","Sax Lead","Funk Stab","Big Band","Octave Brass" },
              { {"osc1Wave",1},{"osc2Wave",1},{"osc2Detune",7},{"cutoff",2200},{"fEnvAmt",0.7f},{"fAtk",0.04f},{"fDec",0.25f},{"fSus",0.5f},{"aAtk",0.03f},{"aSus",0.9f},{"aRel",0.15f},{"reverbMix",0.15f} } },
            { "Nexus: Arp", { "Trance Arp","Neon Arp","Rave Pluck Run","House Stab Arp","Sunrise Arp","Hypno Arp","Glass Arp","Future Arp","Pop Arp","Dream Arp" },
              { {"osc1Wave",1},{"osc2Wave",2},{"osc2Detune",7},{"cutoff",4000},{"fEnvAmt",0.6f},{"fDec",0.12f},{"fSus",0},{"aAtk",0.001f},{"aDec",0.18f},{"aSus",0},{"aRel",0.12f},{"delayMix",0.4f},{"delayTime",0.375f},{"delayFb",0.45f},{"reverbMix",0.25f} } },
            { "Nexus: Bass", { "Deep House Bass","Rolling Bass","Reese Growl","Sub Pump","Acid Line","Wobble Mid","Pluck Bass","Fat Saw Bass","Electro Bass","Sub Sine" },
              { {"osc1Wave",1},{"osc2Wave",2},{"osc2Semi",-12},{"osc2Level",0.55f},{"transpose",-12},{"cutoff",900},{"reso",2.5f},{"fEnvAmt",0.6f},{"fDec",0.25f},{"fSus",0.3f},{"aAtk",0.002f},{"aSus",0.95f},{"aRel",0.1f},{"reverbMix",0.04f} } },
            { "Nexus: Bell", { "Crystal Bell","Ice Chime","Music Box Dream","Tubular Pop","Glock Sparkle","Celeste Lead","Wind Chimes","Pluck Bell","Shimmer Bell","Toy Bell" },
              { {"osc1Wave",0},{"osc2Wave",0},{"osc2Semi",24},{"osc2Level",0.35f},{"cutoff",12000},{"aAtk",0.001f},{"aDec",1.6f},{"aSus",0},{"aRel",1.5f},{"reverbMix",0.45f},{"delayMix",0.15f} } },
            { "Nexus: Brass", { "Epic Brass","Pop Brass Stab","Trance Horn","Orch Hit","Soft Flugel","Power Brass","Funk Horns","Cinematic Swell","Dance Brass","Short Stab" },
              { {"osc1Wave",1},{"osc2Wave",1},{"osc2Detune",8},{"cutoff",2000},{"fEnvAmt",0.65f},{"fAtk",0.05f},{"fDec",0.3f},{"fSus",0.55f},{"aAtk",0.04f},{"aSus",0.9f},{"aRel",0.2f},{"chorusMix",0.1f},{"reverbMix",0.25f} } },
            { "Nexus: Chord", { "Trance Chord","Pop Chord Stab","House Piano Chord","Super Saw Chord","Minor Pluck Chord","Sus Chord","EDM Stab","Dream Chord","Pump Chord","Uplift Chord" },
              { {"osc1Wave",1},{"osc2Wave",1},{"osc2Semi",7},{"osc2Detune",10},{"osc2Level",0.7f},{"cutoff",3500},{"fEnvAmt",0.4f},{"aAtk",0.01f},{"aDec",0.4f},{"aSus",0.5f},{"aRel",0.3f},{"chorusMix",0.3f},{"reverbMix",0.3f} } },
            { "Nexus: Drum", { "Kick Punch","Kick Sub","Snare Tight","Snare Clap","Hat Open","Hat Closed Tick","Tom Low","Tom Hi","Perc Click","Rim Pop" },
              { {"osc1Wave",0},{"osc2Wave",4},{"osc2Level",0.35f},{"transpose",-12},{"cutoff",6000},{"fEnvAmt",0.4f},{"fDec",0.1f},{"fSus",0},{"aAtk",0.001f},{"aDec",0.14f},{"aSus",0},{"aRel",0.08f},{"reverbMix",0.08f} } },
            { "Nexus: FX", { "Riser White","Downlifter","Impact Boom","Sweep Up","Sweep Down","Noise Fall","Alarm Rise","Reverse Swell","Zap Laser","Texture Air" },
              { {"osc1Wave",4},{"osc1Level",0.6f},{"osc2Wave",1},{"osc2Semi",-7},{"osc2Level",0.25f},{"cutoff",1800},{"reso",4},{"fEnvAmt",0.9f},{"fAtk",2},{"aAtk",0.8f},{"aSus",1},{"aRel",2.5f},{"delayMix",0.25f},{"reverbMix",0.6f} } },
            { "Nexus: Guitar", { "Acoustic Pluck","Nylon Soft","Clean Chorus Gtr","Muted Pop","Ambient Gtr","Harp Gtr","Funk Gtr","Lead Gtr Sustain","Twelve String","Pedal Steel" },
              { {"osc1Wave",1},{"osc2Wave",3},{"osc2Detune",6},{"cutoff",3000},{"fEnvAmt",0.55f},{"fDec",0.3f},{"fSus",0.05f},{"aDec",0.9f},{"aSus",0.05f},{"aRel",0.35f},{"chorusMix",0.25f},{"reverbMix",0.25f} } },
            { "Nexus: Keys", { "Pop Piano","Ballad Keys","House Organ Stab","Wurly Pop","Bright Keys","Soft Rhodes","Dream Keys","Mono Piano","Dance Piano","Lofi Keys" },
              { {"osc1Wave",3},{"osc2Wave",0},{"osc2Semi",12},{"osc2Level",0.35f},{"cutoff",5000},{"fEnvAmt",0.45f},{"fDec",0.6f},{"fSus",0.15f},{"aDec",1.6f},{"aSus",0.06f},{"aRel",0.35f},{"chorusMix",0.2f},{"reverbMix",0.3f} } },
            { "Nexus: Lead", { "Supersaw Lead","Trance Gate Lead","Pluck Lead","Sine Whistle","Dubstep Screech","Hard Sync","FM Bell Lead","Soft Pop Lead","Festival Lead","Mono Smooth" },
              { {"osc1Wave",1},{"osc2Wave",1},{"osc2Detune",20},{"osc2Level",0.8f},{"cutoff",6500},{"reso",1.6f},{"fEnvAmt",0.35f},{"aAtk",0.004f},{"aSus",0.9f},{"aRel",0.2f},{"vibDepth",0.08f},{"delayMix",0.3f},{"reverbMix",0.3f} } },
            { "Nexus: Pad", { "Lush Pad","Evolving Pad","Dream Pad","Trance Pad","Cinematic Pad","Airy Pad","Dark Pad","Supersaw Pad","Choir Pad","Warm Bed" },
              { {"osc1Wave",1},{"osc2Wave",1},{"osc2Detune",22},{"cutoff",3200},{"fEnvAmt",0.3f},{"fAtk",1},{"aAtk",1.1f},{"aSus",0.9f},{"aRel",2},{"chorusMix",0.55f},{"reverbMix",0.55f} } },
            { "Nexus: Pluck", { "Pluck Classic","Pluck Soft","Pluck Bright","Pluck Mellow","Pluck Wide","Pluck Echo","Pluck Short","Pluck Mallet","Pluck Chime","Pluck Future" },
              { {"osc1Wave",1},{"osc2Wave",3},{"osc2Detune",9},{"cutoff",3500},{"fEnvAmt",0.7f},{"fDec",0.18f},{"fSus",0},{"aAtk",0.001f},{"aDec",0.35f},{"aSus",0},{"aRel",0.25f},{"delayMix",0.3f},{"delayTime",0.3f},{"reverbMix",0.3f} } },
            { "Nexus: Strings", { "Pop Strings","Cinematic Strings","Staccato Section","Legato Section","Tremolo Strings","Pizzicato Pop","Solo Cello Lead","Ensemble Wide","Soft Violins","Dramatic Hits" },
              { {"osc1Wave",1},{"osc2Wave",1},{"osc2Detune",13},{"cutoff",3600},{"aAtk",0.35f},{"aDec",0.8f},{"aSus",0.85f},{"aRel",0.7f},{"vibDepth",0.12f},{"chorusMix",0.45f},{"reverbMix",0.4f} } },
            { "Nexus: Synth", { "Saw Synth","Square Synth","Detune Stack","Analog Poly","Classic Poly","Wide Poly","Pulse Poly","Hollow Poly","Bright Poly","Retro Poly" },
              { {"osc1Wave",1},{"osc2Wave",2},{"osc2Detune",11},{"osc2Level",0.55f},{"cutoff",4200},{"reso",1.2f},{"fEnvAmt",0.35f},{"fDec",0.5f},{"fSus",0.4f},{"aAtk",0.01f},{"aDec",0.4f},{"aSus",0.7f},{"aRel",0.4f},{"chorusMix",0.3f},{"reverbMix",0.2f} } },
            { "Nexus: Vocal", { "Choir Soft Aah","Vox Chop","Ooh Pad","Gospel Ah","Whisper Vox","Robot Vox","Female Aah","Male Ooh","Vocoder Pad","Choir Stab" },
              { {"osc1Wave",1},{"osc2Wave",3},{"cutoff",1500},{"reso",3},{"fEnvAmt",0.2f},{"aAtk",0.4f},{"aSus",0.9f},{"aRel",0.9f},{"vibDepth",0.15f},{"chorusMix",0.4f},{"reverbMix",0.5f} } },
        };
        return t;
    }
}

std::vector<Preset> buildFactoryPresets()
{
    std::vector<Preset> out;
    for (auto& t : templates())
        for (auto* n : t.names)
        {
            Preset p; p.name = n; p.category = t.cat;
            for (auto& kv : t.base) p.values[kv.first] = kv.second;
            Random r(p.name.hashCode64());
            auto get = [&](const char* k, float d) { auto it = p.values.find(k); return it != p.values.end() ? it->second : d; };
            p.values["cutoff"]     = jlimit(60.f, 18000.f, get("cutoff", 9000.f) * (0.7f + 0.7f * r.nextFloat()));
            p.values["osc2Detune"] = get("osc2Detune", 8.f) + (r.nextFloat() - 0.5f) * 8.f;
            p.values["aRel"]       = jlimit(0.001f, 5.f, get("aRel", 0.25f) * (0.8f + 0.5f * r.nextFloat()));
            p.values["reverbMix"]  = jlimit(0.f, 1.f, get("reverbMix", 0.15f) + (r.nextFloat() - 0.5f) * 0.2f);
            p.values["chorusMix"]  = jlimit(0.f, 1.f, get("chorusMix", 0.f) + (r.nextFloat() - 0.5f) * 0.15f);
            out.push_back(std::move(p));
        }
    appendUniverseXPresets(out);
    Universe::appendCore(out);
    return out;
}
