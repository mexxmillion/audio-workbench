#pragma once
#include "PatternClock.h"
#include <limits>
#include <cmath>
#include <array>
#include <vector>
#include <algorithm>
#include <cstdint>
namespace ember {
using std::clamp;
constexpr double tau = 6.283185307179586;
enum Param {
    WaveA,
    WaveB,
    Tune,
    Fine,
    Blend,
    Width,
    Sub,
    Noise,
    Model,
    Cut,
    Res,
    Drive,
    Env,
    Track,
    Drift,
    Spread,
    A,
    D,
    S,
    R,
    FA,
    FD,
    FS,
    FR,
    Vel,
    Glide,
    Mode,
    Vib,
    RatioA,
    RatioB,
    Pan,
    Gain,
    Arp,
    Rate,
    Oct,
    Gate,
    Swing,
    Latch,
    Tempo,
    Sync,
    L1,
    Shape1,
    L2,
    Shape2,
    Retrig,
    Bend,
    Matrix,
    Fx = Matrix + 18,
    Dirt = Fx,
    Tone,
    Low,
    Mid,
    High,
    Thresh,
    Comp,
    Make,
    Chorus,
    Speed,
    Depth,
    Phase,
    Spin,
    Feed,
    Center,
    Motion,
    Delay,
    Time,
    Back,
    DSync,
    Echo,
    Age,
    Regen,
    Wow,
    Verb,
    Size,
    Damp,
    Pre,
    HP,
    LP,
    Wide,
    Bypass,
    CoreA,
    CoreB,
    CoreC,
    WaveC,
    LevelC,
    TuneC,
    FineC,
    PwC,
    LevelA,
    LevelB,
    Mixer,
    Trim,
    Loop,
    Color,
    SubForm,
    SubSrc,
    Hard,
    FM,
    PWM,
    FilterFM,
    StyleA,
    StyleF,
    Variation,
    Follow,
    Type1,
    Type2,
    Delay1,
    Delay2,
    Clock1,
    Clock2,
    CrossL,
    CrossE,
    Direct,
    OnA = Direct + 32,
    OnB,
    OnC,
    OnSub,
    OnNoise,
    OnFilter,
    OnL1,
    OnL2,
    OnArp,
    OnDirect,
    OnMatrix,
    OnDirt,
    OnEQ,
    OnComp,
    OnChorus,
    OnPhase,
    OnDelay,
    OnEcho,
    OnVerb,
    OnMaster,
    TuneA,
    FineA,
    Bank,
    JRange,
    JPwm,
    JDepth,
    JHP,
    PSat,
    DFm,
    JPol,
    PVel,
    PTwo,
    JSub,
    DSlope,
    JMode,
    DReleaseA,
    DReleaseF,
    JKeyA,
    JKeyF,
    PVelA,
    PVelF,
    LReset1,
    LReset2,
    LPhase1,
    LPhase2,
    LSteps1,
    LSteps2,
    LSlew1,
    LSlew2,
    LWander1,
    LWander2,
    VelocityMap,
    KeyMap = VelocityMap + 14,
    StackMode = KeyMap + 14,
    PairTune,
    PairPan,
    Scatter,
    Wander,
    PhaseLock,
    Cascade,
    Grit,
    FilterVel,
    FilterKey,
    SquareDepth,
    LagTime,
    AddDepth,
    EnvGain,
    Touch,
    EnvTiming,
    DigitalBank,
    BusModel,
    BusAmount,
    DigA,
    DigB,
    ShapeA,
    ShapeB,
    DigMod,
    HPMode,
    HPCut,
    HPPeak,
    HPEnv,
    HPRev,
    ReturnGain,
    EchoEngine,
    VerbEngine,
    TideFirst,
    MoonFirst = TideFirst + 28,
    TideTime = MoonFirst + 28,
    TideFeedback,
    MoonPre,
    MoonDamp,
    PitchDepth,
    PitchSource,
    PressureCut, PressureLevel, WheelCut, WheelVib,
    VelocityPitch, KeyPitch, PressurePitch, WheelPitch,
    MixPitch, MixCut, MixLevel, MixWidth, MixPan, MonoTrigger, GlideMode, NotePriority,
    PitchRoute, CutRoute, LevelRoute, WidthRoute, PanRoute,
    DirtModel, DirtHP, DirtBias, DirtShape, CrushBits, CrushHold, DirtMix, DirtTrim,
    PitchEnv, PitchAttack, PitchDecay, PitchCurve,
    AuxSustain, AuxRelease, PitchCRoute, Rate3, Wave3, Clock3, Phase3, Fade3, Reset3,
    AuxDirect, ThirdDirect = AuxDirect + 8, EndDirect = ThirdDirect + 7,
    ChorusModel, ChorusTone,
    ChorusSync, PhaserSync, EchoSync, PreSync, WowSync, TideModSync, MoonModSync,
    Detail1, Detail2, Detail3, Smooth1, Smooth2, Smooth3, WowRate,
    MpeZone, SeqEnable, SeqLength, SeqRoot, SeqScale, SeqDestA, SeqDestB, SeqLoopA, SeqLoopB, SeqFirst,
    Count = SeqFirst + 32 * 9
};
struct Spec {
    const char *name;
    float lo, hi, init;
    const char *options = nullptr;
    bool log = false;
};
#define ROUTE                                                                                                     \
    {"Source", 0, 13, 0,                                                                                          \
     "Off|LFO 1|LFO 2|Filter env|Amp env|Velocity|Wheel|Pressure|Key|Random|LFO mix|Env mix|Env 3|LFO 3"},                    \
        {"Target", 0, 10, 0,                                                                                      \
         "Cutoff|Pitch|Fine B|Pulse width|Balance|Resonance|Drive|Level|Pan|LFO 1 rate|Noise"},                   \
        {"Amount", -1, 1, 0}
#define CORE "D VCO|J DCO|P VCO"
#define SHAPES "Saw|Pulse|Triangle|Sine|Shark|Square|Wide|Narrow|Saw + PW|Reverse"
#define DIRECT                                                                                                    \
    {"Pitch A", -12, 12, 0}, {"Pitch B", -12, 12, 0}, {"Pitch C", -12, 12, 0}, {"Width", -1, 1, 0},               \
        {"Cutoff", -6, 6, 0}, {"Resonance", -1, 1, 0}, {"Sub", -1, 1, 0}, {"Noise", -1, 1, 0}
// Storage indices remain stable. The editor derives dial order from quarter-note durations.
constexpr float arpBeats[] = {2,1,.5f,.25f,.125f,1.f/3,1.f/6,3,4.f/3,1.5f,2.f/3,.75f,.375f,.1875f,1.f/12};
constexpr const char *arpOptions = "1/2|1/4|1/8|1/16|1/32|1/8 T|1/16 T|1/2 D|1/2 T|1/4 D|1/4 T|1/8 D|1/16 D|1/32 D|1/32 T";
constexpr float cycleBeats[] = {1,.25f,.5f,1,4,8,.125f,1.f/3,.75f,2.f/3,1.5f,2,3,16,32};
constexpr const char *clockOptions = "Hz|1/16|1/8|1/4|1 bar|2 bars|1/32|1/8 T|1/8 D|1/4 T|1/4 D|1/2|1/2 D|4 bars|8 bars";
constexpr float timeBeats[] = {0,.25f,.5f,.75f,1,2,.125f,1.f/3,2.f/3,1.5f};
constexpr const char *timeOptions = "Free|1/16|1/8|1/8 D|1/4|1/2|1/32|1/8 T|1/4 T|1/4 D";
inline float cycleRate(int division, float hz, float bpm) {
    return division ? bpm / (60 * cycleBeats[division]) : hz;
}
inline float beatTime(int division, float seconds, float bpm) {
    return division ? timeBeats[division] * 60 / bpm : seconds;
}
inline constexpr Spec specs[] = {
    {"Wave A", 0, 9, 0, SHAPES},
    {"Wave B", 0, 9, 0, SHAPES},
    {"Tune B", -24, 24, 0},
    {"Fine B", -100, 100, 8},
    {"Balance", 0, 1, .48},
    {"Pulse width", .06, .94, .48},
    {"Sub", 0, 1, .16},
    {"Noise", 0, 1, .015},
    {"Filter", 0, 5, 0, "D Ladder|J OTA|P 3320|Low 12|Band 12|High 12"},
    {"Cutoff", 20, 20000, 830, nullptr, true},
    {"Resonance", 0, 1, .32},
    {"Drive", 0, 1, .34},
    {"Env depth", -8, 8, 2.8},
    {"Key track", 0, 1, .38},
    {"Drift", 0, 1, .37},
    {"Spread", 0, 1, .45},
    {"Attack", .001, 10, .01, nullptr, true},
    {"Decay", .005, 10, .46, nullptr, true},
    {"Sustain", 0, 1, .72},
    {"Release", .008, 15, .5, nullptr, true},
    {"F attack", .001, 10, .01, nullptr, true},
    {"F decay", .005, 10, .56, nullptr, true},
    {"F sustain", 0, 1, .22},
    {"F release", .008, 15, .42, nullptr, true},
    {"Velocity", 0, 1, .57},
    {"Glide", 0, 2, 0},
    {"Voicing", 0, 1, 0, "Poly 12|Mono"},
    {"Vibrato", 0, 1, 0},
    {"Octave A", -2, 2, 0},
    {"Octave B", -2, 2, 0},
    {"Pan", -1, 1, 0},
    {"Output", -36, 6, -6},
    {"Pattern", 0, 5, 0, "Off|Up|Down|Up/down|Random|As played"},
    {"Division", 0, 14, 3, arpOptions},
    {"Octaves", 1, 4, 2},
    {"Gate", .05, .99, .64},
    {"Swing", 0, .48, 0},
    {"Hold", 0, 1, 0, "Off|Latch"},
    {"Tempo", 40, 240, 116},
    {"Clock", 0, 1, 1, "Internal|Host"},
    {"LFO 1", .025, 30, 4.8, nullptr, true},
    {"Shape 1", 0, 4, 0, "Sine|Triangle|Ramp|Square|S & H"},
    {"LFO 2", .025, 30, .28, nullptr, true},
    {"Shape 2", 0, 4, 0, "Sine|Triangle|Ramp|Square|S & H"},
    {"LFO reset", 0, 1, 0, "Free|On key"},
    {"Bend range", 1, 24, 2},
    ROUTE,
    ROUTE,
    ROUTE,
    ROUTE,
    ROUTE,
    ROUTE,
    {"Distortion", 0, 1, 0},
    {"Tone", 400, 19000, 6800, nullptr, true},
    {"Bass", -12, 12, 0},
    {"Middle", -12, 12, 0},
    {"Treble", -12, 12, 0},
    {"Threshold", -48, 0, -16},
    {"Ratio", 1, 12, 1},
    {"Makeup", 0, 12, 0},
    {"Chorus", 0, 1, .23},
    {"Rate", .05, 6, .38},
    {"Depth", 0, 1, .6},
    {"Phaser", 0, 1, 0},
    {"Speed", .03, 5, .27},
    {"Feedback", 0, .85, .51},
    {"Center", 120, 5000, 740, nullptr, true},
    {"Sweep", 0, 1, .62},
    {"Delay", 0, 1, 0},
    {"Time", .01, 1.9, .375},
    {"Repeats", 0, .91, .36},
    {"Delay sync", 0, 9, 3, timeOptions},
    {"Echo", 0, 1, .1},
    {"Tape time", .04, 1.5, .31},
    {"Regen", 0, .91, .44},
    {"Wow", 0, 1, .42},
    {"Reverb", 0, 1, .17},
    {"Room", 0, 1, .56},
    {"Damping", 0, 1, .48},
    {"Pre-delay", 0, .2, .024},
    {"Low cut", 15, 800, 28, nullptr, true},
    {"High cut", 800, 20000, 17500, nullptr, true},
    {"Stereo", 0, 1.6, 1},
    {"Rack", 0, 1, 0, "Active|Bypass"},
    {"Core A", 0, 2, 0, CORE},
    {"Core B", 0, 3, 0, CORE "|Link A"},
    {"Core C", 0, 2, 0, CORE},
    {"Wave C", 0, 9, 2, SHAPES},
    {"Level C", 0, 1, .16},
    {"Tune C", -36, 24, -12},
    {"Fine C", -100, 100, -6},
    {"Width C", .05, .95, .42},
    {"Level A", 0, 1, .8},
    {"Level B", 0, 1, .8},
    {"Mixer", 0, 3, 0, "D Overdrive|J High-pass|P Channel VCA|Linear"},
    {"Input", -18, 18, 0},
    {"Feedback", 0, .8, 0},
    {"Noise type", 0, 2, 0, "White|Pink|Dark"},
    {"Sub wave", 0, 2, 0, "Square|Sine|Pulse"},
    {"Sub from", 0, 2, 0, "A|B|C"},
    {"A sync", 0, 1, 0, "Free|B resets A"},
    {"B to pitch A", 0, 1, 0},
    {"B to width A", 0, 1, 0},
    {"B to cutoff", 0, 1, 0},
    {"Amp env", 0, 2, 0, "D RC|J Digital|P Curve"},
    {"Filter env", 0, 2, 0, "D RC|J Digital|P Curve"},
    {"Tolerance", 0, 1, .32},
    {"Tracking", 0, 3, 0, "Variable|1/3|2/3|Full"},
    {"LFO 1 type", 0, 3, 0, "Analog|Stepped|Lag|Chaos"},
    {"LFO 2 type", 0, 3, 0, "Analog|Stepped|Lag|Chaos"},
    {"LFO 1 fade", 0, 5, 0},
    {"LFO 2 fade", 0, 5, 0},
    {"LFO 1 clock", 0, 14, 0, clockOptions},
    {"LFO 2 clock", 0, 14, 0, clockOptions},
    {"LFO blend", 0, 1, .5},
    {"Env blend", 0, 1, .5},
    DIRECT,
    DIRECT,
    DIRECT,
    DIRECT,
    {"Osc A enabled", 0, 1, 1, "Off|On"},
    {"Osc B enabled", 0, 1, 1, "Off|On"},
    {"Osc C enabled", 0, 1, 1, "Off|On"},
    {"Sub enabled", 0, 1, 1, "Off|On"},
    {"Noise enabled", 0, 1, 1, "Off|On"},
    {"Filter enabled", 0, 1, 1, "Off|On"},
    {"LFO 1 enabled", 0, 1, 1, "Off|On"},
    {"LFO 2 enabled", 0, 1, 1, "Off|On"},
    {"Arp enabled", 0, 1, 1, "Off|On"},
    {"Direct routes enabled", 0, 1, 1, "Off|On"},
    {"Matrix enabled", 0, 1, 1, "Off|On"},
    {"Distortion enabled", 0, 1, 1, "Off|On"},
    {"EQ enabled", 0, 1, 1, "Off|On"},
    {"Compression enabled", 0, 1, 1, "Off|On"},
    {"Chorus enabled", 0, 1, 1, "Off|On"},
    {"Phaser enabled", 0, 1, 1, "Off|On"},
    {"Delay enabled", 0, 1, 1, "Off|On"},
    {"Echo enabled", 0, 1, 1, "Off|On"},
    {"Reverb enabled", 0, 1, 1, "Off|On"},
    {"Master EQ enabled", 0, 1, 1, "Off|On"},
    {"Tune A", -24, 24, 0},
    {"Fine A", -100, 100, 0},
    {"Oscillator bank", 0, 3, 0, "Custom|D Triple VCO|J Single DCO|P Dual VCO"},
    {"DCO range", 0, 2, 1, "16 ft|8 ft|4 ft"},
    {"PWM source", 0, 3, 0, "Manual|LFO 1|LFO 2|Filter env"},
    {"PWM depth", 0, 1, .4},
    {"Bus high pass", 0, 4, 0, "Flat|Boost|90 Hz|220 Hz|480 Hz"},
    {"VCA color", 0, 1, 0},
    {"C to A", 0, 1, 0},
    {"Env polarity", 0, 1, 0, "Normal|Invert"},
    {"Velocity CV", -4, 4, 0},
    {"B range", 0, 1, 0, "Audio|Low freq"},
    {"Sub range", 0, 1, 0, "-1 oct|-2 oct"},
    {"Ladder slope", 0, 1, 0, "24 dB|12 dB"},
    {"OTA mode", 0, 3, 0, "LP 24|LP 12|Band|High"},
    {"Amp tail", 0, 2, 0, "Free|Decay|Short"},
    {"Filter tail", 0, 2, 0, "Free|Decay|Short"},
    {"Amp key rate", -1, 1, 0},
    {"Filter key rate", -1, 1, 0},
    {"Amp response", 0, 1, 0},
    {"Filter response", 0, 1, 0},
    {"LFO 1 reset", 0, 3, 0, "Global|Free|On key|Random"},
    {"LFO 2 reset", 0, 3, 0, "Global|Free|On key|Random"},
    {"Start phase 1", 0, 1, 0},
    {"Start phase 2", 0, 1, 0},
    {"Steps 1", 1, 32, 8},
    {"Steps 2", 1, 32, 8},
    {"Lag 1", .001, 1, 1.f / 65, nullptr, true},
    {"Lag 2", .001, 1, 1.f / 65, nullptr, true},
    {"Wander 1", 0, 1, 0},
    {"Wander 2", 0, 1, 0},
    {"Level", -1, 1, 0},
    {"Cutoff", -1, 1, 0},
    {"Resonance", -1, 1, 0},
    {"Drive", -1, 1, 0},
    {"Width", -1, 1, 0},
    {"Pan", -1, 1, 0},
    {"Amp attack", -1, 1, 0},
    {"Amp decay", -1, 1, 0},
    {"Amp sustain", -1, 1, 0},
    {"Amp release", -1, 1, 0},
    {"Filter attack", -1, 1, 0},
    {"Filter decay", -1, 1, 0},
    {"Filter sustain", -1, 1, 0},
    {"Filter release", -1, 1, 0},
    {"Level", -1, 1, 0},
    {"Cutoff", -1, 1, 0},
    {"Resonance", -1, 1, 0},
    {"Drive", -1, 1, 0},
    {"Width", -1, 1, 0},
    {"Pan", -1, 1, 0},
    {"Amp attack", -1, 1, 0},
    {"Amp decay", -1, 1, 0},
    {"Amp sustain", -1, 1, 0},
    {"Amp release", -1, 1, 0},
    {"Filter attack", -1, 1, 0},
    {"Filter decay", -1, 1, 0},
    {"Filter sustain", -1, 1, 0},
    {"Filter release", -1, 1, 0},
    {"Voice stack", 0, 1, 0, "Single|Pair"},
    {"Pair tune", 0, 25, 0},
    {"Pair pan", 0, 1, 0},
    {"VCO spread", 0, 1, 0},
    {"Pitch wander", 0, 1, 0},
    {"Phase reset", 0, 1, 0},
    {"D circuit", 0, 1, 0, "Ladder|Cascade"},
    {"Roughness", 0, 1, 0},
    {"Env velocity", 0, 1, 0},
    {"Env key", 0, 1, 0},
    {"Lag depth", -10, 10, 0},
    {"Lag time", 0, .15, 0},
    {"Add depth", -6, 6, 0},
    {"Env 2 level", -1, 1, 0},
    {"AT vibrato", 0, 1, 0},
    {"ADSR timing", 0, 1, 0, "Legacy|Calibrated"},
    {"Digital bank", 0, 1, 0, "Analog bank|Digital"},
    {"Mixer extension", 0, 3, 0, "Original|Tube|Ring|Fold"},
    {"Bus amount", 0, 1, .38},
    {"Digital A", 0, 4, 0, "Super saw|Phase warp|Harmonics|FM pair|Pulse"},
    {"Digital B", 0, 4, 1, "Super saw|Phase warp|Harmonics|FM pair|Pulse"},
    {"Shape A", 0, 1, .34},
    {"Shape B", 0, 1, .45},
    {"LFO 2 shape", -1, 1, 0},
    {"HPF / feedback", 0, 4, 0, "Bypass|Feedback|HPF post|HPF pre|HPF Bite"},
    {"HP cutoff", 15, 16000, 160, nullptr, true},
    {"Peak", 0, 1, .18},
    {"Env 2 to HP", -8, 8, 0},
    {"Bite revision", 0, 1, 0, "Rev 1|Rev 2"},
    {"Return", 0, 1, .28},
    {"Echo engine", 0, 1, 0, "Classic|TideEcho II"},
    {"Reverb engine", 0, 1, 0, "Classic|MoonHall II"},
    {"Offset", -30, 30, 0},
    {"Low cut", 20, 1000, 120, nullptr, true},
    {"High cut", 1200, 20000, 7400, nullptr, true},
    {"Drive", 0, 100, 31},
    {"Width", 0, 150, 105},
    {"Duck", 0, 100, 8},
    {"Mode", 0, 3, 0, "Stereo|Ping Pong|Dual|Cascade"},
    {"Model", 0, 5, 0, "Tape|Bucket|Digital|12-bit|Tube|Cassette"},
    {"Time sync", 0, 10, 5, "Free|1/32|1/16|1/8 T|1/8|1/8 D|1/4|1/4 D|1/2|1 bar|2 bars"},
    {"Gate", 0, 3, 0, "Off|Input|Wet|Pulse"},
    {"Hold sync", 0, 10, 0, "Free|1/32|1/16|1/8 T|1/8|1/8 D|1/4|1/4 D|1/2|1 bar|2 bars"},
    {"Pulse sync", 0, 10, 6, "Free|1/32|1/16|1/8 T|1/8|1/8 D|1/4|1/4 D|1/2|1 bar|2 bars"},
    {"Bass freq", 50, 1500, 280, nullptr, true},
    {"Bass loss", 0, 95, 8},
    {"Damp freq", 500, 18000, 5500, nullptr, true},
    {"Hi shelf", -36, 0, -7},
    {"Tail diff", 0, 100, 0},
    {"Mod rate", 0.05, 6, 0.53, nullptr, true},
    {"Early diff", 0, 100, 0},
    {"Flutter", 0, 100, 7},
    {"Threshold", -80, 0, -42},
    {"Hold", 1, 2000, 180, nullptr, true},
    {"Attack", 1, 500, 3, nullptr, true},
    {"Release", 1, 2000, 85, nullptr, true},
    {"Depth", 0, 100, 100},
    {"Phase", 0, 100, 0},
    {"Period", 40, 4000, 500, nullptr, true},
    {"R ratio", 25, 150, 100},
    {"Decay", 0.2, 24, 2.8, nullptr, true},
    {"Low cut", 20, 1000, 130, nullptr, true},
    {"High cut", 1200, 20000, 9500, nullptr, true},
    {"Early diff", 0, 100, 78},
    {"Motion", 0, 100, 22},
    {"Width", 0, 150, 112},
    {"Duck", 0, 100, 15},
    {"Mode", 0, 3, 0, "Hall|Chamber|Plate|Cathedral"},
    {"Model", 0, 5, 0, "Velvet|PCM|Clear|12-bit|Tube|Cassette"},
    {"Pre sync", 0, 10, 0, "Free|1/32|1/16|1/8 T|1/8|1/8 D|1/4|1/4 D|1/2|1 bar|2 bars"},
    {"Gate", 0, 3, 0, "Off|Input|Wet|Pulse"},
    {"Hold sync", 0, 10, 0, "Free|1/32|1/16|1/8 T|1/8|1/8 D|1/4|1/4 D|1/2|1 bar|2 bars"},
    {"Pulse sync", 0, 10, 6, "Free|1/32|1/16|1/8 T|1/8|1/8 D|1/4|1/4 D|1/2|1 bar|2 bars"},
    {"Bass freq", 50, 1500, 280, nullptr, true},
    {"Bass time", 0.25, 2, 1.15},
    {"Hi shelf", -36, 0, -7},
    {"Late diff", 0, 100, 72},
    {"Mod rate", 0.05, 6, 0.31, nullptr, true},
    {"Drive", 0, 100, 12},
    {"Swell", 0, 500, 0},
    {"Threshold", -80, 0, -42},
    {"Hold", 1, 2000, 180, nullptr, true},
    {"Attack", 1, 500, 3, nullptr, true},
    {"Release", 1, 2000, 85, nullptr, true},
    {"Depth", 0, 100, 100},
    {"Phase", 0, 100, 0},
    {"Period", 40, 4000, 500, nullptr, true},
    {"Reflections", 0, 100, 18},
    {"Echo time", 10, 2000, 375, nullptr, true},
    {"Repeats", 0, 100, 39},
    {"Pre-delay", 0, 250, 28},
    {"Damp freq", 500, 18000, 5500, nullptr, true},
    {"Pitch 2 depth", -12, 12, 0},
    {"Pitch 2 source", 0, 6, 0, "LFO 1|Env 2|Env 3|Mix|LFO 2|Env 1|LFO 3"},
    {"Aftertouch cutoff", -4,4,0},
    {"Aftertouch level", -1,1,0},
    {"Wheel cutoff", -4,4,0},
    {"Wheel vibrato", 0,1,0},
    {"Velocity pitch", -12,12,0},
    {"Key pitch", -12,12,0},
    {"Aftertouch pitch", -12,12,0},
    {"Mod wheel pitch", -12,12,0},
    {"LFO mix pitch", -12, 12, 0},
    {"LFO mix cutoff", -6, 6, 0},
    {"LFO mix level", -1, 1, 0},
    {"LFO mix width", -1, 1, 0},
    {"LFO mix pan", -1, 1, 0},
    {"Mono envelopes", 0, 1, 0, "Legato|Retrigger"},
    {"Glide mode", 0, 1, 0, "Always|Overlap"},
    {"Mono priority",0,2,0,"Last|Low|High"},
    {"Pitch source mix",0,6,0,"Mix|LFO 1|LFO 2|Env 1|Env 2|Env 3|LFO 3"},
    {"Cutoff source mix",0,6,0,"Mix|LFO 1|LFO 2|Env 1|Env 2|Env 3|LFO 3"},
    {"Level source mix",0,6,0,"Mix|LFO 1|LFO 2|Env 1|Env 2|Env 3|LFO 3"},
    {"Width source mix",0,6,0,"Mix|LFO 1|LFO 2|Env 1|Env 2|Env 3|LFO 3"},
    {"Pan source mix",0,6,0,"Mix|LFO 1|LFO 2|Env 1|Env 2|Env 3|LFO 3"},
    {"Distortion mode",0,7,0,"Classic|Soft Clip|Hard Clip|Saturate|Tube|Fuzz|Bit Crush|Fold"},
    {"Distortion low cut",0,900,0},
    {"Distortion bias",-1,1,0},
    {"Distortion shape",0,1,.35f},
    {"Crush bits",2,16,8},
    {"Crush hold",1,64,5},
    {"Distortion mix",0,1,1},
    {"Distortion trim",-24,6,0},
    {"Pitch 3 depth",-24,24,0},
    {"Env 3 attack",0,2000,0},
    {"Env 3 decay",1,5000,100,nullptr,true},
    {"Env 3 curve",-1,1,0},
    {"Env 3 sustain",0,1,0},
    {"Env 3 release",0,5000,100},
    {"Pitch 3 source",0,6,0,"Mix|LFO 1|LFO 2|Env 1|Env 2|Env 3|LFO 3"},
    {"LFO 3 rate",.025,30,2,nullptr,true},
    {"LFO 3 wave",0,5,0,"Sine|Triangle|Ramp|Square|S & H|Chaos"},
    {"LFO 3 clock",0,14,0,clockOptions},
    {"LFO 3 phase",0,1,0},
    {"LFO 3 fade",0,5,0},
    {"LFO 3 reset",0,1,1,"Free|On key"},
    DIRECT, DIRECT,
    {"Chorus circuit", 0, 4, 0, "Original|J I|J II|I+II|CE"},
    {"J chorus tone", 0, 1, .6f},
    {"Chorus sync",0,14,0,clockOptions}, {"Phaser sync",0,14,0,clockOptions},
    {"Tape sync",0,9,0,timeOptions}, {"Pre-delay sync",0,9,0,timeOptions},
    {"Wow sync",0,14,0,clockOptions}, {"Tide modulation sync",0,14,0,clockOptions},
    {"Moon modulation sync",0,14,0,clockOptions},
    {"Chaos 1 detail",0,1,.45f}, {"Chaos 2 detail",0,1,.45f}, {"Chaos 3 detail",0,1,.45f},
    {"Chaos 1 smoothing",0,1,.25f}, {"Chaos 2 smoothing",0,1,.25f}, {"Chaos 3 smoothing",0,1,.25f},
    {"Tape wow rate",.05,6,.49f,nullptr,true},
    {"MPE zone",0,6,0,"MPE off|MPE Lower 48|MPE Upper 48|MPE Lower 24|MPE Upper 24|MPE Lower 12|MPE Upper 12"},
    {"Sequencer",0,1,0,"Classic|Steps"}, {"Steps",1,32,16},
    {"Root",0,11,0,"C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B"},
    {"Scale",0,10,0,"Chromatic|Major|Natural minor|Harmonic minor|Melodic minor|Major pentatonic|Minor pentatonic|Dorian|Mixolydian|Phrygian|Blues"},
#define SEQ_TARGET "Cutoff|Pitch|Fine B|Pulse width|Balance|Resonance|Drive|Level|Pan|LFO 1 rate|Noise"
    {"Lane A",0,10,0,SEQ_TARGET}, {"Lane B",0,10,8,SEQ_TARGET},
    {"Mod A steps (0 follows)",0,32,0}, {"Mod B steps (0 follows)",0,32,0},
#undef SEQ_TARGET
#define CELL(n) {"Step " #n " state",0,2,0,"Play|Rest|Tie"}, {"Step " #n " pitch",-24,24,0}, \
    {"Step " #n " velocity %",1,150,100}, {"Step " #n " length",0,6,2,"1/4|1/2|1|1.5|2|3|4"}, \
    {"Step " #n " gate %",1,150,100}, {"Step " #n " chance %",0,100,100}, \
    {"Step " #n " repeats",1,5,1}, {"Step " #n " lane A",-100,100,0}, {"Step " #n " lane B",-100,100,0}
    CELL(1), CELL(2), CELL(3), CELL(4), CELL(5), CELL(6), CELL(7), CELL(8),
    CELL(9), CELL(10), CELL(11), CELL(12), CELL(13), CELL(14), CELL(15), CELL(16),
    CELL(17), CELL(18), CELL(19), CELL(20), CELL(21), CELL(22), CELL(23), CELL(24), CELL(25), CELL(26), CELL(27), CELL(28), CELL(29), CELL(30), CELL(31), CELL(32)};
#undef CELL
#undef DIRECT
#undef SHAPES
#undef CORE
static_assert(sizeof(specs) / sizeof(Spec) == Count);
#undef ROUTE
enum StepField { Hit, Shift, Intensity, Duration, Articulation, Probability, Repeats, LaneA, LaneB };
constexpr int cellId(int col, int field = Hit) { return SeqFirst + col * 9 + field; }
using Patch = std::array<float, Count>;
inline constexpr bool integerControl(int i) {
    return i >= SeqEnable || i == CrushBits || i == CrushHold || i == LSteps1 || i == LSteps2 || i == Tune ||
           i == TuneA || i == TuneC || i == RatioA || i == RatioB || i == Tempo || i == Oct || i == Bend;
}
// Native parameter order and factory values from Soundings II.
inline constexpr int TideEchoIIIds[] = {Echo,           TideTime,       TideFeedback,   TideFirst + 0,
                                        TideFirst + 1,  TideFirst + 2,  TideFirst + 3,  Wow,
                                        TideFirst + 4,  TideFirst + 5,  TideFirst + 6,  TideFirst + 7,
                                        TideFirst + 8,  TideFirst + 9,  TideFirst + 10, TideFirst + 11,
                                        TideFirst + 12, TideFirst + 13, TideFirst + 14, TideFirst + 15,
                                        TideFirst + 16, TideFirst + 17, TideFirst + 18, TideFirst + 19,
                                        TideFirst + 20, TideFirst + 21, TideFirst + 22, TideFirst + 23,
                                        TideFirst + 24, TideFirst + 25, TideFirst + 26, TideFirst + 27};
inline constexpr const char *TideEchoIILabels[] = {
    "Mix",       "Time",      "Feedback",  "Offset",   "Low cut",   "High cut", "Drive",      "Motion",
    "Width",     "Duck",      "Mode",      "Model",    "Time sync", "Gate",     "Hold sync",  "Pulse sync",
    "Bass freq", "Bass loss", "Damp freq", "Hi shelf", "Tail diff", "Mod rate", "Early diff", "Flutter",
    "Threshold", "Hold",      "Attack",    "Release",  "Depth",     "Phase",    "Period",     "R ratio"};
inline constexpr const char *TideEchoIITitles[] = {
    "Amber Reel",    "Vocal Slap",     "Glass Bounce",  "Dub Spring",   "Wide Guitars", "Shuffle Keys",
    "Triplet Run",   "Faded Cassette", "After Hours",   "Crystal Rain", "Chopped Dub",  "Gated Throw",
    "Cloud Repeats", "Worn Spool",     "Tube Triplets", "One Beat"};
inline constexpr float TideEchoIIBank[][32] = {
    {26,  375, 39,   0,  120, 7400, 31, 13, 105, 8,   0, 0,  5,   0, 0,   6,
     280, 8,   5500, -7, 0,   0.53, 0,  7,  -42, 180, 3, 85, 100, 0, 500, 100},
    {18,  102, 8,    0,  220, 4800, 45, 6, 82,  12,  0, 0,  0,   0, 0,   6,
     280, 8,   5500, -7, 0,   0.53, 0,  7, -42, 180, 3, 85, 100, 0, 500, 100},
    {28,  250, 47,    0, 130, 16000, 0, 0, 110, 10,  1, 2,  4,   0, 0,   6,
     280, 8,   12000, 0, 0,   0.53,  0, 0, -42, 180, 3, 85, 100, 0, 500, 100},
    {31,  420, 76,   3,  210, 3900, 55, 28, 105, 20,  0, 1,  6,   0, 0,   6,
     280, 8,   5500, -7, 0,   0.53, 0,  7,  -42, 180, 3, 85, 100, 0, 500, 100},
    {23,  26, 12,   0,  150, 9600, 19, 22, 140, 0,   2, 0,  0,   0, 0,   6,
     280, 8,  5500, -7, 0,   0.53, 0,  7,  -42, 180, 3, 85, 100, 0, 500, 75},
    {26,  310, 42,   14, 200, 9000, 22, 8, 118, 18,  2, 0,  4,   0, 0,   6,
     280, 8,   5500, -7, 0,   0.53, 0,  7, -42, 180, 3, 85, 100, 0, 500, 75},
    {20,  180, 38,    0, 290, 13000, 0, 0, 100, 26,  3, 2,  3,   0, 0,   6,
     280, 8,   12000, 0, 0,   0.53,  0, 0, -42, 180, 3, 85, 100, 0, 500, 100},
    {29,  485, 54,   -4, 240, 4400, 65, 57, 94,  0,   2, 1,  0,   0, 0,   6,
     280, 8,   5500, -7, 0,   0.53, 0,  7,  -42, 180, 3, 85, 100, 0, 500, 75},
    {31,  600, 63,   0,  215, 8000, 24, 17, 120, 65,  1, 0,  7,   0, 0,   6,
     280, 8,   5500, -7, 0,   0.53, 0,  7,  -42, 180, 3, 85, 100, 0, 500, 100},
    {35,  700, 68,    0, 300, 18000, 0, 4, 135, 30,  3, 2,  8,   0, 0,   6,
     280, 8,   12000, 0, 0,   0.53,  0, 0, -42, 180, 3, 85, 100, 0, 500, 100},
    {48,  420, 79,   3,  210, 3900, 55, 28, 105, 20,  0, 1,  6,   3, 2,   4,
     280, 8,   5500, -7, 0,   0.53, 0,  7,  -42, 180, 3, 23, 100, 0, 500, 100},
    {42,  250, 47,    0, 130, 16000, 0, 0, 110, 10, 1, 3,  4,   2, 0,   6,
     280, 8,   12000, 0, 0,   0.53,  0, 0, -36, 95, 3, 26, 100, 0, 500, 100},
    {35,  700, 68,    0, 300, 18000, 0,  4, 135, 30,  3, 2,  8,   0, 0,   6,
     280, 8,   12000, 0, 90,  0.24,  78, 0, -42, 180, 3, 85, 100, 0, 500, 134},
    {29,  485, 54,   -4,  240, 4400, 65, 57, 94,  0,   2, 5,  0,   0, 0,   6,
     280, 40,  5500, -14, 20,  0.53, 0,  75, -42, 180, 3, 85, 100, 0, 500, 75},
    {20,  180, 38,    0, 290, 13000, 55, 0, 100, 26,  3, 4,  3,   0, 0,   6,
     280, 8,   12000, 0, 0,   0.53,  36, 0, -42, 180, 3, 85, 100, 0, 500, 66},
    {35,  102, 64,   0,  220, 4800, 45, 6, 82,  12,  0, 0,  0,   1, 6,   6,
     280, 8,   5500, -7, 0,   0.53, 0,  7, -42, 180, 3, 25, 100, 0, 500, 100}};
inline constexpr int MoonHallIIIds[] = {
    Verb,           TideFirst + 28, Size,           MoonPre,        TideFirst + 29, TideFirst + 30, TideFirst + 31,
    TideFirst + 32, TideFirst + 33, TideFirst + 34, TideFirst + 35, TideFirst + 36, TideFirst + 37, TideFirst + 38,
    TideFirst + 39, TideFirst + 40, TideFirst + 41, TideFirst + 42, MoonDamp,       TideFirst + 43, TideFirst + 44,
    TideFirst + 45, TideFirst + 46, TideFirst + 47, TideFirst + 48, TideFirst + 49, TideFirst + 50, TideFirst + 51,
    TideFirst + 52, TideFirst + 53, TideFirst + 54, TideFirst + 55};
inline constexpr const char *MoonHallIILabels[] = {
    "Mix",       "Decay",     "Size",      "Pre-delay", "Low cut",   "High cut", "Early diff", "Motion",
    "Width",     "Duck",      "Mode",      "Model",     "Pre sync",  "Gate",     "Hold sync",  "Pulse sync",
    "Bass freq", "Bass time", "Damp freq", "Hi shelf",  "Late diff", "Mod rate", "Drive",      "Swell",
    "Threshold", "Hold",      "Attack",    "Release",   "Depth",     "Phase",    "Period",     "Reflections"};
inline constexpr const char *MoonHallIITitles[] = {
    "Silk Hall",    "Vocal Plate",   "Studio A",   "Neon Snare",    "Wood Chamber", "Midnight Keys",
    "Glass Atrium", "Stone Choir",   "Slow Orbit", "Infinite Blue", "Gated Snare",  "Pulse Cathedral",
    "Slow Bloom",   "Cassette Room", "Cut Glass",  "Bass Chapel"};
inline constexpr float MoonHallIIBank[][32] = {
    {24,  2.8,  65,   28, 130, 9500, 78, 22, 112, 15,  0, 0,  0,   0, 0,   6,
     280, 1.15, 5500, -7, 72,  0.31, 12, 0,  -42, 180, 3, 85, 100, 0, 500, 18},
    {20,  1.8,  52,   56, 230, 12000, 93, 13, 112, 46,  2, 1,  0,   0, 0,   6,
     280, 1.15, 5500, -7, 72,  0.31,  12, 0,  -42, 180, 3, 85, 100, 0, 500, 18},
    {15,  0.52, 28,    7, 90, 15000, 53, 3, 88,  0,   1, 2,  0,   0, 0,   6,
     280, 1.15, 12000, 0, 72, 0.31,  12, 0, -42, 180, 3, 85, 100, 0, 500, 18},
    {23,  1.22, 42,   16, 260, 7800, 85, 8, 125, 0,   2, 1,  0,   0, 0,   6,
     280, 1.15, 5500, -7, 72,  0.31, 12, 0, -42, 180, 3, 85, 100, 0, 500, 18},
    {18,  1.4,  46,   9,  130, 5800, 66, 6, 95,  5,   1, 0,  0,   0, 0,   6,
     280, 1.15, 5500, -7, 72,  0.31, 12, 0, -42, 180, 3, 85, 100, 0, 500, 18},
    {32,  4.3,  74,   34, 160, 6300, 88, 48, 122, 27,  0, 0,  0,   0, 0,   6,
     280, 1.15, 5500, -7, 72,  0.31, 12, 0,  -42, 180, 3, 85, 100, 0, 500, 18},
    {27,  3.7,  81,    20, 210, 17800, 68, 16, 132, 10,  0, 2,  0,   0, 0,   6,
     280, 1.15, 12000, 0,  72,  0.31,  12, 0,  -42, 180, 3, 85, 100, 0, 500, 18},
    {36,  7.5,  90,   65, 180, 8200, 82, 20, 120, 18,  3, 1,  0,   0, 0,   6,
     280, 1.15, 5500, -7, 72,  0.31, 12, 0,  -42, 180, 3, 85, 100, 0, 500, 18},
    {45,  11,   98,   90, 320, 6700, 95, 74, 145, 24,  3, 0,  0,   0, 0,   6,
     280, 1.15, 5500, -7, 72,  0.31, 12, 0,  -42, 180, 3, 85, 100, 0, 500, 18},
    {52,  21,   100,   120, 280, 11500, 100, 39, 135, 35,  3, 2,  0,   0, 0,   6,
     280, 1.15, 12000, 0,   72,  0.31,  12,  0,  -42, 180, 3, 85, 100, 0, 500, 18},
    {39,  3,    42,   16, 260, 7800, 85, 8, 125, 0,   2, 3,  0,   1, 4,   6,
     280, 1.15, 5500, -7, 72,  0.31, 12, 0, -42, 125, 3, 36, 100, 0, 500, 18},
    {48,  7.5,  90,   65, 180, 8200, 82, 20, 120, 18,  3, 1,  1,   3, 2,   4,
     280, 1.15, 5500, -7, 72,  0.31, 12, 0,  -42, 180, 3, 32, 100, 0, 500, 18},
    {50,  11,   98,   90, 320, 6700, 95, 74,  145, 24,  3, 4,  0,   0, 0,   6,
     280, 1.65, 5500, -7, 98,  0.31, 12, 320, -42, 180, 3, 85, 100, 0, 500, 0},
    {18,  1.4,  46,   9,   130, 5800, 66, 6, 95,  5,   1, 5,  0,   0, 0,   6,
     280, 1.15, 5500, -15, 34,  1.3,  38, 0, -42, 180, 3, 85, 100, 0, 500, 18},
    {27,  3.7,  81,    20, 210, 17800, 68, 16, 132, 10, 0, 2,   2,   2, 0,   6,
     280, 1.15, 12000, 0,  72,  0.31,  12, 0,  -50, 74, 3, 110, 100, 0, 500, 65},
    {24,  4.7,  65,   28,  130, 9500, 78, 22, 112, 15,  0, 0,  0,   0, 0,   6,
     460, 1.85, 3100, -20, 72,  0.31, 12, 0,  -42, 180, 3, 85, 100, 0, 500, 18}};
inline constexpr const char *spaceUnits[] = {
    "%",   " Hz", " Hz", "%",   "%", "%",   "",    "",    "",    "",    "",  "",  " Hz", "%",
    " Hz", " dB", "%",   " Hz", "%", "%",   " dB", " ms", " ms", " ms", "%", "%", " ms", "%",
    " s",  " Hz", " Hz", "%",   "%", "%",   "%",   "",    "",    "",    "",  "",  "",    " Hz",
    " x",  " dB", "%",   " Hz", "%", " ms", " dB", " ms", " ms", " ms", "%", "%", " ms", "%"};

inline float spaceValue(int id, float v) {
    if (id == Echo || id == Verb || id == Size || id == Wow)
        return v * .01f;
    return v;
}
inline float spaceNative(int id, float v) {
    if (id == Echo || id == Verb || id == Size || id == Wow)
        return v * 100;
    return v;
}
inline const char *names[] = {"Copper Keys",  "Velvet Horizon",    "Rubber Bass",  "Midnight Relay",
                              "Glass Garden", "Solstice Brass",    "Dust Circuit", "Northern Lights",
                              "Pulse Engine", "Init - Single Saw", "DJP - Honey",  "PJD - Velvet",
                              "Solar Brass",  "Glass Current",     "Copper Fold",  "Phase Bells"};
inline constexpr int presetCount = sizeof(names) / sizeof(*names);
inline Patch preset(int index) {
    if (index < 0 || index >= presetCount)
        index = 0;
    if (index >= 13) {
        auto p = preset(9);
        p[DigitalBank] = p[OnB] = p[OnL2] = 1;
        p[Fine] = 7;
        p[LevelB] = .75f;
        p[Cut] = 4200;
        p[Env] = 1.3f;
        p[Track] = .26f;
        p[Res] = .27f;
        p[A] = .011f;
        p[D] = .58f;
        p[S] = .52f;
        p[R] = .62f;
        p[FD] = .55f;
        p[DigMod] = .13f;
        p[BusModel] = 1;
        p[HPMode] = 3;
        p[HPCut] = 85;
        p[Gain] = -4;
        if (index == 14) {
            p[DigitalBank] = 0;
            p[BusModel] = 3;
            p[BusAmount] = .21f;
            p[HPMode] = 4;
            p[HPCut] = 105;
            p[HPPeak] = .47f;
            p[HPEnv] = 1.8f;
            p[Cut] = 1100;
            p[WaveB] = 2;
            p[Gain] = -7;
        }
        if (index == 15) {
            p[DigA] = 3;
            p[DigB] = 2;
            p[Tune] = 7;
            p[BusModel] = 2;
            p[BusAmount] = .58f;
            p[HPMode] = 1;
            p[ReturnGain] = .21f;
            p[S] = .05f;
            p[D] = 1.1f;
            p[R] = 1.24f;
            p[Gain] = -2;
        }
        p[Bypass] = 0;
        p[OnVerb] = 1;
        p[Verb] = .2f;
        if (index != 14) {
            p[Echo] = .21f;
            p[OnEcho] = 1;
            p[TideEchoIIIds[10]] = 1;
        }
        return p;
    }
    Patch p{};
    for (int i = 0; i < Count; i++)
        p[i] = specs[i].init;
    auto route = [&](int n, int s, int t, float a) {
        int i = Matrix + n * 3;
        p[i] = s;
        p[i + 1] = t;
        p[i + 2] = a;
    };
    route(0, 6, 0, .44);
    route(1, 2, 2, .035);
    switch (index) {
    case 1:
        p[Model] = 1;
        p[WaveB] = 1;
        p[Fine] = -12;
        p[A] = .65;
        p[R] = 3.6;
        p[FA] = 1.3;
        p[Cut] = 590;
        p[Chorus] = .52;
        p[Verb] = .44;
        p[Size] = .85;
        p[Spread] = .84;
        route(2, 2, 3, .55);
        route(3, 1, 1, .006);
        break;
    case 2:
        p[Mode] = 1;
        p[Glide] = .065;
        p[Cut] = 116;
        p[Env] = 4.6;
        p[Res] = .56;
        p[FD] = .21;
        p[FS] = 0;
        p[Sub] = .54;
        p[WaveB] = 1;
        p[R] = .09;
        p[Drive] = .68;
        p[Dirt] = .23;
        p[Comp] = 4;
        p[Thresh] = -21;
        p[Verb] = p[Chorus] = p[Echo] = 0;
        break;
    case 3:
        p[Arp] = 3;
        p[Gate] = .54;
        p[Cut] = 310;
        p[FD] = .15;
        p[FS] = 0;
        p[Env] = 4;
        p[Res] = .51;
        p[R] = .16;
        p[Delay] = .34;
        p[Phase] = .32;
        p[Swing] = .1;
        route(2, 2, 0, .24);
        route(3, 9, 8, .64);
        break;
    case 4:
        p[WaveA] = 2;
        p[WaveB] = 3;
        p[Tune] = 19;
        p[Model] = 1;
        p[Cut] = 2400;
        p[Sub] = 0;
        p[D] = .7;
        p[S] = .04;
        p[R] = 1.6;
        p[Verb] = .45;
        p[Echo] = .32;
        p[High] = 3;
        break;
    case 5:
        p[Model] = 2;
        p[FA] = .12;
        p[FS] = .49;
        p[FD] = .34;
        p[A] = .05;
        p[Fine] = 15;
        p[Cut] = 530;
        p[Env] = 3.8;
        p[Mid] = 2;
        p[Comp] = 2.5;
        route(2, 7, 1, .11);
        break;
    case 6:
        p[Arp] = 4;
        p[Rate] = 2;
        p[WaveA] = 1;
        p[RatioB] = -1;
        p[Noise] = .11;
        p[Model] = 4;
        p[Res] = .67;
        p[Cut] = 420;
        p[Echo] = .38;
        p[Wow] = .84;
        p[Dirt] = .28;
        p[Verb] = .32;
        route(2, 9, 0, .45);
        break;
    case 7:
        p[Model] = 5;
        p[Cut] = 180;
        p[Env] = 1.7;
        p[A] = 1.4;
        p[FA] = 2;
        p[R] = 5;
        p[Phase] = .5;
        p[Verb] = .55;
        p[Size] = .9;
        p[RatioB] = 1;
        route(2, 2, 8, .6);
        break;
    case 8:
        p[Arp] = 1;
        p[WaveA] = p[WaveB] = 1;
        p[Width] = .29;
        p[Cut] = 485;
        p[Res] = .64;
        p[R] = .11;
        p[Delay] = .28;
        p[Low] = 2;
        route(2, 2, 3, .42);
        route(3, 5, 0, .27);
        break;
    case 9:
        p[Blend] = p[Sub] = p[Noise] = p[Drift] = p[Chorus] = p[Verb] = p[Echo] = p[Drive] = p[Env] = p[Res] = 0;
        p[Cut] = 16000;
        p[Matrix] = p[Matrix + 3] = 0;
        break;
    }
    if (index == 1 || index == 8) {
        p[CoreA] = 1;
        p[CoreB] = 3;
        p[LevelC] = 0;
        p[Mixer] = 1;
        p[StyleA] = p[StyleF] = 1;
        p[WaveA] = 0;
        p[WaveB] = 1;
        p[Model] = 1;
        p[Direct + 27] = .26;
        p[Sub] = .33;
        p[Width] = .37;
    }
    if (index == 5 || index == 3 || index == 4) {
        p[CoreA] = p[CoreB] = 2;
        p[Mixer] = 2;
        p[StyleA] = p[StyleF] = 2;
        p[LevelC] = 0;
    }
    if (index == 5) {
        p[WaveA] = 8;
        p[WaveB] = 0;
        p[Direct + 19] = .14;
        p[Delay1] = .5;
    }
    if (index == 3) {
        p[Hard] = 1;
        p[RatioA] = 1;
        p[FM] = .055;
        p[Direct + 8] = 5;
        p[Model] = 2;
    }
    if (index == 2) {
        p[WaveC] = 0;
        p[LevelC] = .36;
        p[Loop] = .17;
        p[WaveA] = 4;
    }
    if (index == 6) {
        p[CoreA] = 2;
        p[CoreB] = 1;
        p[FilterFM] = .18;
        p[Color] = 1;
    }
    if (index == 9) {
        p[LevelC] = p[Variation] = 0;
        p[Mixer] = 3;
    }
    constexpr float trim[] = {-1, -2, 4, 5, 5, 0, 5, -2, 0, -4, -3, 0, 0};
    p[Gain] = trim[index];
    // Store playable settings even for sections that start switched off.
    p[Bank] = index == 1 || index == 8 ? 2 : index == 3 || index == 5 || index == 4 ? 3 : index == 6 ? 0 : 1;
    if (index == 10 || index == 11) {
        p[Bank] = index == 10 ? 1 : 3;
        p[Mixer] = 1;
        p[Model] = index == 10 ? 2 : 0;
        p[JHP] = 1;
        p[WaveA] = index == 10 ? 4 : 8;
        p[WaveB] = index == 10 ? 0 : 2;
        p[LevelC] = index == 10 ? .24f : 0;
        p[Cut] = index == 10 ? 540 : 680;
        p[Res] = .43;
        p[PVel] = 1.3;
        p[Fine] = -11;
        p[FA] = .085;
        p[FD] = .72;
        p[A] = index == 10 ? .016 : .16;
        p[R] = 1.05;
        p[Drive] = .49;
        p[StyleA] = 2;
        p[StyleF] = 1;
        p[FM] = index == 11 ? .022 : 0;
        p[Chorus] = .26;
        p[Verb] = .21;
    }
    if (!p[Arp]) {
        p[OnArp] = 0;
        p[Arp] = 1;
    }
    auto park = [&](int power, int level, float initial) {
        if (!p[level]) {
            p[power] = 0;
            p[level] = initial;
        }
    };
    park(OnC, LevelC, .4f);
    park(OnDirt, Dirt, .22f);
    park(OnChorus, Chorus, .3f);
    park(OnPhase, Phase, .34f);
    park(OnDelay, Delay, .25f);
    park(OnEcho, Echo, .22f);
    park(OnVerb, Verb, .24f);
    if (p[Comp] == 1) {
        p[OnComp] = 0;
        p[Comp] = 3;
        p[Thresh] = -24;
    }
    if (!p[Low] && !p[Mid] && !p[High])
        p[OnEQ] = 0;
    if (index == 9) {
        p[OnB] = p[OnC] = p[OnSub] = p[OnNoise] = p[OnDirect] = p[OnMatrix] = p[OnL1] = p[OnL2] = 0;
        p[Blend] = .5;
        p[LevelA] = 1;
        p[LevelB] = .65;
        p[LevelC] = .4;
        p[WaveB] = 1;
        p[Fine] = 0;
        p[Sub] = .32;
        p[Noise] = .07;
        p[A] = .003;
        p[D] = .25;
        p[S] = 1;
        p[R] = .12;
        p[FA] = .005;
        p[FD] = .36;
        p[FS] = 0;
        p[FR] = .2;
        p[Track] = p[Spread] = p[Vel] = 0;
        p[Bypass] = 1;
        p[Gain] = -3;
        p[Cut] = 18000;
        for (int i = Matrix; i < Fx; i++)
            p[i] = 0;
    }
    if (index == 12) {
        // Solar Brass. A single audible saw per card, with B and C parked.
        p = preset(9);
        p[Mixer] = 0;
        p[Blend] = .36f;
        p[WaveB] = 2;
        p[Fine] = 4;
        p[TuneC] = 12;
        p[FineC] = -5;
        p[WaveC] = 0;
        p[OnNoise] = 1;
        p[Color] = 1;
        p[Noise] = .15f;
        p[Loop] = .39f;
        p[StackMode] = 1;
        p[PairTune] = 2;
        p[PairPan] = .8f;
        p[Variation] = .1f;
        p[Scatter] = .35f;
        p[Wander] = .18f;
        p[Cascade] = 1;
        p[Cut] = 108;
        p[Res] = .17f;
        p[Drive] = .33f;
        p[Track] = .5f;
        p[A] = .006f;
        p[D] = .65f;
        p[S] = .3f;
        p[R] = .46f;
        p[FA] = .012f;
        p[FD] = .37f;
        p[FS] = 0;
        p[FR] = .58f;
        p[FilterVel] = .6f;
        p[FilterKey] = .34f;
        p[SquareDepth] = 10;
        p[LagTime] = .012f;
        p[AddDepth] = 26.f / 12;
        p[EnvGain] = -.22f;
        p[Touch] = .42f;
        p[Shape1] = p[Shape2] = p[OnL1] = p[OnL2] = p[Retrig] = 1;
        p[L1] = 6.06f;
        p[L2] = 1;
        p[Direct + 24] = .03f;
        p[OnDirect] = 1;
        p[Glide] = .008f;
        p[Gain] = -1;
    }
    p[EchoEngine] = p[VerbEngine] = 1;
    p[EnvTiming] = 1;
    return p;
}
inline float sat(float x) {
    x = clamp(x, -3.f, 3.f);
    return x * (27 + x * x) / (27 + 9 * x * x);
}
inline float wrap(float x) {
    return x - std::floor(x);
}
inline float blep(float x, float dt) {
    if (x < dt) {
        x = x / dt - 1;
        return -x * x;
    }
    if (x > 1 - dt) {
        x = (x - 1) / dt + 1;
        return x * x;
    }
    return 0;
}
inline float osc(float x, float dt, int w, float pw) {
    switch (w) {
    case 0:
        return 2 * x - 1 - blep(x, dt);
    case 1:
        return .74f * ((x < pw ? 2.f : 0.f) - 2 * pw + blep(x, dt) - blep(wrap(x - pw), dt));
    case 2:
        return 1 - 4 * std::abs(x - .5f);
    default:
        return std::sin(float(tau) * x);
    }
}
// Timer reset, transistor ramp shaping and triangle-core folding use distinct paths.
inline float timerStep(float dt, float rate) {
    float clock = dt * rate < 60 ? 1e6f : (dt * rate > 1800 ? 4e6f : 2e6f);
    return clock / (rate * clamp(std::round(clock / (dt * rate)), 1.f, 65535.f));
}
inline float source(int core, int w, float t, float dt, float pw, float bias) {
    // Render only the waveforms used by this switch position.
    auto triangle = [&] {
        float tri = osc(t, dt, 2, pw);
        if (core == 0)
            return sat(1.04f * tri + .036f * bias) * 1.19f - .032f * bias;
        return core == 1 ? tri : tri * .94f;
    };
    auto saw = [&] {
        if (core == 0) {
            float ramp = osc(t, dt, 0, pw);
            return ramp + .066f * (.3333f - ramp * ramp);
        }
        if (core == 1)
            return osc(t, dt, 0, pw) * (.99f + .012f * bias);
        float tri = osc(t, dt, 2, pw);
        float folded = t < .5f ? .5f * (tri - 1) : .5f * (1 - tri);
        return folded - blep(t, dt) + .019f * (1 - std::abs(tri)) - .0095f;
    };
    auto pulse = [&] {
        float width = w == 5 ? .5f : w == 6 ? .33333f : w == 7 ? .16f : pw;
        if (core == 1)
            return osc(t, dt, 1, clamp(1 - width, .05f, .95f)) * (-.94f);
        float wave = osc(t, dt, 1, width);
        return core == 0 ? sat(1.6f * wave + .06f) * .92f : wave * 1.08f;
    };
    switch (w) {
    case 0: return saw();
    case 2: return triangle();
    case 3: return osc(t, dt, 3, pw);
    case 4: return .67f * triangle() + .54f * saw();
    case 8: return .71f * (saw() + pulse());
    case 9: return -saw();
    default: return pulse();
    }
}
struct Envelope {
    float y = 0;
    int stage = 0;
    // Normalized segment curves. The three models share endpoints, not slopes.
    double phase = 0;
    float origin = 0;
    int segment = -1;
    void trigger() {
        stage = 1;
        segment = -1;
    }
    static float curve(int stage, int style, float t) {
        if (t <= 0 || t >= 1)
            return stage == 1 ? clamp(t, 0.f, 1.f) : 1 - clamp(t, 0.f, 1.f);
        if (stage == 1) {
            if (style == 1)
                return t * t;
            if (style == 2)
                return t * (1.3f - .3f * t);
            return 1.05f * (1 - std::exp(-3.044522438f * t));
        }
        // Truncated exponentials with a continuous final value.
        if (stage == 0)
            return style == 1   ? (1 - t) * (1 - t) * (1 - t) * (1 - t)
                   : style == 2 ? (std::exp(-4 * t) - .018315639f) * 1.01865736f
                                : (std::exp(-6 * t) - .002478752f) * 1.00248491f;
        return style == 1   ? (1 - t) * (1 - t)
               : style == 2 ? (std::exp(-2 * t) - .13533528f) * 1.15651764f
                            : (std::exp(-3 * t) - .049787068f) * 1.05239570f;
    }
    float calibrated(const float *c, int style, float speed) {
        if (stage == 0 && y == 0)
            return 0;
        if (segment != stage) {
            segment = stage;
            phase = 0;
            origin = y;
        }
        if (stage == 2 && phase >= 1)
            return y = c[2];
        phase += double(c[stage == 1 ? 0 : stage == 2 ? 1 : 3]) * speed;
        if (phase >= .9999998) {
            phase = 1;
            if (stage == 1) {
                stage = 2;
                return y = 1;
            }
            return y = stage == 2 ? c[2] : 0.f;
        }
        float k = curve(stage, style, float(phase));
        if (stage == 1)
            return y = origin + (1 - origin) * k;
        float end = stage == 2 ? c[2] : 0.f;
        return y = end + (origin - end) * k;
    }
    float tick(const float *c, int style, float tolerance) {
        segment = -1;
        float target = style == 0 ? 1.05f : style == 1 ? 1.53f : 1.19f;
        float speed = style == 0 ? 1 : style == 1 ? 2.84f : 1.64f;
        if (stage == 1) {
            y += std::min(1.f, c[0] * speed * tolerance) * (target - y);
            if (y >= 1) {
                y = 1;
                stage = 2;
            }
        } else if (stage == 2)
            y += std::min(1.f, c[1] * tolerance * (style == 2 ? 1.33f : 1.f)) * (c[2] - y);
        else {
            y -= y * std::min(1.f, c[3] * tolerance * (style == 1 ? .82f : 1.f));
            if (y < .00002f)
                y = 0;
        }
        return style == 1 ? y * y : style == 2 ? y * (1.3f - .3f * y) : y;
    }
};
struct Filter {
    float z[4]{}, ic1 = 0, ic2 = 0;
    float tick(float x, float g, float q, int type, float tol = 0, int tap = 0) {
        if (type >= 3) {
            float k = 2 - .1f - 1.84f * q;
            float v = (ic1 + g * (sat(x) - ic2)) / (1 + g * (g + k)), l = ic2 + g * v;
            ic1 = 2 * v - ic1;
            ic2 = 2 * l - ic2;
            return (type == 3 ? l : type == 4 ? v : sat(x) - k * v - l) * (1 - .45f * q);
        }
        // TPT states. Predict the feedback using the small-signal poles, then
        // correct the implicit input using the local gain of the nonlinear stages.
        float a = g / (1 + g), b = 1 - a, k = (type == 0 ? 4.24f : type == 1 ? 4.38f : 4.13f) * q;
        float pred = b * (z[3] + a * (z[2] + a * (z[1] + a * z[0])));
        float input = x * (type == 1 ? 1 + .65f * k : type == 2 ? 1 + .18f * k : 1.f);
        float v = (input - k * pred) / (1 + k * a * a * a * a), y = 0, next[4];
        for (int n = 0; n < 3; n++) {
            float jac = 1;
            if (type == 0) {
                // Ladder current is the difference of two saturated node voltages.
                float current = sat(v);
                jac = 1 - current * current;
                for (int j = 0; j < 4; j++) {
                    float h = g * (1 + tol * (j % 2 ? .036f : -.029f));
                    y = z[j] + h / (1 + h) * (current - sat(z[j]));
                    float u = sat(y), inv = 1 / (1 + h * (1 - u * u));
                    y += (z[j] + h * (current - u) - y) * inv;
                    current = sat(y);
                    next[j] = 2 * y - z[j];
                    jac *= h * inv * (j == 3 ? 1 : 1 - current * current);
                }
            } else {
                y = v;
                for (int j = 0; j < 4; j++) {
                    float h = g * (1 + tol * (j % 2 ? .052f : -.047f));
                    float d = (y - z[j]) / (1 + h), u;
                    if (type == 1) {
                        // OTA limits the differential error, not each absolute node.
                        u = sat(.49f * d);
                        d = u / .49f;
                        jac *= h * (1 - u * u) / (1 + h);
                    } else {
                        // Asymmetric gain-cell term creates even harmonics.
                        u = sat(.33f * d);
                        d = u * (1 + .077f * u) / .33f;
                        jac *= h * (1 - u * u) * (1 + .154f * u) / (1 + h);
                    }
                    y = z[j] + h * d;
                    next[j] = 2 * y - z[j];
                }
            }
            // With no resonance the predicted input is already exact.
            if (k == 0 || n == 2)
                break;
            float err = type == 1 ? .65f * x - y : -y;
            float scale = type == 1 ? 1.5f : type == 2 ? .83f : 0.f;
            float fb = scale ? sat(err * scale) : 0.f;
            v += (x + k * (scale ? fb / scale : err) + (type == 2 ? .18f * k * x : 0) - v) /
                 (1 + k * jac * (1 - fb * fb));
        }
        // Take intermediate pole outputs before committing the trapezoidal state.
        if (tap && type < 2) {
            float one = .5f * (next[0] + z[0]), two = .5f * (next[1] + z[1]);
            if (tap == 1)
                y = two;
            else if (tap == 2)
                y = 2 * (one - two);
            else
                y = sat(x) - 2 * one + two;
        }
        for (int j = 0; j < 4; j++)
            z[j] = next[j];
        return y;
    }
};
// Solve the four-pole feedback loop in the current oversample. Each
// trapezoidal integrator adds a small, level-dependent loss.
struct CascadeFilter {
    float z[4]{};
    float tick(float x, float g, float q, float mismatch, float rough, bool half) {
        float a[4], memory = 0, product = 1;
        for (int i = 0; i < 4; i++) {
            float h = g * (1 + mismatch * (i % 2 ? .037f : -.025f));
            a[i] = h / (1 + h);
            memory += (1 - a[i]) * (z[i] - memory);
            product *= a[i];
        }
        float k = 4.06f * q, drive = .58f + 1.7f * rough;
        float input = x * (1 + .35f * k), v = (input - k * memory) / (1 + k * product);
        float y[4];
        for (int pass = 0; pass < 2; pass++) {
            float prev = sat(v * drive) / drive;
            for (int i = 0; i < 4; i++) {
                float d = prev - z[i], scale = .13f + .56f * rough;
                y[i] = z[i] + a[i] * sat(d * scale) / scale;
                prev = y[i];
            }
            if (k == 0 || pass == 1)
                break;
            v += (input - k * y[3] - v) / (1 + k * product);
        }
        for (int i = 0; i < 4; i++)
            z[i] = 2 * y[i] - z[i];
        return y[half ? 1 : 3];
    }
};
// Two independent digital oscillators. The center saw runs on the
// main phase so the sub divider and pitch modulation stay in sync.
struct DigitalOsc {
    float side[4]{.17f, .39f, .61f, .83f};
    float tick(int mode, float x, float dt, float shape) {
        float phase = float(tau) * x;
        switch (mode) {
        case 0: {
            constexpr float spread[] = {-1, -.43f, .38f, .97f};
            float sum = osc(x, dt, 0, .5f);
            for (int i = 0; i < 4; i++) {
                float d = dt * (1 + .032f * shape * shape * spread[i]);
                sum += shape * osc(wrap(x + side[i]), d, 0, .5f);
                side[i] = wrap(side[i] + (d - dt));
            }
            return sum / std::sqrt(1 + 4 * shape * shape);
        }
        case 1: {
            float split = .5f - .44f * shape;
            return std::sin(float(tau) * .5f * (x < split ? x / split : 1 + (x - split) / (1 - split)));
        }
        case 2: {
            float sum = std::sin(phase);
            for (int k = 2; k <= 8 && dt * k < .48f; k++)
                sum += std::sin(phase * k) * clamp(shape * 7 + 2 - k, 0.f, 1.f) / k;
            return .76f * sum;
        }
        case 3:
            return std::sin(phase + 5 * shape * std::sin(2 * phase) * clamp((.25f - dt) * 6, 0.f, 1.f));
        default:
            return osc(x, dt, 1, .06f + .88f * shape);
        }
    }
};
struct HighPassStage {
    float band = 0, low = 0;
    float tick(float x, float g, float damping, int bite) {
        if (bite)
            x = sat(x * (bite == 1 ? 1.45f : 2.3f));
        float v = (band + g * (x - low)) / (1 + g * (g + damping));
        float l = low + g * v;
        band = 2 * v - band;
        low = 2 * l - low;
        float high = x - l - damping * v;
        return bite ? sat(high + (bite == 1 ? .16f : -.22f) * v) : high;
    }
};
// Per-voice auxiliary envelope. Only note triggers restart it, including
// mono Retrigger but excluding overlapping notes in Legato mode.
struct AuxEnvelope {
    enum Stage { Attack, Decay, Sustain, Release, Idle } stage = Idle;
    double phase = 0;
    float level = 0, releaseStart = 0;
    void trigger() {
        phase = level = 0;
        stage = Attack;
    }
    void release(const Patch &p) {
        if (stage == Idle || stage == Release) return;
        // Old one-shots finish even when the key is released during decay.
        if (p[AuxRelease] == 0 && p[AuxSustain] == 0) return;
        releaseStart = level;
        phase = 0;
        stage = Release;
    }
    float tick(const Patch &p, float sr) {
        if (stage == Attack) {
            if (p[PitchAttack] > 0 && phase < 1.0 - 1.e-10) {
                level = float(phase);
                phase += 1000.0 / (sr * double(p[PitchAttack]));
                return level;
            }
            phase = 0;
            stage = Decay;
        }
        if (stage == Decay || stage == Release) {
            const bool tail = stage == Release;
            const float ms = p[tail ? AuxRelease : PitchDecay];
            if (phase < 1.0 - 1.e-10 && ms > 0) {
                float t = float(phase), remaining = 1 - t;
                phase += 1000.0 / (sr * double(ms));
                float shaped = p[PitchCurve] >= 0 ? remaining * remaining * remaining : 1 - t * t * t;
                float gain = remaining + std::abs(p[PitchCurve]) * (shaped - remaining);
                level = tail ? releaseStart * gain : p[AuxSustain] + (1 - p[AuxSustain]) * gain;
                return level;
            }
            stage = tail ? Idle : Sustain;
        }
        return level = stage == Sustain ? p[AuxSustain] : 0;
    }
};

// Preserve the first three menu indices from the former Pitch Mod control.
inline int secondPitchSource(int index) {
    constexpr int order[] = {1, 4, 5, 0, 2, 3, 6};
    return order[index];
}

inline float modulationWave(int shape, float x, float held) {
    switch (shape) {
        case 0: return std::sin(float(tau) * x);
        case 1: return 1 - 4 * std::abs(x - .5f);
        case 2: return 2 * x - 1;
        case 3: return x < .5f ? 1 : -1;
        default: return held;
    }
}

inline float thirdRate(const Patch &p, float tempo) {
    return cycleRate(int(p[Clock3]),p[Rate3],tempo);
}

// Smooth value noise. Octaves share the same beat grid, with independent knots.
// Integer cycle counters avoid losing fractional phase during long notes.
struct Chaos {
    uint32_t cycle = 0;
    float filtered = 0;
    bool fresh = true;
    static float knot(uint32_t x) {
        x ^= x >> 16;
        x *= 0x7feb352du;
        x ^= x >> 15;
        x *= 0x846ca68bu;
        x ^= x >> 16;
        return float(x >> 8) / 8388608.f - 1;
    }
    static float noise(uint32_t index,float u,uint32_t seed) {
        uint32_t i=index+seed;
        float a=knot(i), b=knot(i+1);
        return a+(b-a)*(u*u*(3-2*u));
    }
    float tick(uint32_t n,float phase,int j,float detail,float smooth,float step) {
        uint32_t seed=0x9e3779b9u*(j+1);
        float slow=noise(n,phase,seed);
        float fine=noise(3*n+uint32_t(phase*3),wrap(phase*3),seed+777);
        float fast=noise(7*n+uint32_t(phase*7),wrap(phase*7),seed+1511);
        float target=slow+detail*(.42f*(fine-slow)+.24f*(fast-slow));
        // Smoothing is measured as a fraction of the current beat or free cycle.
        float k=step/(step+.26f*smooth*smooth);
        filtered=fresh ? target : filtered+k*(target-filtered);
        fresh=false;
        return filtered;
    }
};
struct Member {
    float bend=0, pressure=0, slide=0;
    int key=-1;
    float velocity=0;
    bool down=false;
};
struct Voice {
    int channel=0;
    float memberPitch=0,memberPressure=0,memberSlide=0;
    AuxEnvelope aux;
    Chaos chaos[3];
    float phase3 = 0, hold3 = 0;
    // Separate S&H sequence keeps the noise and oscillator calibration streams intact.
    uint32_t random3 = 1;
    void sampleThird() {
        random3 = random3 * 1664525u + 1013904223u;
        hold3 = float(random3 >> 8) / 8388608.f - 1;
    }
    float monitor[4]{};
    DigitalOsc digital[2];
    HighPassStage highPass;
    int lastHP = 0;
    float returned = 0;
    CascadeFilter cascade;
    float side = 0, lagEnv = 0, wander[3]{}, goal[3]{};
    int countdown = 0;
    bool on = false;
    int note = 0;
    uint64_t age = 0;
    float busLow = 0, deepSub = 0, pc = 0, pink[3]{}, smooth[2]{}, ms = 0, prev = 0, hp = 0, lag[3]{},
          syncTail = 0, div[3]{}, slew[2]{};
    float velocity = 0, random = 0, pitch = 0, pa = 0, pb = 0, ps = 0, slow = 0, lfo[2]{}, hold[2]{}, fade = 0;
    bool needsEnvelopeUpdate = true;
    float rates[2][4]{}, speed[2]{};
    Envelope amp, filter;
    Filter f;
};
#include "Effects.h"
struct Engine {
    Patch p = preset(0), target = p;
    Effects fx;
    Voice voices[12]{};
    Member members[17]{};
    int noteChannel[128]{}, arpChannel=0, zone=0;
    bool isMember(int ch) const {
        return zone && ch>0 && ch<=16 && ch != (zone%2 ? 1 : 16);
    }
    float memberRange() const {return zone<=2?48.f:zone<=4?24.f:12.f;}
    float ramp[OnMaster - OnA + 1]{}, rack = 1;
    float controllerPitch = 0, inputGain = 1, outputGain = 1;
    float sr = 44100, host = 0, wheel = 0, pressure = 0, bend = 0, coeff[8]{}, lastPitch = 60;
    uint32_t seed = 45193;
    uint64_t counter = 0;
    float held[128]{}, keys[128]{};
    uint64_t order[128]{};
    bool pedal = false, hasPitch = false;
    int step = 0, playing = -1, previous = 0;
    PatternClock seq;
    double until = 0, off = 0;
    float rnd() {
        seed = seed * 1664525u + 1013904223u;
        return float(seed >> 8) / 8388608 - 1;
    }
    void prepare(float fs) {
        sr = fs;
        fx.init(sr);
        panic();
        syncPatch();
    }
    void syncPatch() {
        p = target;
        for (int i = OnA; i <= OnMaster; i++)
            ramp[i - OnA] = p[i];
        rack = 1 - p[Bypass];
        configurePatch();
        previous = voiceModeKey();
    }
    void panic() {
        std::fill_n(members,17,Member{});
        std::fill_n(noteChannel,128,0);
        arpChannel=0;
        fx.clearSpace();
        for (auto &v : voices)
            v = Voice{};
        std::fill_n(held, 128, 0);
        std::fill_n(keys, 128, 0);
        step = 0;
        playing = -1;
        until = 0;
        seq = {};
        pedal = hasPitch = false;
        controllerPitch = wheel = pressure = bend = 0;
    }
    void release(int n,int ch=-1) {
        for (auto &v : voices)
            if (v.on && v.note == n && (ch<0||v.channel==ch)) {
                v.on = false;
                v.amp.stage = v.filter.stage = 0;
                v.aux.release(p);
            }
    }
    void start(int n, float vel, int ch=0) {
        const bool overlap = std::any_of(std::begin(voices),std::end(voices),[](const Voice &v){return v.on;});
        const bool slide = p[Glide] && hasPitch && (!p[GlideMode] || overlap);
        int stride = p[StackMode] ? 2 : 1;
        Voice *ptr = &voices[0];
        if (!p[Mode])
            for (int slot = 0; slot < 12; slot += stride) {
                auto &v = voices[slot];
                if (!v.on && !v.amp.y) {
                    ptr = &v;
                    break;
                }
                if ((ptr->on && !v.on) || (ptr->on == v.on && ptr->age > v.age))
                    ptr = &v;
            }
        for (int layer = 0; layer < stride; layer++) {
            auto &v = ptr[layer];
            bool connected = p[Mode] && v.on;
            bool legato = connected && !p[MonoTrigger];
            float from = connected ? v.pitch : lastPitch;
            if (!v.amp.y && !connected) {
                v = Voice{};
                v.pa = .5f + .499f * rnd();
                v.pb = .5f + .499f * rnd();
                v.pc = .5f + .49f * rnd();
                v.div[0] = v.pa * .5f;
                v.div[1] = v.pb * .5f;
                v.div[2] = v.pc * .5f;
                v.slow = .5f + .499f * rnd();
            }
            v.side = stride == 1 ? 0 : layer ? 1 : -1;
            if (!legato && p[PhaseLock]) {
                v.pa *= 1 - p[PhaseLock];
                v.pb *= 1 - p[PhaseLock];
                v.pc *= 1 - p[PhaseLock];
                v.div[0] = v.pa * .5f;
                v.div[1] = v.pb * .5f;
                v.div[2] = v.pc * .5f;
            }
            v.ms = 0;
            v.channel=ch;
            v.memberPressure=members[ch].pressure;
            v.memberSlide=members[ch].slide;
            v.memberPitch=members[ch].bend*memberRange()+v.memberPressure*p[PressurePitch];
            v.note = n;
            v.velocity = vel;
            v.needsEnvelopeUpdate = true;
            v.age = ++counter;
            v.random = rnd();
            v.on = true;
            v.pitch = slide ? from : n;
            if (!legato) {
                v.aux.trigger();
                v.phase3 = wrap(p[Phase3]);
                v.chaos[2] = {};
                v.random3 = uint32_t(v.age) * 2654435761u;
                v.sampleThird();
                v.amp.trigger();
                v.filter.trigger();
            }

            for (int j = 0; j < 2; j++) {
                int reset = p[LReset1 + j];

                int sync = p[Clock1 + j];
                float rate = sync ? (p[Sync] && host > 0 ? host : p[Tempo]) / (60 * cycleBeats[sync]) : p[L1 + 2 * j];
                float start = reset == 3                                ? .5f + .499f * rnd()
                              : reset == 2 || (reset == 0 && p[Retrig]) ? 0
                                                                        : wrap(float(clockSamples / sr) * rate);
                v.lfo[j] = wrap(start + p[LPhase1 + j]);
                v.chaos[j] = {};
                if (reset == 3) v.chaos[j].cycle = uint32_t(v.age)*11939u;
                else if (reset == 1 || (!reset && !p[Retrig]))
                    v.chaos[j].cycle = uint32_t(double(clockSamples) * rate / sr + p[LPhase1+j]);
                if (reset >= 2)
                    v.slew[j] = 0;
                v.hold[j] = rnd();
            }
        }
        lastPitch = n;
        hasPitch = true;
    }
    bool preferred(int n,int current) const {
        if(current<0)return true;
        return p[NotePriority]==1?n<current:p[NotePriority]==2?n>current:order[n]>order[current];
    }
    void resetSequence() {
        if(playing>=0) release(playing);
        playing=-1;
        step=0;
        until=off=0;
        seq={};
    }
    void note(int n, float vel, int ch=0) {
        if (n < 0 || n > 127)
            return;
        if(!isMember(ch))ch=0;
        if(ch){
            auto &m=members[ch];
            if(vel>0){
                if(m.key>=0 && m.key!=n) note(m.key,0,ch);
                m.key=n;
                m.velocity=vel;
                m.down=true;
            }else{
                if(m.key!=n)return;
                m.down=false;
                if(pedal)return;
                m.key=-1;
                if(!p[Arp]&&!p[Mode])release(n,ch);
                for(int k=1;k<=16;k++)if(members[k].key==n){
                    noteChannel[n]=k;
                    keys[n]=held[n]=members[k].velocity;
                    if(p[Mode]&&!p[Arp]&&voices[0].channel==ch) start(n,held[n],k);
                    return;
                }
            }
        }
        if (vel > 0) {
            noteChannel[n]=ch;
            if (p[Arp] && p[Latch] && std::none_of(keys, keys + 128, [](float k) { return k > 0; }))
            {
                std::fill_n(held, 128, 0);
                if(p[SeqEnable])resetSequence();
            }
            keys[n] = held[n] = vel;
            order[n] = ++counter;
            if (!p[Arp]) {
                if (!p[Mode])
                    release(n,ch);
                else if(voices[0].on && n!=voices[0].note && !preferred(n,voices[0].note))return;
                start(n, vel,ch);
            }
        } else {
            keys[n] = 0;
            if (pedal || (p[Arp] && p[Latch]))
                return;
            held[n] = 0;
            if(p[Arp]&&p[SeqEnable]&&std::none_of(held,held+128,[](float x){return x>0;}))resetSequence();
            if (!p[Arp]) {
                if (p[Mode] && voices[0].note == n) {
                    int best = -1;
                    for (int i = 0; i < 128; i++)
                        if (held[i] && preferred(i,best))
                            best = i;
                    if (best >= 0) {
                        start(best, held[best],noteChannel[best]);
                        return;
                    }
                }
                release(n);
            }
        }
    }
    void sustain(bool down) {
        pedal = down;
        if(!down && zone)
            for(int k=1;k<=16;k++)if(members[k].key>=0&&!members[k].down)note(members[k].key,0,k);
        if (!down)
            for (int i = 0; i < 128; i++)
                if (!keys[i] && held[i])
                    note(i, 0);
    }
    uint64_t clockSamples = 0;
    float freePhase3 = 0;
    uint32_t freeSeed3 = 1, freeCycle3 = 0;
    int voiceModeKey() const {
        return 256 * int(p[Arp] && p[SeqEnable]) + int(p[Arp]) + 8 * int(p[Mode]) + 16 * int(p[Latch]) + 32 * int(p[StackMode])
               + 64 * int(p[Mode]) * int(p[NotePriority]);
    }
    void configurePatch() {
        if(zone!=int(p[MpeZone])){
            zone=int(p[MpeZone]);
            panic();
        }
        if (!p[OnArp])
            p[Arp] = 0;
        fx.configure(p);
        inputGain = std::exp2(p[Trim] / 6.0206f);
        outputGain = std::exp2(p[Gain] / 6.0206f);
        for (auto &v : voices)
            v.needsEnvelopeUpdate = true;
        for (int j = 0; j < 8; j++)
            coeff[j] = j % 4 == 2     ? p[A + j]
                       : p[EnvTiming] ? 1.f / (sr * p[A + j])
                                      : 1 - std::exp(-(j % 4 == 3 ? 6.f : 3.f) / (sr * p[A + j]));
        for (int j = 0; j < 2; j++)
            if (!p[StyleA + j] && p[DReleaseA + j]) {
                float tail = p[DReleaseA + j] == 1 ? p[D + j * 4] : .012f;
                coeff[j * 4 + 3] = p[EnvTiming] ? 1.f / (sr * tail) : 1 - std::exp(-6.f / (sr * tail));
            }
    }
    void update() {
        const float smoothing = 1 - std::exp(-16.f / (.012f * sr));
        // Step cells are discrete and only read at the next boundary.
        for (int i = 0; i < SeqFirst; i++) {
            // Tempo is entered as an integer but slews continuously in the engine.
            bool discrete = specs[i].options || (i != Tempo && integerControl(i));
            p[i] = discrete ? target[i] : p[i] + (target[i] - p[i]) * smoothing;
        }
        configurePatch();
        int state = voiceModeKey();
        if (previous != state) {
            for (auto &v : voices) {
                v.on = false;
                v.amp.stage = v.filter.stage = 0;
                v.aux.release(p);
            }
            playing = -1;
            step = 0;
            until = 0;
            seq = {};
            previous = state;
            int newest=-1;
            for (int i = 0; i < 128; i++) {
                if (!pedal)
                    held[i] = keys[i];
                if (held[i] && !p[Arp]) {
                    if (!p[Mode]) start(i,held[i],noteChannel[i]);
                    else if(preferred(i,newest)) newest=i;
                }
            }
            if(newest>=0) start(newest,held[newest],noteChannel[newest]);
        }
    }
    void triggerStep() {
        if (playing >= 0) release(playing);
        playing = seq.note;
        start(playing, seq.velocity,arpChannel);
        off = seq.tie && !seq.repeats ? std::numeric_limits<double>::infinity() : seq.gate;
    }
    void sequenceStep(int note, float velocity, double len) {
        std::copy(target.begin()+SeqFirst,target.end(),p.begin()+SeqFirst);
        constexpr double times[] = {.25, .5, 1, 1.5, 2, 3, 4};
        int size = int(p[SeqLength]);
        seq.cursor = step % size;
        for(int j=0;j<2;j++){
            int length=int(p[SeqLoopA+j]);
            seq.position[j]=length?step%length:seq.cursor;
            seq.aim[j]=.01f*p[cellId(seq.position[j],LaneA+j)];
        }
        int i = cellId(seq.cursor);
        len *= times[int(p[i + Duration])];
        until = step++ == 0 ? len : until + len;
        seq.repeats = 0;
        if (p[i] == 1 || !seq.passes(p[i + Probability])) {
            if (playing >= 0) release(playing);
            playing = -1;
            return;
        }
        seq.tie = p[cellId((seq.cursor + 1) % size)] == 2;
        if (p[i] == 2) {
            off = seq.tie ? std::numeric_limits<double>::infinity() : len;
            return;
        }
        seq.schedule(len,int(p[i+Repeats]),p[Gate]*.01f*p[i+Articulation],seq.tie);
        seq.velocity = std::min(1.f, velocity * .01f * p[i + Intensity]);
        seq.note = scaleNote(note, int(p[i + Shift]), int(p[SeqRoot]), int(p[SeqScale]));
        triggerStep();
    }
    void arp(float tempo) {
        if (playing >= 0 && --off <= 0) {
            release(playing);
            playing = -1;
        }
        if (--until > 0) {
            if (seq.repeatDue()) {
                triggerStep();
            }
            return;
        }
        int notes[128], count = 0;
        for (int i = 0; i < 128; i++)
            if (held[i])
                notes[count++] = i;
        if (!count) {
            if (playing >= 0) release(playing);
            playing = -1;
            seq = {};
            step = 0;
            until = 0;
            return;
        }
        if (p[Arp] == 5)
            std::sort(notes, notes + count, [&](int a, int b) { return order[a] < order[b]; });
        int size = count * int(p[Oct]), k = step % size;
        if (p[Arp] == 2)
            k = size - 1 - k;
        if (p[Arp] == 3 && size > 1)
            k = size - 1 - std::abs(step % (2 * size - 2) - (size - 1));
        if (p[Arp] == 4)
            k = std::min(size - 1, int((rnd() + 1) * .5f * size));
        int base = notes[k % count];
        arpChannel=noteChannel[base];
        double len = sr * 60 / tempo * arpBeats[int(p[Rate])] * (1 + (step % 2 ? -1 : 1) * p[Swing]);
        if (p[SeqEnable])
            return sequenceStep(base + 12 * (k / count), held[base], len);
        playing = base + 12 * (k / count);
        while (playing > 127)
            playing -= 12;
        start(playing, held[base],arpChannel);
        until = step == 0 ? len : until + len;
        off = len * p[Gate];
        step++;
    }
    float history[2][15]{};
    int head = 0;
    float mapping(int k, float velocity, float position) const {
        return velocity * p[VelocityMap + k] + position * p[KeyMap + k];
    }
    // ADSR mappings depend on the patch, voice calibration, note and velocity.
    void updateVoiceRates(Voice &v, float tol, float velocity, float position) const {
        for (int j = 0; j < 2; ++j) {
            float speed = j ? 1 - .19f * tol : 1 + .16f * tol;
            if (j && p[FilterKey])
                speed *= std::exp2(p[FilterKey] * (v.note - 60) / 12.f);
            if (p[StyleA + j] == 1)
                speed *= std::exp2(p[JKeyA + j] * (v.note - 60) / 24.f);
            v.speed[j] = speed;
            for (int k = 0; k < 4; ++k) {
                float delta = mapping(6 + j * 4 + k, velocity, position);
                float original = coeff[j * 4 + k];
                v.rates[j][k] = k == 2 ? clamp(original + delta, 0.f, 1.f)
                                : delta == 0 ? original
                                : original * std::exp2(clamp(-3 * delta, -4.f, 4.f));
            }
        }
        v.needsEnvelopeUpdate = false;
    }
    void render(float *out) {
        if (!(clockSamples++ % 16))
            update();
        float tempo = p[Sync] && host > 0 ? clamp(host, 40.f, 400.f) : p[Tempo];
        const float step3 = thirdRate(p, tempo) / sr;
        const float global3 = freePhase3;
        const uint32_t globalCycle = freeCycle3;
        freePhase3 += step3;
        if (freePhase3 >= 1) {
            freePhase3 -= 1;
            ++freeCycle3;
            freeSeed3 = freeSeed3 * 1664525u + 1013904223u;
        }
        if (p[Arp])
            arp(tempo);
        if (seq.cursor >= 0)
            for (int j = 0; j < 2; ++j)
                seq.lane[j] += (seq.aim[j] - seq.lane[j]) * (500.f / sr);
        // Ramp audio switches over five milliseconds, preserving the underlying amounts.
        float stepSize = 200.f / sr;
        // Smooth 7-bit CC1 and channel pressure without changing existing modulation routes.
        controllerPitch += (pressure * p[PressurePitch] + wheel * p[WheelPitch] - controllerPitch) * stepSize;
        for (int i = OnA; i <= OnMaster; i++) {
            if (i == OnArp || i == OnDirect || i == OnMatrix)
                continue;
            auto &r = ramp[i - OnA];
            r += clamp(target[i] - r, -stepSize, stepSize);
            p[i] = r;
        }
        rack += clamp(1 - target[Bypass] - rack, -stepSize, stepSize);
        p[Bypass] = 1 - rack;
        float sum[2][2]{};
        for (auto &v : voices) {
            if (!v.on && !v.amp.y)
                continue;
            if(v.on&&v.channel){
                auto &m=members[v.channel];
                v.memberPitch+=(m.bend*memberRange()+m.pressure*p[PressurePitch]-v.memberPitch)*stepSize;
                v.memberPressure+=(m.pressure-v.memberPressure)*stepSize;
                v.memberSlide+=(m.slide-v.memberSlide)*stepSize;
            }
            float touch=std::min(1.f,pressure+v.memberPressure);
            int index = int(&v - voices);
            float bias = std::sin(47.3f * (index + 1)), tol = p[Variation] * bias;
            // Two bipolar performance sources per voice. MIDI 64 and middle C are neutral.
            float velocity = (v.velocity - 64.f / 127.f) * (127.f / 63.f);
            float position = clamp((v.note - 60) / 24.f, -1.f, 1.f);
            auto mapped = [&](int k) { return mapping(k, velocity, position); };
            if (v.needsEnvelopeUpdate)
                updateVoiceRates(v, tol, velocity, position);
            auto contour = [&](Envelope &c, int j) {
                int style = p[StyleA + j];
                float y = p[EnvTiming] ? c.calibrated(v.rates[j], style, v.speed[j])
                                       : c.tick(v.rates[j], style, v.speed[j]);
                if (style == 2)
                    y *= 1 + p[PVelA + j] * (v.velocity - 1);
                return y;
            };
            float amp = contour(v.amp, 0), env = contour(v.filter, 1);
            env *= 1 + p[FilterVel] * (v.velocity - 1);
            v.lagEnv += (env * env - v.lagEnv) / (1 + sr * p[LagTime]);
            v.ms += 1 / sr;
            float mod[11]{},
                src[] = {0, 0, 0, env, amp, v.velocity, wheel, touch, (v.note - 60) / 60.f, v.random, 0, 0, 0, 0};
            for (int j = 0; j < 2; j++) {
                float x = v.lfo[j];
                src[j + 1] = modulationWave(int(p[Shape1 + 2 * j]), x, v.hold[j]);
                float &cv = src[j + 1];
                if (p[Type1+j] == 3) {
                    auto &chaos=v.chaos[j];
                    cv=chaos.tick(chaos.cycle,x,j,p[Detail1+j],p[Smooth1+j],
                        cycleRate(int(p[Clock1+j]),p[L1+2*j],tempo)/sr);
                }
                if (p[Type1 + j] == 1)
                    cv = std::round(cv * p[LSteps1 + j]) / p[LSteps1 + j];
                if (p[Type1 + j] == 2) {
                    v.slew[j] += (cv - v.slew[j]) * std::min(1.f, 1 / (p[LSlew1 + j] * sr));
                    cv = v.slew[j];
                }
                cv *= p[OnL1 + j] * std::min(1.f, v.ms / (.000001f + p[Delay1 + j]));
                v.monitor[j] = cv;
            }
            mod[7] = mapped(0) + touch*p[PressureLevel];
            mod[0] = mapped(1) * .8f;
            mod[5] = mapped(2);
            mod[6] = mapped(3);
            mod[3] = mapped(4);
            mod[8] = mapped(5);
            src[10] = src[1] + p[CrossL] * (src[2] - src[1]);
            // Solo a single enabled oscillator at full depth. Preserve existing matrix blend behavior.
            const float env3 = src[12] = v.monitor[3] = v.aux.tick(p, sr);
            const float phase = p[Reset3] ? wrap(v.phase3) : wrap(global3 + p[Phase3]);
            const float held = p[Reset3] ? v.hold3 : float(freeSeed3 >> 8) / 8388608.f - 1;
            const float third = p[Wave3] == 5
                ? v.chaos[2].tick(p[Reset3] ? v.chaos[2].cycle : globalCycle + uint32_t(global3+p[Phase3]),
                    phase,2,p[Detail3],p[Smooth3],step3)
                : modulationWave(int(p[Wave3]), phase, held);
            src[13] = v.monitor[2] = third *
                std::min(1.f, v.ms / (.000001f + p[Fade3]));
            v.phase3 += step3;
            if (v.phase3 >= 1) {
                v.phase3 -= 1;
                ++v.chaos[2].cycle;
                v.sampleThird();
            }
            const float sources[] = {!p[OnL2] ? src[1] : !p[OnL1] ? src[2] : src[10],
                                     src[1], src[2], amp, env, env3, src[13]};
            auto route=[&](int amount){
                return sources[int(p[PitchRoute+amount-MixPitch])] * p[amount];
            };
            mod[3] += route(MixWidth);
            mod[7] += route(MixLevel);
            mod[8] += route(MixPan);
            src[11] = amp + p[CrossE] * (env - amp);
            float direct[8]{};
            if (p[OnDirect])
                for (int row = 0; row < 6; row++) {
                    constexpr int signals[] = {4, 3, 1, 2, 12, 13};
                    float f = src[signals[row]];
                    int base = row < 4 ? Direct + row * 8 : AuxDirect + (row - 4) * 8;
                    for (int col = 0; col < 8; col++)
                        direct[col] += p[base + col] * f;
                }
            if (seq.cursor >= 0)
                for (int j = 0; j < 2; ++j)
                    mod[int(p[SeqDestA + j])] += seq.lane[j];
            if (p[OnMatrix])
                for (int j = Matrix; j < Fx; j += 3)
                    mod[int(p[j + 1])] += src[int(p[j])] * p[j + 2];
            for (int j = 0; j < 2; j++) {
                float &x = v.lfo[j];

                int mode = p[Clock1 + j];
                float wobble = !p[Type1 + j] && p[LWander1 + j]
                                   ? 1 + .18f * p[LWander1 + j] * std::sin(float(tau) * (v.slow + j * .37f))
                                   : 1.f;
                x += wobble * (mode ? tempo / (60 * cycleBeats[mode]) : p[L1 + 2 * j]) *
                     (j ? 1.f : std::exp2(clamp(mod[9] * 3, -5.f, 5.f))) / sr;
                if (x >= 1) {
                    x -= 1;
                    ++v.chaos[j].cycle;
                    v.hold[j] = rnd();
                }
            }
            v.pitch += (v.note - v.pitch) * std::min(1.f, 4.f / (1 + sr * p[Glide]));
            v.slow = wrap(v.slow + (.119f + .007f * index) / sr);
            float drift = std::sin(float(tau) * v.slow);
            int model = int(p[Model]), ca = p[CoreA], cb = p[CoreB], cc = p[CoreC];
            // Append overrides so old normalized bank/mixer automation remains valid.
            int bank = p[DigitalBank] ? 4 : int(p[Bank]);
            int mix = p[BusModel] ? 3 + int(p[BusModel]) : int(p[Mixer]);
            if (bank == 4)
                ca = cb = 0;
            if (bank == 1)
                ca = cb = cc = 0;
            if (bank == 2) {
                ca = 1;
                cb = 3;
            }
            if (bank == 3)
                ca = cb = 2;
            bool dual = bank == 3 || bank == 0;
            // Common pitch bus, in semitones, before per-oscillator tuning.
            float pitch = v.pitch + bend * p[Bend] + v.side * p[PairTune] * .01f +
                          src[1] * (p[Vib] * .65f + touch * p[Touch] + wheel * p[WheelVib]) + mod[1] * 12;
            pitch += p[PitchEnv] * sources[int(p[PitchCRoute])];
            pitch += route(MixPitch);
            pitch += velocity * p[VelocityPitch] + position * p[KeyPitch] + controllerPitch + v.memberPitch;
            pitch += p[PitchDepth] * sources[secondPitchSource(int(p[PitchSource]))];
            float base = 220 / sr * std::exp2((pitch - 69) / 12);
            // Fixed card calibration plus independent, slowly moving VCO offsets.
            if (p[Wander] && --v.countdown <= 0) {
                for (auto &t : v.goal)
                    t = rnd();
                v.countdown = int(sr * (.56f + .29f * rnd()));
            }
            auto offset = [&](int j) {
                v.wander[j] += (v.goal[j] - v.wander[j]) * (4 / sr);
                constexpr float trims[3][8] = {{0, -.056f, -.029f, .1f, .1f, -.049f, -.058f, .007f},
                                               {.51f, 1, .28f, .21f, .64f, .59f, 0, .76f},
                                               {-1, -.19f, -.1f, -.71f, -.58f, 0, -.82f, -.6f}};
                return .25f * p[Scatter] * trims[j][index % 8] + .12f * p[Wander] * v.wander[j];
            };
            auto increment = [&](int core, float semi, float wobble) {
                float d = clamp(base * std::exp2((semi + (core == 1 ? 0 : p[Drift] * wobble + .066f * tol)) / 12),
                                .000001f, .44f);
                return core == 1 ? timerStep(d, 2 * sr) : d;
            };
            float da = increment(ca,
                                 (bank == 2 ? (p[JRange] - 1) * 12 : p[RatioA] * 12 + p[TuneA] + p[FineA] * .01f) +
                                     direct[0] + offset(0),
                                 .109f * drift + .036f * bias);
            float db =
                cb == 3 ? da
                        : increment(cb, p[RatioB] * 12 + p[Tune] + p[Fine] * .01f + mod[2] + direct[1] + offset(1),
                                    .08f * v.random - .143f * drift);
            if (bank == 3 && p[PTwo])
                db /= 128;
            float dc = increment(cc, p[TuneC] + p[FineC] * .01f + direct[2] + offset(2),
                                 .17f * std::cos(float(tau) * v.slow));
            float pw = clamp(p[Width] + .44f * (mod[3] + direct[3]), .04f, .96f),
                  blend = clamp(p[Blend] + mod[4], 0.f, 1.f);
            if (bank == 2 && p[JPwm])
                pw = clamp(pw + .42f * p[JDepth] * src[int(p[JPwm])], .05f, .95f);
            float key = (v.note - 60) / 12.f, tracking = p[Follow] ? p[Follow] / 3 : p[Track];
            float oct = (model == 1 && p[JPol] ? -1 : 1) * p[Env] * env +
                        (model == 2 ? p[PVel] * (v.velocity - .5f) : 0) + tracking * key + 5 * mod[0] + direct[4] +
                        tol * (.115f + .018f * key) + p[Drift] * .044f * drift;
            oct += p[SquareDepth] * v.lagEnv + p[AddDepth] * (amp + wheel);
            oct += route(MixCut);
            oct += touch*p[PressureCut]+wheel*p[WheelCut]+3.f*v.memberSlide;
            float fc = p[Cut] * std::exp2(clamp(oct, -14.f, 14.f));
            float q = clamp(p[Res] + mod[5] + direct[5] + .014f * tol, 0.f, 1.f),
                  drive = std::exp2(3.3f * clamp(p[Drive] + mod[6], 0.f, 1.f) - .75f);
            float pan = clamp(p[Pan] + v.side * p[PairPan] + p[Spread] * v.random + mod[8], -1.f, 1.f);
            float level = .37f * amp * (1 + p[Vel] * (v.velocity - 1)) * clamp(1 + mod[7], 0.f, 2.f) /
                          std::sqrt(1 + .29f * drive);
            level *= (v.side ? .70710678f : 1.f) * (1 + p[EnvGain] * env);
            float left = level * std::sqrt(1 - pan), right = level * std::sqrt(1 + pan);
            int hpMode = int(p[HPMode]);
            if (v.lastHP != hpMode) {
                v.highPass = {};
                v.returned = 0;
                v.lastHP = hpMode;
            }
            int bite = hpMode == 4 ? 1 + int(p[HPRev]) : 0;
            float hpG =
                hpMode >= 2
                    ? std::tan(float(tau * .25) * clamp(p[HPCut] * std::exp2(p[HPEnv] * env) / sr, .00015f, .43f))
                    : 0;
            float damping = 1.5f - (bite ? 1.39f : 1.19f) * p[HPPeak];
            const bool filterFM = dual && p[FilterFM];
            auto filterCoefficient = [&](float cutoff) {
                return std::tan(float(tau * .25) * clamp(cutoff / sr, .0003f, .43f));
            };
            const float fixedG = filterFM ? 0.f : filterCoefficient(fc);
            for (int j = 0; j < 2; j++) {
                float c = bank >= 2 ? 0 : source(cc, p[WaveC], v.pc, dc, p[PwC], v.random);
                float shapeMod = p[DigMod] * src[2] + .44f * (mod[3] + direct[3]);
                float b = p[OnB] *
                          (bank == 4 ? v.digital[1].tick(p[DigB], v.pb, db, clamp(p[ShapeB] + shapeMod, 0.f, 1.f))
                                     : source(cb == 3 ? ca : cb, bank == 2 ? 1 : p[WaveB], cb == 3 ? v.pa : v.pb,
                                              db, pw, -bias));
                float delta = std::min(.45f, da * std::exp2(dual        ? 2 * p[FM] * b
                                                            : bank == 1 ? 2 * p[DFm] * c * p[OnC]
                                                                        : 0.f));
                float width = clamp(pw + (dual ? .42f * b * p[PWM] : 0.f), .04f, .96f);
                float a = bank == 4
                              ? v.digital[0].tick(p[DigA], v.pa, delta, clamp(p[ShapeA] + shapeMod, 0.f, 1.f))
                              : source(ca, bank == 2 ? 0 : p[WaveA], v.pa, delta, width, bias) + v.syncTail;
                v.syncTail = 0;

                float steps[] = {delta, db, dc};
                for (int l = 0; l < 3; l++)
                    v.div[l] = wrap(v.div[l] + .5f * steps[l]);
                v.pa = wrap(v.pa + delta);
                v.pb = wrap(v.pb + db);
                v.pc = wrap(v.pc + dc);
                if (dual && p[OnB] && p[Hard] && cb != 3 && v.pb < db) {
                    float part = v.pb / db, edge = wrap(v.pa - part * delta);
                    float jump = source(ca, p[WaveA], 0, .000001f, width, bias) -
                                 source(ca, p[WaveA], edge, delta, width, bias);
                    a += .5f * jump * part * part;
                    v.syncTail = -.5f * jump * (1 - part) * (1 - part);
                    v.pa = part * delta;
                }
                v.deepSub = wrap(v.deepSub + .25f * delta);
                int sub = bank == 2 ? 0 : bank >= 3 && p[SubSrc] == 2 ? 1 : int(p[SubSrc]);
                if (sub == 1 && cb == 3)
                    sub = 0;
                float subwave =
                    osc(v.div[sub], steps[sub] * .5f, p[SubForm] == 1 ? 3 : 1, p[SubForm] == 2 ? .26f : .5f);
                if (bank == 2 && p[JSub])
                    subwave = osc(v.deepSub, .25f * delta, 1, .5f);
                float noise = rnd();
                v.pink[0] = .99765f * v.pink[0] + noise * .099046f;
                v.pink[1] = .963f * v.pink[1] + noise * .2965164f;
                v.pink[2] = .57f * v.pink[2] + noise * 1.0526913f;
                if (p[Color] == 1)
                    noise = .33f * (v.pink[0] + v.pink[1] + v.pink[2] + noise * .1848f);
                if (p[Color] == 2)
                    noise = v.pink[0] * .52f;
                float aux = p[OnSub] * clamp(p[Sub] + direct[6], 0.f, 1.f) * subwave +
                            p[OnNoise] * noise * clamp(p[Noise] + direct[7] + mod[10], 0.f, 1.f);
                float rawB = b;
                a *= p[OnA] * 1.25f * p[LevelA] * (1 - blend);
                b *= 1.25f * p[LevelB] * blend;
                c *= p[OnC] * p[LevelC];
                float x =
                    (a + b + c + aux) * inputGain + (mix == 0 || (bank == 0 && mix <= 3) ? v.prev * p[Loop] : 0.f);
                if (hpMode == 1)
                    x += p[ReturnGain] * .95f * v.returned;
                if (mix == 4) {
                    float k = 1 + 5 * p[BusAmount], bias = .21f * p[BusAmount];
                    x = (sat(k * x + bias) - sat(bias)) / std::sqrt(k);
                }
                if (mix == 5)
                    x += p[BusAmount] * (3 * a * b - a - b) * inputGain;
                if (mix == 6) {
                    float z = (1 + 5 * p[BusAmount]) * x;
                    float folded = 1 - std::abs(4 * wrap((z + 1) * .25f) - 2);
                    x += p[BusAmount] * (folded - x);
                }
                if (mix == 0)
                    x = (sat(x * 1.17f + .064f) - sat(.064f)) * .92f;
                if (mix == 1) {
                    v.lag[0] += (1 - std::exp(-52000.f / sr)) * (x - v.lag[0]);
                    x = 1.43f * sat(v.lag[0] * .7f);
                }
                if (mix == 1) {
                    int hp = int(p[JHP]);
                    float hz[] = {90, 110, 90, 220, 480};
                    v.busLow += (1 - std::exp(-float(tau * .5) * hz[hp] / sr)) * (x - v.busLow);
                    if (hp)
                        x += hp == 1 ? .56f * v.busLow : -v.busLow;
                }
                if (mix == 2) {
                    float color = 1 + 4 * p[PSat];
                    x += ((sat(color * a) + sat(color * b) + sat(color * c)) / std::sqrt(color) - a - b - c) *
                         inputGain;
                }
                v.hp += std::min(.1f, (mix == 0 ? 53.f : mix == 1 ? 29.f : 18.f) / sr) * (x - v.hp);
                x -= v.hp;
                if (hpMode >= 3)
                    x = v.highPass.tick(x, hpG, damping, bite);
                float g = filterFM ? filterCoefficient(fc * std::exp2(clamp(4 * p[FilterFM] * rawB, -6.f, 6.f)))
                                   : fixedG;
                float y = model == 0 && p[Cascade]
                              ? v.cascade.tick(x * drive, g, q, tol, p[Grit], p[DSlope])
                              : v.f.tick(x * drive, g, q, model, tol, model == 0 ? p[DSlope] : p[JMode]);
                v.prev = p[OnFilter] * sat(y);
                y = x + p[OnFilter] * (y - x);
                if (hpMode == 2)
                    y = v.highPass.tick(y, hpG, damping, 0);
                if (hpMode == 1)
                    v.returned = sat(y);
                sum[j][0] += y * left;
                sum[j][1] += y * right;
            }
        }
        // Half-band FIR decimation after the nonlinear voice path.
        for (int j = 0; j < 2; j++) {
            for (int i = 0; i < 2; i++)
                history[i][head] = sum[j][i];
            head = (head + 1) % 15;
        }
        for (int i = 0; i < 2; i++) {
            auto h = [&](int j) { return history[i][(head + j) % 15]; };
            out[i] = .5f * h(7) + .3077f * (h(6) + h(8)) - .0761f * (h(4) + h(10)) + .0194f * (h(2) + h(12)) -
                     .001f * (h(0) + h(14));
        }
        fx.tick(out, p, tempo);
        for (int i = 0; i < 2; i++)
            out[i] = sat(out[i] * outputGain);
    }
};
} // namespace ember
