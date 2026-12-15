#include "PluginEditor.h"
#include "PanelGeometry.h"
#include "Cartridges.h"
#include "BinaryData.h"

namespace g = friiz::geometry;
using friiz::VoiceData;

namespace
{
    juce::Rectangle<float> rect (const std::array<float, 4>& r) { return { r[0], r[1], r[2], r[3] }; }
    constexpr int lowestNote = 36;   // C1: the 61 keys go C1..C6
    constexpr std::array<int, 7> whiteSteps { 0, 2, 4, 5, 7, 9, 11 };
    const char* const noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const juce::String nameChars (" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.,'&/!?+*#()");
    constexpr int numTrayItems = friiz::numRomCartridges + 1;   // the ROMs and "your own .syx"

    juce::String num (int v) { return "= " + juce::String (v); }
    juce::String onOff (int v) { return v != 0 ? "ON" : "OFF"; }

    // Break point 0..99: A-1 .. C8 (39 = C3, middle C).
    juce::String breakPointName (int bp)
    {
        const int n = bp + 9;
        return juce::String (noteNames[n % 12]) + juce::String (n / 12 - 1);
    }
    // Key transpose 0..48: C1 .. C5 (24 = C3, no transposition).
    juce::String transposeName (int t) { return juce::String (noteNames[t % 12]) + juce::String (t / 12 + 1); }

    juce::String frequencyText (const friiz::OperatorData& o)
    {
        if (o.fixedFrequency)
        {
            const double hz = std::pow (10.0, o.coarse & 3) * std::pow (10.0, o.fine / 100.0);
            const int decimals = hz < 10.0 ? 3 : hz < 100.0 ? 2 : hz < 1000.0 ? 1 : 0;
            return "FIXED " + juce::String (hz, decimals) + "Hz";
        }
        const double r = (o.coarse == 0 ? 0.5 : (double) o.coarse) * (1.0 + o.fine / 100.0);
        return "RATIO " + juce::String (r, 2);
    }

    juce::String assignText (int a)
    {
        return juce::String ("ASSIGN ") + ((a & 1) ? "P " : "- ") + ((a & 2) ? "A " : "- ") + ((a & 4) ? "E" : "-");
    }

    float ease (float x) { x = juce::jlimit (0.0f, 1.0f, x); return x * x * (3.0f - 2.0f * x); }
    float easeOut (float x) { x = juce::jlimit (0.0f, 1.0f, x); return 1.0f - (1.0f - x) * (1.0f - x); }
    double nowSeconds() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

    juce::String cartridgeTitle (int cartridge, const juce::String& fileName)
    {
        if (juce::isPositiveAndBelow (cartridge, friiz::numRomCartridges))
            return friiz::romCartridges()[(size_t) cartridge].title;
        return fileName;
    }
}

FriizEditor::FriizEditor (FriizProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    panel = juce::ImageCache::getFromMemory (BinaryData::panel_jpg, BinaryData::panel_jpgSize);
    cartridgeImage = juce::ImageCache::getFromMemory (BinaryData::cartridge_png, BinaryData::cartridge_pngSize);
    lcdFont = juce::Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize);
    labelFont = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);

    // Black keys follow C, D, F, G and A.
    int b = 0;
    for (int i = 0; i < 35 && b < (int) g::blackKeys.size(); ++i)
        if (i % 7 != 2 && i % 7 != 6)
            blackNotes[(size_t) b++] = whiteNote (i) + 1;

    shownCartridge = processor.getCartridge();
    shownTitle = cartridgeTitle (shownCartridge, processor.getCartridgeName());

    constrainer.setFixedAspectRatio (g::width / g::height);
    constrainer.setSizeLimits (760, (int) (760 * g::height / g::width), 2280, (int) (2280 * g::height / g::width));
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (1216, (int) std::round (1216 * g::height / g::width));
    startTimerHz (30);
}

FriizEditor::~FriizEditor() { stopTimer(); }

int FriizEditor::whiteNote (int i) const
{
    return lowestNote + 12 * (i / 7) + whiteSteps[(size_t) (i % 7)];
}

juce::Point<float> FriizEditor::toPanel (juce::Point<float> p) const
{
    const float s = (float) getWidth() / g::width;
    return p / s;
}

juce::Rectangle<float> FriizEditor::toScreen (juce::Rectangle<float> r) const
{
    const float s = (float) getWidth() / g::width;
    return { r.getX() * s, r.getY() * s, r.getWidth() * s, r.getHeight() * s };
}

void FriizEditor::resized() {}

void FriizEditor::timerCallback()
{
    if (anim.kind != Animation::Kind::none)
    {
        if (nowSeconds() - anim.start >= anim.length) finishAnimation();
    }
    else if (processor.getCartridge() != shownCartridge)
    {
        // The host restored a project with another cartridge.
        shownCartridge = processor.getCartridge();
        shownTitle = cartridgeTitle (shownCartridge, processor.getCartridgeName());
    }
    const int hz = anim.kind != Animation::Kind::none ? 60 : 30;
    if (getTimerInterval() != 1000 / hz) startTimerHz (hz);
    repaint();
}

void FriizEditor::showMessage (const juce::String& line1, const juce::String& line2)
{
    messageLine1 = line1;
    messageLine2 = line2;
    messageUntil = juce::Time::getMillisecondCounter() + 2500;
}

// ---------------------------------------------------------------------------- parameters
FriizEditor::Param FriizEditor::editParam (int b, int sub) const
{
    const auto v = processor.getEditBuffer();
    const int opi = selectedOp;
    const auto& o = v.op[(size_t) opi];
    const juce::String opTag = "OP" + juce::String (opi + 1) + " ";
    auto* proc = &processor;
    auto voiceSetter = [proc] (std::function<void (VoiceData&, int)> f)
    {
        return [proc, f] (int x) { proc->editVoice ([&] (VoiceData& vd) { f (vd, x); }); };
    };
    auto opSetter = [proc, opi] (std::function<void (friiz::OperatorData&, int)> f)
    {
        return [proc, opi, f] (int x) { proc->editVoice ([&] (VoiceData& vd) { f (vd.op[(size_t) opi], x); }); };
    };

    Param p;
    p.show = num;
    switch (b)
    {
        case 0: case 1: case 2: case 3: case 4: case 5:
        {
            const uint8_t mask = processor.getOperatorMask();
            p.line1 = "OPERATOR ON/OFF";
            p.max = 1;
            p.value = (mask >> b) & 1;
            p.show = [mask] (int) { juce::String s; for (int i = 0; i < 6; ++i) s << (((mask >> i) & 1) ? juce::String (i + 1) : juce::String ("-")) << " "; return s.trimEnd(); };
            p.set = [proc, b] (int x) { auto m = proc->getOperatorMask(); m = (uint8_t) (x ? (m | (1 << b)) : (m & ~(1 << b))); proc->setOperatorMask (m); };
            break;
        }
        case 6:  p.line1 = "ALGORITHM"; p.min = 1; p.max = 32; p.value = v.algorithm + 1;
                 p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.algorithm = (uint8_t) (x - 1); }); break;
        case 7:  p.line1 = "FEEDBACK"; p.max = 7; p.value = v.feedback;
                 p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.feedback = (uint8_t) x; }); break;
        case 8:
        {
            static const char* waves[6] = { "TRIANGLE", "SAW DOWN", "SAW UP", "SQUARE", "SINE", "SAMPLE/HOLD" };
            p.line1 = "LFO WAVE"; p.max = 5; p.value = v.lfoWave;
            p.show = [] (int x) { return juce::String (waves[juce::jlimit (0, 5, x)]); };
            p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.lfoWave = (uint8_t) x; }); break;
        }
        case 9:  p.line1 = "LFO SPEED"; p.max = 99; p.value = v.lfoSpeed;
                 p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.lfoSpeed = (uint8_t) x; }); break;
        case 10: p.line1 = "LFO DELAY"; p.max = 99; p.value = v.lfoDelay;
                 p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.lfoDelay = (uint8_t) x; }); break;
        case 11: p.line1 = "LFO PM DEPTH"; p.max = 99; p.value = v.lfoPitchDepth;
                 p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.lfoPitchDepth = (uint8_t) x; }); break;
        case 12: p.line1 = "LFO AM DEPTH"; p.max = 99; p.value = v.lfoAmpDepth;
                 p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.lfoAmpDepth = (uint8_t) x; }); break;
        case 13: p.line1 = "LFO KEY SYNC"; p.max = 1; p.value = v.lfoKeySync; p.show = onOff;
                 p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.lfoKeySync = (uint8_t) x; }); break;
        case 14: p.line1 = "P MOD SENS"; p.max = 7; p.value = v.pitchModSens;
                 p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.pitchModSens = (uint8_t) x; }); break;
        case 15: p.line1 = opTag + "A MOD SENS"; p.max = 3; p.value = o.ampModSens;
                 p.set = opSetter ([] (friiz::OperatorData& od, int x) { od.ampModSens = (uint8_t) x; }); break;
        case 16:
            if (sub % 2 == 0)
            {
                p.line1 = opTag + "OSC MODE"; p.max = 1; p.value = o.fixedFrequency;
                p.show = [] (int x) { return juce::String (x ? "FIXED (Hz)" : "RATIO"); };
                p.set = opSetter ([] (friiz::OperatorData& od, int x) { od.fixedFrequency = (uint8_t) x; });
            }
            else
            {
                p.line1 = "OSC KEY SYNC"; p.max = 1; p.value = v.oscKeySync; p.show = onOff;
                p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.oscKeySync = (uint8_t) x; });
            }
            break;
        case 17: p.line1 = opTag + "F COARSE"; p.max = 31; p.value = o.coarse;
                 p.show = [o] (int x) { auto c = o; c.coarse = (uint8_t) x; return frequencyText (c); };
                 p.set = opSetter ([] (friiz::OperatorData& od, int x) { od.coarse = (uint8_t) x; }); break;
        case 18: p.line1 = opTag + "F FINE"; p.max = 99; p.value = o.fine;
                 p.show = [o] (int x) { auto c = o; c.fine = (uint8_t) x; return frequencyText (c); };
                 p.set = opSetter ([] (friiz::OperatorData& od, int x) { od.fine = (uint8_t) x; }); break;
        case 19: p.line1 = opTag + "DETUNE"; p.max = 14; p.value = o.detune;
                 p.show = [] (int x) { return "= " + juce::String (x > 7 ? "+" : "") + juce::String (x - 7); };
                 p.set = opSetter ([] (friiz::OperatorData& od, int x) { od.detune = (uint8_t) x; }); break;
        case 20: { const int i = sub % 4; p.line1 = opTag + "EG RATE " + juce::String (i + 1); p.max = 99; p.value = o.rate[(size_t) i];
                 p.set = opSetter ([i] (friiz::OperatorData& od, int x) { od.rate[(size_t) i] = (uint8_t) x; }); break; }
        case 21: { const int i = sub % 4; p.line1 = opTag + "EG LEVEL " + juce::String (i + 1); p.max = 99; p.value = o.level[(size_t) i];
                 p.set = opSetter ([i] (friiz::OperatorData& od, int x) { od.level[(size_t) i] = (uint8_t) x; }); break; }
        case 22: p.line1 = opTag + "BREAK POINT"; p.max = 99; p.value = o.breakPoint;
                 p.show = [] (int x) { return "= " + breakPointName (x); };
                 p.set = opSetter ([] (friiz::OperatorData& od, int x) { od.breakPoint = (uint8_t) x; }); break;
        case 23:
        {
            static const char* curves[4] = { "-LIN", "-EXP", "+EXP", "+LIN" };
            const bool right = sub % 2 == 1;
            p.line1 = opTag + (right ? "R CURVE" : "L CURVE"); p.max = 3; p.value = right ? o.rightCurve : o.leftCurve;
            p.show = [] (int x) { return "= " + juce::String (curves[juce::jlimit (0, 3, x)]); };
            p.set = opSetter ([right] (friiz::OperatorData& od, int x) { (right ? od.rightCurve : od.leftCurve) = (uint8_t) x; });
            break;
        }
        case 24:
        {
            const bool right = sub % 2 == 1;
            p.line1 = opTag + (right ? "R DEPTH" : "L DEPTH"); p.max = 99; p.value = right ? o.rightDepth : o.leftDepth;
            p.set = opSetter ([right] (friiz::OperatorData& od, int x) { (right ? od.rightDepth : od.leftDepth) = (uint8_t) x; });
            break;
        }
        case 25: p.line1 = opTag + "RATE SCALING"; p.max = 7; p.value = o.rateScaling;
                 p.set = opSetter ([] (friiz::OperatorData& od, int x) { od.rateScaling = (uint8_t) x; }); break;
        case 26: p.line1 = opTag + "OUTPUT LEVEL"; p.max = 99; p.value = o.outputLevel;
                 p.set = opSetter ([] (friiz::OperatorData& od, int x) { od.outputLevel = (uint8_t) x; }); break;
        case 27: p.line1 = opTag + "KEY VELOCITY"; p.max = 7; p.value = o.velocitySens;
                 p.set = opSetter ([] (friiz::OperatorData& od, int x) { od.velocitySens = (uint8_t) x; }); break;
        case 28: { const int i = sub % 4; p.line1 = "PITCH EG RATE " + juce::String (i + 1); p.max = 99; p.value = v.pitchRate[(size_t) i];
                 p.set = voiceSetter ([i] (VoiceData& vd, int x) { vd.pitchRate[(size_t) i] = (uint8_t) x; }); break; }
        case 29: { const int i = sub % 4; p.line1 = "PITCH EG LEVEL " + juce::String (i + 1); p.max = 99; p.value = v.pitchLevel[(size_t) i];
                 p.set = voiceSetter ([i] (VoiceData& vd, int x) { vd.pitchLevel[(size_t) i] = (uint8_t) x; }); break; }
        case 30: p.line1 = "KEY TRANSPOSE"; p.max = 48; p.value = v.transpose;
                 p.show = [] (int x) { return "MIDDLE C = " + transposeName (x); };
                 p.set = voiceSetter ([] (VoiceData& vd, int x) { vd.transpose = (uint8_t) x; }); break;
        case 31:
        {
            const int pos = sub % 10;
            auto name = juce::String (v.name).paddedRight (' ', 10).substring (0, 10);
            p.line1 = "VOICE NAME  " + juce::String (pos + 1) + "/10";
            p.max = nameChars.length() - 1;
            p.value = juce::jmax (0, nameChars.indexOfChar (name[pos]));
            p.show = [name, pos] (int x) { return name.substring (0, pos) + juce::String::charToString (nameChars[x]) + name.substring (pos + 1); };
            p.set = voiceSetter ([pos] (VoiceData& vd, int x)
            {
                auto s = juce::String (vd.name).paddedRight (' ', 10).substring (0, 10);
                s = s.substring (0, pos) + juce::String::charToString (nameChars[x]) + s.substring (pos + 1);
                vd.name = s.trimEnd().toStdString();
            });
            break;
        }
        default: break;
    }
    return p;
}

FriizEditor::Param FriizEditor::functionParam (int b) const
{
    const auto perf = processor.getPerformance();
    auto* proc = &processor;
    auto setter = [proc] (std::function<void (friiz::Performance&, int)> f)
    {
        return [proc, f] (int x) { auto pf = proc->getPerformance(); f (pf, x); proc->setPerformance (pf); };
    };
    auto sourceParams = [&] (const char* name, friiz::Performance::Source friiz::Performance::* member, bool assign)
    {
        Param p;
        const auto& s = perf.*member;
        p.line1 = juce::String (name) + (assign ? " ASSIGN" : " RANGE");
        if (assign)
        {
            p.max = 7;
            p.value = (s.pitch ? 1 : 0) | (s.amp ? 2 : 0) | (s.egBias ? 4 : 0);
            p.show = assignText;
            p.set = setter ([member] (friiz::Performance& pf, int x) { auto& src = pf.*member; src.pitch = (x & 1) != 0; src.amp = (x & 2) != 0; src.egBias = (x & 4) != 0; });
        }
        else
        {
            p.max = 99;
            p.value = s.range;
            p.show = num;
            p.set = setter ([member] (friiz::Performance& pf, int x) { (pf.*member).range = x; });
        }
        return p;
    };

    Param p;
    p.show = num;
    switch (b)
    {
        case 0: p.line1 = "MASTER TUNE"; p.max = 127; p.value = perf.masterTune;
                p.show = [] (int x) { const int c = (int) std::lround ((x - 64) / 64.0 * 75.0); return "= " + juce::String (c > 0 ? "+" : "") + juce::String (c) + " CENT"; };
                p.set = setter ([] (friiz::Performance& pf, int x) { pf.masterTune = x; }); break;
        case 1: p.line1 = "POLY/MONO"; p.max = 1; p.value = perf.mono ? 1 : 0;
                p.show = [] (int x) { return juce::String (x ? "MONO" : "POLY"); };
                p.set = setter ([] (friiz::Performance& pf, int x) { pf.mono = x != 0; }); break;
        case 2: p.line1 = "P BEND RANGE"; p.max = 12; p.value = perf.bendRange;
                p.set = setter ([] (friiz::Performance& pf, int x) { pf.bendRange = x; }); break;
        case 3: p.line1 = "P BEND STEP"; p.max = 12; p.value = perf.bendStep;
                p.show = [] (int x) { return x == 0 ? juce::String ("= SMOOTH") : num (x); };
                p.set = setter ([] (friiz::Performance& pf, int x) { pf.bendStep = x; }); break;
        case 4: p.line1 = "PORTAMENTO MODE"; p.max = 1; p.value = perf.portaFingered ? 1 : 0;
                p.show = [mono = perf.mono] (int x) { return juce::String (mono ? (x ? "FINGERED" : "FULL TIME") : (x ? "FOLLOW" : "RETAIN")); };
                p.set = setter ([] (friiz::Performance& pf, int x) { pf.portaFingered = x != 0; }); break;
        case 5: p.line1 = "GLISSANDO"; p.max = 1; p.value = perf.glissando ? 1 : 0; p.show = onOff;
                p.set = setter ([] (friiz::Performance& pf, int x) { pf.glissando = x != 0; }); break;
        case 6: p.line1 = "PORTAMENTO TIME"; p.max = 99; p.value = perf.portaTime;
                p.show = [] (int x) { return x == 0 ? juce::String ("= OFF") : num (x); };
                p.set = setter ([] (friiz::Performance& pf, int x) { pf.portaTime = x; }); break;
        case 7: p.line1 = "MIDI CH"; p.show = [] (int) { return juce::String ("= OMNI"); }; break;
        case 16: return sourceParams ("MOD WHEEL", &friiz::Performance::modWheel, false);
        case 17: return sourceParams ("MOD WHEEL", &friiz::Performance::modWheel, true);
        case 18: return sourceParams ("FOOT CTRL", &friiz::Performance::foot, false);
        case 19: return sourceParams ("FOOT CTRL", &friiz::Performance::foot, true);
        case 20: return sourceParams ("BREATH", &friiz::Performance::breath, false);
        case 21: return sourceParams ("BREATH", &friiz::Performance::breath, true);
        case 22: return sourceParams ("AFTERTOUCH", &friiz::Performance::aftertouch, false);
        case 23: return sourceParams ("AFTERTOUCH", &friiz::Performance::aftertouch, true);
        default: p.line1 = "FUNCTION " + juce::String (b + 1); p.show = [] (int) { return juce::String ("NOT USED"); }; break;
    }
    return p;
}

bool FriizEditor::currentParam (Param& p) const
{
    if (mode == Mode::edit && editButton >= 0) { p = editParam (editButton, editSub); return true; }
    if (mode == Mode::function && functionButton >= 0) { p = functionParam (functionButton); return true; }
    return false;
}

void FriizEditor::setDataEntry (float position)
{
    dataEntry = juce::jlimit (0.0f, 1.0f, position);
    Param p;
    if (! currentParam (p) || ! p.set || p.max <= p.min) return;
    const int x = p.min + juce::roundToInt (dataEntry * (float) (p.max - p.min));
    if (x != p.value) p.set (x);
}

void FriizEditor::pressYesNo (bool yes)
{
    if (confirm != Confirm::none)
    {
        const auto c = confirm;
        confirm = Confirm::none;
        if (! yes) return;
        if (c == Confirm::voiceInit) { processor.initVoice(); mode = Mode::edit; editButton = 6; editSub = 0; showMessage ("VOICE INIT", "DONE"); }
        if (c == Confirm::editRecall) { if (processor.editRecall()) { mode = Mode::edit; showMessage ("EDIT RECALL", "DONE"); } else showMessage ("EDIT RECALL", "NOTHING TO RECALL"); }
        if (c == Confirm::loadCartridge) { processor.loadCartridgeIntoInternal(); mode = Mode::play; showMessage ("CARTRIDGE > MEM", "LOADED"); }
        return;
    }
    if (storeArmed && ! yes) { storeArmed = false; return; }
    if (protectShown == 0) { processor.setInternalProtected (yes); return; }
    if (protectShown == 1) return;

    Param p;
    if (currentParam (p) && p.set)
    {
        const int x = juce::jlimit (p.min, p.max, p.value + (yes ? 1 : -1));
        if (x != p.value) p.set (x);
        if (p.max > p.min) dataEntry = (float) (x - p.min) / (float) (p.max - p.min);
    }
}

void FriizEditor::pressNumberButton (int i)
{
    if (storeArmed)
    {
        storeArmed = false;
        if (processor.storeTo (i)) { mode = Mode::play; showMessage ("MEMORY STORE", "STORED IN INT " + juce::String (i + 1)); }
        else showMessage ("MEMORY PROTECTED", "MEM PROTECT: NO");
        return;
    }
    if (mode == Mode::play)
    {
        processor.setCurrentProgram (i);
        return;
    }
    if (mode == Mode::edit)
    {
        if (i < 6)
        {
            processor.setOperatorMask ((uint8_t) (processor.getOperatorMask() ^ (1 << i)));
            editButton = i;
            editSub = 0;
            return;
        }
        if (editButton == i) ++editSub;
        else { editButton = i; editSub = 0; }
    }
    else
    {
        functionButton = i;
        if (i == 8) confirm = Confirm::editRecall;
        if (i == 9) confirm = Confirm::voiceInit;
        if (i == 11) { saveInternalToFile(); return; }
        if (i == 12)
        {
            if (processor.getCartridge() == FriizProcessor::noCartridge) showMessage ("LOAD CART > MEM", "NO CARTRIDGE");
            else confirm = Confirm::loadCartridge;
        }
    }
    Param p;
    if (currentParam (p) && p.max > p.min)
        dataEntry = (float) (p.value - p.min) / (float) (p.max - p.min);
}

void FriizEditor::pressModeButton (int i)
{
    switch (i)
    {
        case 0:   // STORE
            storeArmed = ! storeArmed;
            break;
        case 1: protectShown = 0; break;
        case 2: protectShown = 1; break;
        case 3:   // OPERATOR SELECT
            selectedOp = (selectedOp + 1) % 6;
            if (mode != Mode::edit || editButton < 15 || editButton > 27)
                showMessage ("OPERATOR SELECT", "OP" + juce::String (selectedOp + 1));
            break;
        case 4:   // EDIT / COMPARE
            if (mode != Mode::edit) mode = Mode::edit;
            else if (processor.isEdited()) processor.setComparing (! processor.isComparing());
            break;
        case 5:   // MEMORY INTERNAL
            mode = Mode::play;
            processor.setComparing (false);
            if (processor.getMemory() != FriizProcessor::Memory::internal) processor.selectMemory (FriizProcessor::Memory::internal);
            break;
        case 6:   // MEMORY CARTRIDGE
            if (processor.getCartridge() == FriizProcessor::noCartridge)
            {
                showMessage ("CARTRIDGE VOICE", "NO CARTRIDGE");
                trayOpen = true;
                break;
            }
            mode = Mode::play;
            processor.setComparing (false);
            if (processor.getMemory() != FriizProcessor::Memory::cartridge) processor.selectMemory (FriizProcessor::Memory::cartridge);
            break;
        case 7:   // FUNCTION
            mode = Mode::function;
            processor.setComparing (false);
            functionButton = -1;
            break;
        default: break;
    }
}

void FriizEditor::pressButton (const juce::String& id)
{
    pressedButton = id;
    messageUntil = 0;
    if (id == "no" || id == "yes") { pressYesNo (id == "yes"); return; }

    // Any other button ends a question or the MEMORY PROTECT display.
    confirm = Confirm::none;
    if (! id.startsWith ("mode1") && ! id.startsWith ("mode2")) protectShown = -1;
    if (id.startsWith ("voice")) { pressNumberButton (id.substring (5).getIntValue()); return; }
    if (id.startsWith ("mode"))
    {
        const int i = id.substring (4).getIntValue();
        if (i != 0) storeArmed = false;
        pressModeButton (i);
    }
}

// ---------------------------------------------------------------------------- cartridges
juce::Rectangle<float> FriizEditor::trayArea() const { return { 756.0f, 22.0f, 744.0f, 262.0f }; }

juce::Rectangle<float> FriizEditor::trayItem (int i) const
{
    const auto a = trayArea();
    return { a.getX() + 24.0f + (float) i * 144.0f, a.getY() + 44.0f, g::cartridgeWidth, g::cartridgeHeight };
}

juce::Rectangle<float> FriizEditor::ejectButton() const
{
    const auto a = trayArea();
    return { a.getRight() - 24.0f - 96.0f, a.getBottom() - 46.0f, 96.0f, 28.0f };
}

int FriizEditor::trayItemAt (juce::Point<float> p) const
{
    for (int i = 0; i < numTrayItems; ++i)
        if (trayItem (i).expanded (6.0f).contains (p)) return i;
    return -1;
}

void FriizEditor::chooseTrayItem (int item)
{
    trayOpen = false;
    trayHover = -1;
    if (item < friiz::numRomCartridges)
    {
        if (item == shownCartridge) { processor.selectMemory (FriizProcessor::Memory::cartridge); mode = Mode::play; return; }
        startInsert (item, {});
    }
    else
        loadCartridgeFile();
}

void FriizEditor::startInsert (int cartridge, const juce::File& file)
{
    Animation a;
    a.kind = Animation::Kind::insert;
    a.length = 1.0;
    a.cartridge = cartridge;
    a.title = cartridge == FriizProcessor::fileCartridge ? file.getFileNameWithoutExtension().toUpperCase()
                                                         : cartridgeTitle (cartridge, {});
    a.file = file;
    if (shownCartridge != FriizProcessor::noCartridge)
    {
        queued = a;
        startEject();
        return;
    }
    a.start = nowSeconds();
    anim = a;
}

void FriizEditor::startEject()
{
    if (shownCartridge == FriizProcessor::noCartridge) return;
    anim = {};
    anim.kind = Animation::Kind::eject;
    anim.start = nowSeconds();
    anim.length = 0.45;
    anim.cartridge = shownCartridge;
    anim.title = shownTitle;
}

void FriizEditor::finishAnimation()
{
    const auto done = anim;
    anim = {};
    if (done.kind == Animation::Kind::eject)
    {
        shownCartridge = FriizProcessor::noCartridge;
        shownTitle.clear();
        if (queued.kind == Animation::Kind::insert)
        {
            anim = queued;
            anim.start = nowSeconds();
            queued = {};
            return;
        }
        processor.ejectCartridge();
        if (mode == Mode::play) showMessage ("CARTRIDGE", "EJECTED");
        return;
    }
    if (done.kind == Animation::Kind::insert)
    {
        if (done.cartridge == FriizProcessor::fileCartridge)
        {
            juce::String error;
            if (! processor.insertCartridgeFile (done.file, error))
            {
                showMessage ("CARTRIDGE ERROR", error);
                return;
            }
        }
        else
            processor.insertRomCartridge (done.cartridge);
        shownCartridge = done.cartridge;
        shownTitle = done.title;
        mode = Mode::play;
        showMessage ("CARTRIDGE VOICE", shownTitle.substring (0, 16));
    }
}

void FriizEditor::loadCartridgeFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose a voice bank (.syx) to put in the cartridge slot",
                                                   juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.syx");
    juce::Component::SafePointer<FriizEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        juce::MemoryBlock data;
        friiz::sysex::Bank bank {};
        std::string error;
        if (file.getSize() > 1024 * 1024 || ! file.loadFileAsData (data)
            || ! friiz::sysex::readBank (static_cast<const uint8_t*> (data.getData()), data.getSize(), bank, error))
        {
            safe->showMessage ("CARTRIDGE ERROR", error.empty() ? "CANNOT READ FILE" : juce::String (error));
            return;
        }
        safe->startInsert (FriizProcessor::fileCartridge, file);
    });
}

void FriizEditor::saveInternalToFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Save the 32 internal voices as a .syx file",
                                                   juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Friiz7 internal.syx"), "*.syx");
    juce::Component::SafePointer<FriizEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto file = fc.getResult();
        if (file == juce::File()) return;
        if (! file.hasFileExtension ("syx")) file = file.withFileExtension ("syx");
        const auto bytes = safe->processor.internalBankMessage();
        if (file.replaceWithData (bytes.data(), bytes.size())) safe->showMessage ("SAVE MEM TO FILE", "SAVED");
        else safe->showMessage ("SAVE MEM TO FILE", "CANNOT SAVE");
    });
}

// ---------------------------------------------------------------------------- drawing
void FriizEditor::drawFader (juce::Graphics& gr, const std::array<float, 4>& slot, float value)
{
    const auto s = rect (slot);
    const float capW = 28.0f, capH = 20.0f;
    const float travel = s.getHeight() - 8.0f;
    const float cy = s.getBottom() - 4.0f - value * travel;
    auto cap = toScreen ({ s.getCentreX() - capW / 2, cy - capH / 2, capW, capH });

    gr.setColour (juce::Colours::black.withAlpha (0.55f));
    gr.fillRoundedRectangle (cap.translated (cap.getWidth() * 0.12f, cap.getHeight() * 0.3f), 2.0f);
    juce::ColourGradient body (juce::Colour (0xff4d4d4d), cap.getX(), cap.getY(), juce::Colour (0xff0e0e0e), cap.getX(), cap.getBottom(), false);
    body.addColour (0.35, juce::Colour (0xff262626));
    body.addColour (0.5, juce::Colour (0xff141414));
    body.addColour (0.53, juce::Colour (0xff333333));
    gr.setGradientFill (body);
    gr.fillRoundedRectangle (cap, 2.0f);
    gr.setColour (juce::Colours::white.withAlpha (0.3f));
    gr.drawHorizontalLine ((int) cap.getY(), cap.getX() + 1, cap.getRight() - 1);
    gr.setColour (juce::Colour (0xffeee8dc));
    gr.fillRect (cap.withSizeKeepingCentre (cap.getWidth() - cap.getWidth() * 0.15f, cap.getHeight() * 0.1f));
}

void FriizEditor::drawWheel (juce::Graphics& gr, const std::array<float, 4>& slot, float value)
{
    // value -1..1; ridges scroll with it.
    auto r = toScreen (rect (slot).reduced (5.0f, 6.0f));
    gr.saveState();
    gr.reduceClipRegion (r.toNearestInt());
    gr.setColour (juce::Colour (0xff121212));
    gr.fillRoundedRectangle (r, 3.0f);
    const float step = r.getHeight() / 18.0f;
    const float offset = std::fmod (value * r.getHeight() * 0.5f + 100.0f * step, step);
    for (float y = r.getY() - step + offset; y < r.getBottom(); y += step)
    {
        gr.setColour (juce::Colour (0xff3a3a3a));
        gr.fillRect (r.getX(), y, r.getWidth(), step * 0.25f);
    }
    // Light from above, dark at both ends (the wheel's roundness).
    juce::ColourGradient shade (juce::Colours::black.withAlpha (0.8f), r.getX(), r.getY(),
                                juce::Colours::black.withAlpha (0.8f), r.getX(), r.getBottom(), false);
    shade.addColour (0.5, juce::Colours::transparentBlack);
    gr.setGradientFill (shade);
    gr.fillRect (r);
    gr.setColour (juce::Colours::white.withAlpha (0.12f));
    gr.fillRect (r.withWidth (r.getWidth() * 0.18f));
    // Centre mark.
    const float cy = r.getCentreY() - value * r.getHeight() * 0.35f;
    gr.setColour (juce::Colour (0xffd9d4cc).withAlpha (0.8f));
    gr.fillRect (r.getX(), cy - 1.0f, r.getWidth(), 2.0f);
    gr.restoreState();
}

// A cartridge with its printed label, filling area (in the current coordinates).
void FriizEditor::drawCartridge (juce::Graphics& gr, juce::Rectangle<float> area, int cartridge, const juce::String& title, float lift)
{
    const float f = area.getWidth() / g::cartridgeWidth;
    // Shadow on the panel below; the higher the cartridge, the softer and further away.
    for (int i = 3; i >= 1; --i)
    {
        gr.setColour (juce::Colours::black.withAlpha (0.16f));
        gr.fillRoundedRectangle (area.translated ((2.0f + lift * 0.4f) * f, (4.0f + lift) * f).expanded ((float) i * (1.0f + lift * 0.15f) * f), 6.0f * f);
    }
    gr.setOpacity (1.0f);   // drawImage uses the current colour's alpha
    gr.drawImage (cartridgeImage, area, juce::RectanglePlacement::stretchToFit);

    auto label = rect (g::cartridgeLabel);
    label = { area.getX() + label.getX() * f, area.getY() + label.getY() * f, label.getWidth() * f, label.getHeight() * f };
    juce::Colour stripe (0xff8a8a8a);
    juce::String top = "RAM", line1 = title, line2;
    if (juce::isPositiveAndBelow (cartridge, friiz::numRomCartridges))
    {
        const auto& rom = friiz::romCartridges()[(size_t) cartridge];
        stripe = juce::Colour (rom.colour);
        top = rom.label;
    }
    if (title == "YOUR OWN .SYX") { line1 = "YOUR OWN"; line2 = ".SYX FILE"; }
    else if (line1.contains (" & ")) { line2 = line1.fromFirstOccurrenceOf (" & ", false, false); line1 = line1.upToFirstOccurrenceOf (" & ", true, false).trimEnd(); }
    else if (line1.length() > 10) { line2 = line1.substring (10); line1 = line1.substring (0, 10); }

    auto band = label.removeFromTop (17.0f * f).reduced (1.0f * f, 1.0f * f);
    gr.setColour (stripe);
    gr.fillRect (band);
    gr.setFont (juce::FontOptions (labelFont).withHeight (11.0f * f));
    gr.setColour (juce::Colours::white);
    gr.drawText ("FRIIZ7  " + top, band.reduced (5.0f * f, 0), juce::Justification::centredLeft);

    gr.setColour (juce::Colour (0xff1f1a17));
    gr.setFont (juce::FontOptions (labelFont).withHeight (17.0f * f));
    auto text = label.reduced (6.0f * f, 5.0f * f);
    gr.drawText (line1, text.removeFromTop (18.0f * f), juce::Justification::centredLeft);
    gr.drawText (line2, text.removeFromTop (18.0f * f), juce::Justification::centredLeft);
    gr.setFont (juce::FontOptions (labelFont).withHeight (9.0f * f));
    gr.setColour (juce::Colour (0xff6b635a));
    gr.drawText (title == "YOUR OWN .SYX" ? "CLICK TO CHOOSE A FILE" : "32 VOICES",
                 text.removeFromBottom (12.0f * f), juce::Justification::bottomLeft);
}

void FriizEditor::drawInsertedCartridge (juce::Graphics& gr)
{
    int cart = shownCartridge;
    juce::String title = shownTitle;
    if (anim.kind != Animation::Kind::none) { cart = anim.cartridge; title = anim.title; }
    if (cart == FriizProcessor::noCartridge) return;

    const auto slot = toScreen (rect (g::cartridgeSlot));
    const float w = slot.getWidth() * 0.9f;
    const float h = w * g::cartridgeHeight / g::cartridgeWidth;
    const float s = (float) getWidth() / g::width;

    // Seen from above, a cartridge standing in the slot leans back: its face is foreshortened
    // (yScale) and part of it is inside the slot (depth, as a share of its height).
    float yScale = 0.5f, depth = 0.55f, lift = 0.0f, alpha = 1.0f, raise = 0.0f;
    const float t = anim.kind != Animation::Kind::none ? (float) ((nowSeconds() - anim.start) / anim.length) : 1.0f;
    if (anim.kind == Animation::Kind::insert)
    {
        if (t < 0.5f)
        {
            // Brought in from above the panel and lowered over the slot.
            const float u = ease (t / 0.5f);
            yScale = 1.0f; depth = 0.0f;
            raise = (1.0f - u) * 120.0f * s;
            lift = 4.0f + (1.0f - u) * 14.0f;
            alpha = juce::jmin (1.0f, t / 0.12f);
        }
        else
        {
            // Pushed down into the slot, with a small bounce as it clicks in.
            const float u = easeOut ((t - 0.5f) / 0.5f);
            yScale = 1.0f - 0.5f * u;
            depth = 0.55f * u;
            lift = 4.0f * (1.0f - u);
            raise = -std::sin (juce::jlimit (0.0f, 1.0f, (t - 0.85f) / 0.15f) * juce::MathConstants<float>::pi) * 2.0f * s;
        }
    }
    else if (anim.kind == Animation::Kind::eject)
    {
        const float u = ease (t);
        yScale = 0.5f + 0.5f * u;
        depth = 0.55f * (1.0f - u);
        raise = u * 70.0f * s;
        lift = 10.0f * u;
        alpha = 1.0f - juce::jlimit (0.0f, 1.0f, (t - 0.6f) / 0.4f);
    }

    const float scaledH = h * yScale;
    const float top = slot.getY() + slot.getHeight() * 0.5f - scaledH * (1.0f - depth) - raise;
    gr.saveState();
    if (depth > 0.0f) gr.reduceClipRegion (juce::Rectangle<int> (0, 0, getWidth(), (int) (slot.getY() + slot.getHeight() * 0.5f)));
    gr.setOpacity (alpha);
    gr.addTransform (juce::AffineTransform::scale (1.0f, yScale).translated (slot.getCentreX() - w * 0.5f, top));
    drawCartridge (gr, { 0.0f, 0.0f, w, h }, cart, title, lift);
    gr.restoreState();

    // The slot's dark edge in front of the cartridge.
    if (depth > 0.0f)
    {
        gr.setColour (juce::Colours::black.withAlpha (0.7f));
        gr.fillRect (slot.withHeight (slot.getHeight() * 0.5f).translated (0, slot.getHeight() * 0.5f));
    }
}

void FriizEditor::drawTray (juce::Graphics& gr)
{
    const float s = (float) getWidth() / g::width;
    gr.setColour (juce::Colours::black.withAlpha (0.55f));
    gr.fillAll();

    const auto a = toScreen (trayArea());
    gr.setColour (juce::Colours::black.withAlpha (0.5f));
    gr.fillRoundedRectangle (a.translated (0, 8.0f * s), 10.0f * s);
    juce::ColourGradient bg (juce::Colour (0xff2a2421), a.getX(), a.getY(), juce::Colour (0xff171310), a.getX(), a.getBottom(), false);
    gr.setGradientFill (bg);
    gr.fillRoundedRectangle (a, 10.0f * s);
    gr.setColour (juce::Colour (0x30ffebd2));
    gr.drawRoundedRectangle (a.reduced (0.5f), 10.0f * s, 1.0f);

    gr.setFont (juce::FontOptions (labelFont).withHeight (15.0f * s));
    gr.setColour (juce::Colour (0xffd9d4cc));
    gr.drawText ("CARTRIDGES", a.reduced (24.0f * s, 12.0f * s).removeFromTop (18.0f * s), juce::Justification::centredLeft);
    gr.setFont (juce::FontOptions (labelFont).withHeight (11.0f * s));
    gr.setColour (juce::Colour (0xff9a9188));
    gr.drawText ("CHOOSE ONE TO PUT IN THE SLOT", a.reduced (24.0f * s, 12.0f * s).removeFromTop (18.0f * s), juce::Justification::centredRight);

    for (int i = 0; i < numTrayItems; ++i)
    {
        if (i == shownCartridge) continue;   // it is in the slot
        const float lift = i == trayHover ? 6.0f : 0.0f;
        const auto r = toScreen (trayItem (i).translated (0, -lift));
        drawCartridge (gr, r, i < friiz::numRomCartridges ? i : FriizProcessor::fileCartridge,
                       i < friiz::numRomCartridges ? juce::String (friiz::romCartridges()[(size_t) i].title) : juce::String ("YOUR OWN .SYX"), 2.0f + lift);
    }
    if (shownCartridge >= 0 && shownCartridge < friiz::numRomCartridges)
    {
        const auto r = toScreen (trayItem (shownCartridge));
        gr.setColour (juce::Colour (0x40ffffff));
        gr.drawRoundedRectangle (r, 5.0f * s, 1.0f);
        gr.setFont (juce::FontOptions (labelFont).withHeight (11.0f * s));
        gr.drawText ("IN THE SLOT", r, juce::Justification::centred);
    }

    gr.setFont (juce::FontOptions (labelFont).withHeight (11.0f * s));
    gr.setColour (juce::Colour (0xff9a9188));
    gr.drawText ("CLICK OUTSIDE TO CLOSE", a.reduced (24.0f * s, 14.0f * s).removeFromBottom (20.0f * s), juce::Justification::centredLeft);
    if (shownCartridge != FriizProcessor::noCartridge)
    {
        const auto e = toScreen (ejectButton());
        gr.setColour (juce::Colour (0xff3aa58f));
        gr.fillRoundedRectangle (e, 3.0f * s);
        gr.setColour (juce::Colours::white);
        gr.setFont (juce::FontOptions (labelFont).withHeight (13.0f * s));
        gr.drawText ("EJECT", e, juce::Justification::centred);
    }
}

void FriizEditor::lcdLines (juce::String& l1, juce::String& l2, int& cursorPos) const
{
    cursorPos = -1;
    if (juce::Time::getMillisecondCounter() < messageUntil) { l1 = messageLine1; l2 = messageLine2; return; }
    if (confirm != Confirm::none)
    {
        l1 = confirm == Confirm::voiceInit ? "VOICE INIT" : confirm == Confirm::editRecall ? "EDIT RECALL" : "LOAD CART > MEM";
        l2 = "ARE YOU SURE ?";
        return;
    }
    if (storeArmed)
    {
        l1 = "MEMORY STORE";
        l2 = processor.isInternalProtected() ? "PROTECTED" : "PUSH 1-32";
        return;
    }
    if (protectShown == 0) { l1 = "INTERNAL MEMORY"; l2 = "PROTECT " + onOff (processor.isInternalProtected() ? 1 : 0); return; }
    if (protectShown == 1)
    {
        l1 = "CARTRIDGE";
        l2 = processor.getCartridge() == FriizProcessor::noCartridge ? "NO CARTRIDGE" : "PROTECT ON (ROM)";
        return;
    }
    Param p;
    if (currentParam (p))
    {
        l1 = p.line1;
        l2 = p.show ? p.show (p.value) : juce::String();
        if (mode == Mode::edit && editButton == 31) cursorPos = editSub % 10;
        if (processor.isComparing()) l1 = "COMPARE";
        return;
    }
    if (mode == Mode::edit) { l1 = processor.isComparing() ? "COMPARE" : "EDIT  OP" + juce::String (selectedOp + 1); l2 = "PUSH 1-32"; return; }
    if (mode == Mode::function) { l1 = "FUNCTION CONTROL"; l2 = "PUSH 1-32"; return; }

    const bool cart = processor.getMemory() == FriizProcessor::Memory::cartridge;
    l1 = processor.isComparing() ? "COMPARE" : processor.isEdited() ? (cart ? "CARTRIDGE EDITED" : "INTERNAL  EDITED")
                                                                     : (cart ? "CARTRIDGE VOICE" : "INTERNAL VOICE");
    l2 = juce::String (cart ? "CRT" : "INT") + juce::String (processor.currentVoice.load() + 1).paddedLeft (' ', 2) + " "
       + juce::String (processor.getEditBuffer().name);
}

void FriizEditor::drawLcd (juce::Graphics& gr)
{
    const float s = (float) getWidth() / g::width;
    juce::String l1, l2;
    int cursorPos = -1;
    lcdLines (l1, l2, cursorPos);
    l1 = l1.substring (0, 16);
    l2 = l2.substring (0, 16);

    const auto area = toScreen (rect (g::lcd)).reduced (8.0f * s, 4.0f * s);
    const auto font = juce::FontOptions (lcdFont).withHeight (area.getHeight() * 0.5f);
    gr.setFont (font);
    auto row1 = area.withHeight (area.getHeight() / 2);
    auto row2 = row1.translated (0, area.getHeight() / 2);
    gr.setColour (juce::Colour (0xff1b1f14).withAlpha (0.18f));
    gr.drawText (l1, row1.translated (1.2f * s, 1.2f * s), juce::Justification::centredLeft);
    gr.drawText (l2, row2.translated (1.2f * s, 1.2f * s), juce::Justification::centredLeft);
    gr.setColour (juce::Colour (0xff1b1f14));
    gr.drawText (l1, row1, juce::Justification::centredLeft);
    gr.drawText (l2, row2, juce::Justification::centredLeft);
    if (cursorPos >= 0)
    {
        const juce::Font f (font);
        const float x0 = row2.getX() + juce::GlyphArrangement::getStringWidth (f, l2.substring (0, cursorPos));
        const float cw = juce::GlyphArrangement::getStringWidth (f, l2.substring (cursorPos, cursorPos + 1).isEmpty() ? " " : l2.substring (cursorPos, cursorPos + 1));
        if ((juce::Time::getMillisecondCounter() / 400) % 2 == 0)
            gr.fillRect (x0, row2.getBottom() - 2.0f * s, juce::jmax (cw, 4.0f * s), 1.5f * s);
    }
}

void FriizEditor::paint (juce::Graphics& gr)
{
    gr.fillAll (juce::Colour (0xff0c0a09));
    gr.drawImage (panel, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    const float s = (float) getWidth() / g::width;

    // Pressed panel button: the membrane dips a little darker.
    auto darken = [&] (const std::array<float, 4>& r)
    {
        gr.setColour (juce::Colours::black.withAlpha (0.35f));
        gr.fillRect (toScreen (rect (r)));
    };
    if (pressedButton == "no") darken (g::noButton);
    if (pressedButton == "yes") darken (g::yesButton);
    for (int i = 0; i < 8; ++i) if (pressedButton == "mode" + juce::String (i)) darken (g::modeButtons[(size_t) i]);
    for (int i = 0; i < 32; ++i) if (pressedButton == "voice" + juce::String (i)) darken (g::voiceButtons[(size_t) i]);

    // Faders.
    drawFader (gr, g::volumeSlot, *processor.state.getRawParameterValue ("volume"));
    drawFader (gr, g::dataSlot, dataEntry);

    // LED: voice number.
    const int voice = processor.currentVoice.load();
    auto led = toScreen (rect (g::led));
    gr.setFont (juce::FontOptions (lcdFont).withHeight (led.getHeight() * 0.95f));
    const auto ledText = juce::String (voice + 1).paddedLeft ('0', 2);
    gr.setColour (juce::Colour (0x40ff3b30));
    gr.drawText ("88", led, juce::Justification::centred);
    for (int i = 3; i >= 1; --i)
    {
        gr.setColour (juce::Colour (0xffff3b30).withAlpha (0.12f));
        gr.drawText (ledText, led.translated ((float) i * 0.6f * s, 0), juce::Justification::centred);
        gr.drawText (ledText, led.translated ((float) -i * 0.6f * s, 0), juce::Justification::centred);
    }
    gr.setColour (juce::Colour (0xffff4a3d));
    gr.drawText (ledText, led, juce::Justification::centred);

    drawLcd (gr);

    // Wheels.
    drawWheel (gr, g::pitchWheel, processor.uiPitchBend.load());
    drawWheel (gr, g::modWheel, processor.uiModWheel.load() * 2.0f - 1.0f);

    // Pressed keys (from the host's MIDI or the mouse).
    for (int i = 0; i < (int) g::whiteKeys.size(); ++i)
        if (processor.keyboardState.isNoteOnForChannels (0xffff, whiteNote (i)))
        {
            auto k = toScreen (rect (g::whiteKeys[(size_t) i]));
            juce::ColourGradient pg (juce::Colour (0x30000000), k.getX(), k.getY(), juce::Colour (0x10000000), k.getX(), k.getBottom(), false);
            gr.setGradientFill (pg);
            gr.fillRect (k);
            gr.setColour (juce::Colour (0x2860c8ff));
            gr.fillRect (k.removeFromBottom (k.getHeight() * 0.08f));
        }
    for (int i = 0; i < (int) g::blackKeys.size(); ++i)
        if (processor.keyboardState.isNoteOnForChannels (0xffff, blackNotes[(size_t) i]))
        {
            auto k = toScreen (rect (g::blackKeys[(size_t) i]));
            gr.setColour (juce::Colours::white.withAlpha (0.08f));
            gr.fillRect (k);
        }

    drawInsertedCartridge (gr);
    if (trayOpen) drawTray (gr);
}

// ---------------------------------------------------------------------------- mouse
int FriizEditor::keyAt (juce::Point<float> p) const
{
    for (int i = 0; i < (int) g::blackKeys.size(); ++i)
        if (rect (g::blackKeys[(size_t) i]).contains (p)) return blackNotes[(size_t) i];
    for (int i = 0; i < (int) g::whiteKeys.size(); ++i)
        if (rect (g::whiteKeys[(size_t) i]).contains (p)) return whiteNote (i);
    return -1;
}

void FriizEditor::mouseMove (const juce::MouseEvent& e)
{
    if (! trayOpen) return;
    const int h = trayItemAt (toPanel (e.position));
    if (h != trayHover) { trayHover = h; repaint(); }
}

void FriizEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = toPanel (e.position);
    auto near = [&] (const std::array<float, 4>& r, float grow) { return rect (r).expanded (grow).contains (p); };

    if (trayOpen)
    {
        const int item = trayItemAt (p);
        if (item >= 0 && item != shownCartridge) chooseTrayItem (item);
        else if (shownCartridge != FriizProcessor::noCartridge && ejectButton().contains (p)) { trayOpen = false; startEject(); }
        else if (! trayArea().contains (p)) trayOpen = false;
        repaint();
        return;
    }

    // The cartridge slot (and a cartridge standing in it) opens the cartridge tray.
    const auto slot = rect (g::cartridgeSlot);
    if (slot.withTop (slot.getY() - 36.0f).expanded (4.0f).contains (p))
    {
        if (anim.kind == Animation::Kind::none) trayOpen = true;
        repaint();
        return;
    }

    if (near (g::volumeSlot, 16.0f)) { drag = Drag::volume; dragStartValue = *processor.state.getRawParameterValue ("volume"); processor.state.getParameter ("volume")->beginChangeGesture(); return; }
    if (near (g::dataSlot, 16.0f))   { drag = Drag::data; dragStartValue = dataEntry; return; }
    if (near (g::pitchWheel, 4.0f))  { drag = Drag::pitch; return; }
    if (near (g::modWheel, 4.0f))    { drag = Drag::mod; dragStartValue = processor.uiModWheel.load(); return; }

    if (near (g::noButton, 2.0f))  { pressButton ("no"); return; }
    if (near (g::yesButton, 2.0f)) { pressButton ("yes"); return; }
    for (int i = 0; i < 8; ++i) if (near (g::modeButtons[(size_t) i], 2.0f)) { pressButton ("mode" + juce::String (i)); return; }
    for (int i = 0; i < 32; ++i) if (near (g::voiceButtons[(size_t) i], 3.0f)) { pressButton ("voice" + juce::String (i)); return; }

    const int key = keyAt (p);
    if (key >= 0)
    {
        drag = Drag::key;
        heldKey = key;
        const auto k = rect (g::keys);
        const float vel = juce::jlimit (0.3f, 1.0f, 0.4f + 0.6f * (p.y - k.getY()) / k.getHeight());
        processor.keyboardState.noteOn (1, key, vel);
    }
}

void FriizEditor::mouseDrag (const juce::MouseEvent& e)
{
    const float dy = (float) -e.getDistanceFromDragStartY() / ((float) getWidth() / g::width);
    switch (drag)
    {
        case Drag::volume:
        {
            const float v = juce::jlimit (0.0f, 1.0f, dragStartValue + dy / (g::volumeSlot[3] - 8.0f));
            processor.state.getParameter ("volume")->setValueNotifyingHost (v);
            break;
        }
        case Drag::data: setDataEntry (dragStartValue + dy / (g::dataSlot[3] - 8.0f)); break;
        case Drag::pitch: processor.uiPitchBend = juce::jlimit (-1.0f, 1.0f, dy / (g::pitchWheel[3] * 0.5f)); break;
        case Drag::mod: processor.uiModWheel = juce::jlimit (0.0f, 1.0f, dragStartValue + dy / g::modWheel[3]); break;
        case Drag::key:
        {
            const int key = keyAt (toPanel (e.position));
            if (key != heldKey)
            {
                if (heldKey >= 0) processor.keyboardState.noteOff (1, heldKey, 0.0f);
                heldKey = key;
                if (key >= 0) processor.keyboardState.noteOn (1, key, 0.8f);
            }
            break;
        }
        case Drag::none: break;
    }
    repaint();
}

void FriizEditor::mouseUp (const juce::MouseEvent&)
{
    if (drag == Drag::volume) processor.state.getParameter ("volume")->endChangeGesture();
    if (drag == Drag::pitch) processor.uiPitchBend = 0.0f;   // the pitch wheel springs back
    if (drag == Drag::key && heldKey >= 0) processor.keyboardState.noteOff (1, heldKey, 0.0f);
    drag = Drag::none;
    heldKey = -1;
    pressedButton.clear();
    repaint();
}
