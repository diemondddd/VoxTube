#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr double kLfFreqs[]  = { 20.0, 30.0, 60.0, 100.0 };
    constexpr double kHfFreqs[]  = { 3000.0, 4000.0, 5000.0, 8000.0, 10000.0, 12000.0, 16000.0 };
    constexpr double kAttFreqs[] = { 5000.0, 10000.0, 20000.0 };

    inline float coefFor (double seconds, double fs) noexcept
    {
        return 1.0f - std::exp ((float) (-1.0 / (seconds * fs)));
    }

    struct PresetValue { const char* id; float value; };
    struct Preset { const char* name; std::vector<PresetValue> values; };

    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> list =
        {
            { "Init", {} },
            { "Rap Vocal - Tight",
              { { "thresh", -22 }, { "ratio", 4 }, { "cmode", 2 }, { "attack", 6 }, { "release", 160 },
                { "autoGain", 1 }, { "mix", 100 }, { "lowCut", 90 }, { "dsFreq", 7000 }, { "dsAmt", 45 },
                { "eqPost", 1 }, { "lfFreq", 3 }, { "lfBoost", 2.5f }, { "midFreq", 3000 }, { "midGain", 1.5f },
                { "hfFreq", 5 }, { "hfBoost", 3 }, { "hfBw", 4 }, { "drive", 25 }, { "character", 35 } } },
            { "Smooth Vocal - Fixed",
              { { "cmode", 0 }, { "thresh", -20 }, { "ratio", 3 }, { "autoGain", 1 }, { "lowCut", 80 },
                { "dsFreq", 6500 }, { "dsAmt", 30 }, { "lfFreq", 2 }, { "lfBoost", 1.5f }, { "hfFreq", 4 },
                { "hfBoost", 2.5f }, { "hfBw", 6 }, { "drive", 15 }, { "character", 30 } } },
            { "Parallel Smash",
              { { "thresh", -32 }, { "ratio", 10 }, { "cmode", 2 }, { "attack", 2 }, { "release", 120 },
                { "mix", 40 }, { "autoGain", 1 }, { "lowCut", 100 }, { "dsAmt", 35 }, { "dsFreq", 7500 },
                { "hfFreq", 5 }, { "hfBoost", 3.5f }, { "hfBw", 4 }, { "drive", 30 }, { "character", 40 } } },
            { "Air and Warmth",
              { { "thresh", -14 }, { "ratio", 2 }, { "cmode", 0 }, { "autoGain", 1 }, { "lowCut", 70 },
                { "lfFreq", 3 }, { "lfBoost", 2 }, { "lfAtten", 1.5f }, { "hfFreq", 6 }, { "hfBoost", 5 },
                { "hfBw", 2 }, { "attFreq", 2 }, { "hfAtten", 1 }, { "drive", 35 }, { "character", 55 } } }
        };
        return list;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout VoxTubeProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto addF = [&p] (const char* id, const char* name, float lo, float hi, float def,
                      float skew = 1.0f, float step = 0.01f)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, step, skew), def));
    };
    auto addC = [&p] (const char* id, const char* name, StringArray choices, int def)
    {
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def));
    };

    // input / de-esser
    addF ("inGain",  "Input Trim",         -12.0f, 12.0f, 0.0f);
    addF ("lowCut",  "Low Cut",             20.0f, 400.0f, 20.0f, 0.4f, 0.1f);
    addF ("dsFreq",  "De-Esser Frequency", 3000.0f, 10000.0f, 6500.0f, 0.8f, 10.0f);
    addF ("dsAmt",   "De-Esser Amount",      0.0f, 100.0f, 0.0f, 1.0f, 0.1f);

    // compressor
    addF ("thresh",  "Threshold",          -40.0f, 0.0f, -18.0f, 1.0f, 0.1f);
    addF ("ratio",   "Ratio",                2.0f, 10.0f, 3.0f, 1.0f, 0.1f);
    addF ("attack",  "Attack",               0.5f, 300.0f, 10.0f, 0.35f, 0.1f);
    addF ("release", "Release",             50.0f, 5000.0f, 400.0f, 0.35f, 1.0f);
    addC ("cmode",   "Attack-Release Mode", StringArray { "Fixed", "Fix-Man", "Manual" }, 2);
    addF ("gain",    "Gain",                 0.0f, 30.0f, 0.0f, 1.0f, 0.1f);
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "autoGain", 1 }, "Auto Gain", true));
    addF ("mix",     "Parallel Mix",         0.0f, 100.0f, 100.0f, 1.0f, 0.1f);
    addF ("scHpf",   "Sidechain Filter",    20.0f, 300.0f, 20.0f, 0.5f, 0.1f);
    addC ("meter",   "Meter",               StringArray { "Input", "Compression", "Output" }, 1);

    // equalizer
    addC ("eqPost",  "EQ Position",         StringArray { "Pre", "Post" }, 1);
    addC ("lfFreq",  "LF Frequency",        StringArray { "20 Hz", "30 Hz", "60 Hz", "100 Hz" }, 2);
    addF ("lfBoost", "LF Boost",             0.0f, 10.0f, 0.0f, 1.0f, 0.1f);
    addF ("lfAtten", "LF Atten",             0.0f, 10.0f, 0.0f, 1.0f, 0.1f);
    addF ("midFreq", "Mid Frequency",      200.0f, 8000.0f, 1500.0f, 0.4f, 1.0f);
    addF ("midGain", "Mid Gain",           -12.0f, 12.0f, 0.0f, 1.0f, 0.1f);
    addC ("hfFreq",  "HF Frequency",        StringArray { "3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" }, 3);
    addF ("hfBoost", "HF Boost",             0.0f, 10.0f, 0.0f, 1.0f, 0.1f);
    addF ("hfBw",    "HF Bandwidth",         0.0f, 10.0f, 5.0f, 1.0f, 0.1f);
    addC ("attFreq", "HF Atten Frequency",  StringArray { "5 kHz", "10 kHz", "20 kHz" }, 1);
    addF ("hfAtten", "HF Atten",             0.0f, 10.0f, 0.0f, 1.0f, 0.1f);

    // saturation / output
    addF ("drive",     "Drive",              0.0f, 100.0f, 12.0f, 1.0f, 0.1f);
    addF ("character", "Character",          0.0f, 100.0f, 30.0f, 1.0f, 0.1f);
    addF ("outGain",   "Output",           -24.0f, 12.0f, 0.0f, 1.0f, 0.1f);

    return { p.begin(), p.end() };
}

VoxTubeProcessor::VoxTubeProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pInGain = prm ("inGain");   pLowCut = prm ("lowCut");   pDsFreq = prm ("dsFreq");  pDsAmt = prm ("dsAmt");
    pThresh = prm ("thresh");   pRatio = prm ("ratio");     pAttack = prm ("attack");  pRelease = prm ("release");
    pCMode = prm ("cmode");     pGain = prm ("gain");       pAuto = prm ("autoGain");  pMix = prm ("mix");
    pScHpf = prm ("scHpf");     pEqPost = prm ("eqPost");   pLfFreq = prm ("lfFreq");  pLfBoost = prm ("lfBoost");
    pLfAtten = prm ("lfAtten"); pMidFreq = prm ("midFreq"); pMidGain = prm ("midGain");
    pHfFreq = prm ("hfFreq");   pHfBoost = prm ("hfBoost"); pHfBw = prm ("hfBw");      pAttFreq = prm ("attFreq");
    pHfAtten = prm ("hfAtten"); pDrive = prm ("drive");     pChar = prm ("character"); pOutGain = prm ("outGain");
}

bool VoxTubeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out)
        return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void VoxTubeProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;

    memUpCoef   = coefFor (1.5, sr);
    memDownCoef = coefFor (6.0, sr);
    dcR = 1.0f - (float) (2.0 * vt::kPi * 20.0 / sr);

    for (int c = 0; c < 2; ++c)
    {
        for (auto* f : { &lowCutF[c], &scHp[c], &dsBand[c], &eqLfBoost[c], &eqLfAtten[c],
                         &eqMid[c], &eqHf[c], &eqHfAtten[c] })
            f->reset();

        satX1[c] = 0.0f; satF1[c] = 0.0;
        dcX1[c] = dcY1[c] = 0.0f;
    }

    detPow = grFast = grSlow = memory = dsPow = dsGr = 0.0f;
    inPow = outPow = 0.0f;
    meterIn.store (-60.0f); meterOut.store (-60.0f); meterGr.store (0.0f);

    inGainSm.reset (sr, 0.03);  inGainSm.setCurrentAndTargetValue (vt::dbToLin (pInGain->load()));
    outGainSm.reset (sr, 0.03); outGainSm.setCurrentAndTargetValue (vt::dbToLin (pOutGain->load()));
    makeupSm.reset (sr, 0.03);  makeupSm.setCurrentAndTargetValue (1.0f);
    mixSm.reset (sr, 0.03);     mixSm.setCurrentAndTargetValue (pMix->load() * 0.01f);
}

float VoxTubeProcessor::saturate (int c, float xf) noexcept
{
    // First-order antiderivative anti-aliasing of f(u) = tanh(k u + b) - tanh(b).
    const double k = satK, b = satB, x = xf;
    const double u = k * x + b;
    const double au = std::abs (u);
    const double logCosh = au + std::log1p (std::exp (-2.0 * au)) - 0.69314718055994531;
    const double F = logCosh / k - (double) satTanhB * x;

    const double dx = x - (double) satX1[c];
    double y;
    if (std::abs (dx) > 1.0e-7)
        y = (F - satF1[c]) / dx;
    else
        y = std::tanh (k * 0.5 * (x + (double) satX1[c]) + b) - (double) satTanhB;

    satX1[c] = xf;
    satF1[c] = F;
    return (float) (y * (double) satScale);
}

void VoxTubeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int nCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    if (nCh == 0 || numSamples == 0)
        return;

    const double fs = sr;

    // ---- parameters ---------------------------------------------------------
    const float thresh   = pThresh->load();
    const float ratio    = pRatio->load();
    const int   cmode    = (int) (pCMode->load() + 0.5f);          // 0 fixed, 1 fix/man, 2 manual
    const bool  autoOn   = pAuto->load() > 0.5f;
    const bool  eqPost   = pEqPost->load() > 0.5f;
    const float lowCut   = pLowCut->load();
    const float scHpf    = pScHpf->load();
    const float dsAmt    = pDsAmt->load();
    const float drive    = pDrive->load() * 0.01f;
    const float character = pChar->load() * 0.01f;

    inGainSm.setTargetValue (vt::dbToLin (pInGain->load()));
    outGainSm.setTargetValue (vt::dbToLin (pOutGain->load()));
    mixSm.setTargetValue (pMix->load() * 0.01f);

    float makeupDb = pGain->load();
    if (autoOn)
        makeupDb += juce::jmin (24.0f, 0.5f * (-thresh) * (1.0f - 1.0f / ratio));
    makeupSm.setTargetValue (vt::dbToLin (makeupDb));

    // ---- filters --------------------------------------------------------------
    const bool lowCutOn = lowCut > 20.5f;
    const bool scOn     = scHpf > 20.5f;
    const bool dsActive = dsAmt > 0.5f;

    const double lfF = kLfFreqs [juce::jlimit (0, 3, (int) (pLfFreq->load() + 0.5f))];
    const double hfF = kHfFreqs [juce::jlimit (0, 6, (int) (pHfFreq->load() + 0.5f))];
    const double atF = kAttFreqs[juce::jlimit (0, 2, (int) (pAttFreq->load() + 0.5f))];
    const double lfBoostDb = pLfBoost->load() * 1.6;      // 0..+16 dB
    const double lfAttenDb = -pLfAtten->load() * 1.2;     // 0..-12 dB
    const double hfBoostDb = pHfBoost->load() * 1.6;      // 0..+16 dB
    const double hfAttenDb = -pHfAtten->load() * 1.6;     // 0..-16 dB
    const double hfQ = 2.0 * std::pow (0.2, (double) pHfBw->load() / 10.0);   // sharp 2.0 .. broad 0.4
    const double midF = pMidFreq->load();
    const double midG = pMidGain->load();
    const double dsF = pDsFreq->load();

    for (int c = 0; c < 2; ++c)
    {
        if (lowCutOn) lowCutF[c].highPass (fs, lowCut, 0.7071); else lowCutF[c].identity();
        if (scOn)     scHp[c].highPass (fs, scHpf, 0.7071);     else scHp[c].identity();
        dsBand[c].bandPass (fs, dsF, 1.2);

        // Pultec-style low section: boost shelf plus a higher-corner attenuation shelf
        // (using both at once gives the classic bump-and-dip).
        eqLfBoost[c].lowShelf  (fs, lfF, lfBoostDb, 0.8);
        eqLfAtten[c].lowShelf  (fs, lfF * 2.0, lfAttenDb, 0.55);
        eqMid[c].peak          (fs, midF, midG, 1.0);
        eqHf[c].peak           (fs, hfF, hfBoostDb, hfQ);
        eqHfAtten[c].highShelf (fs, atF, hfAttenDb, 0.6);
    }

    // ---- de-esser / compressor coefficients --------------------------------
    const float dsThreshDb = -20.0f - 0.3f * dsAmt;
    const float dsDetCoef  = coefFor (0.001, fs);
    const float dsAtkCoef  = coefFor (0.0004, fs);
    const float dsRelCoef  = coefFor (0.05, fs);

    const float detCoef = coefFor (0.003, fs);
    const float attackMs  = (cmode == 2) ? pAttack->load() : 10.0f;
    const float atkCoef   = coefFor (attackMs * 0.001, fs);
    const float relManual = coefFor (pRelease->load() * 0.001, fs);
    const float relFastFixed = coefFor (0.08, fs);
    const float tauSlow   = 0.6f + 4.0f * memory;
    const float relSlowCoef = coefFor (tauSlow, fs);
    const bool  fixedRelease = (cmode == 0);

    const float slope = 1.0f - 1.0f / ratio;
    constexpr float kneeDb = 6.0f;
    const float meterCoef = coefFor (0.3, fs);

    // ---- saturation constants -------------------------------------------------
    const bool satOn = drive > 0.0005f;
    if (satOn)
    {
        satK = 1.0f + 6.0f * drive;
        satB = 0.5f * character;
        satTanhB = std::tanh (satB);
        const float refAmp = 0.25f;
        const float ref = 0.5f * (std::tanh (satK * refAmp + satB) - std::tanh (-satK * refAmp + satB));
        satScale = refAmp / ref;     // unity gain around -12 dBFS regardless of drive
    }

    float* ch[2] = { buffer.getWritePointer (0), nCh > 1 ? buffer.getWritePointer (1) : nullptr };

    for (int i = 0; i < numSamples; ++i)
    {
        const float inG = inGainSm.getNextValue();
        float x[2] = { 0.0f, 0.0f };
        float inPw = 0.0f;

        for (int c = 0; c < nCh; ++c)
        {
            const float v = ch[c][i] * inG;
            inPw += v * v;
            x[c] = lowCutF[c].process (v);
        }
        inPow += meterCoef * (inPw / (float) nCh - inPow);

        if (! eqPost)
            for (int c = 0; c < nCh; ++c)
                x[c] = eqProcess (c, x[c]);

        // ---- de-esser (band-limited gain reduction, stereo linked) -------------
        if (dsActive)
        {
            float bp[2] = { 0.0f, 0.0f };
            float pw = 0.0f;
            for (int c = 0; c < nCh; ++c)
            {
                bp[c] = dsBand[c].process (x[c]);
                pw += bp[c] * bp[c];
            }
            dsPow += dsDetCoef * (pw / (float) nCh - dsPow);

            const float over = vt::powToDb (dsPow) - dsThreshDb;
            const float target = over > 0.0f ? over * 0.75f : 0.0f;       // 4:1
            dsGr += (target > dsGr ? dsAtkCoef : dsRelCoef) * (target - dsGr);

            const float g = vt::dbToLin (-dsGr);
            for (int c = 0; c < nCh; ++c)
                x[c] -= (1.0f - g) * bp[c];
        }
        else
        {
            dsGr = 0.0f;
            dsPow = 0.0f;
        }

        // ---- compressor -----------------------------------------------------------
        float pw = 0.0f;
        for (int c = 0; c < nCh; ++c)
        {
            const float s = scHp[c].process (x[c]);
            pw += s * s;
        }
        detPow += detCoef * (pw / (float) nCh - detPow);

        const float over = vt::powToDb (detPow) - thresh;
        float grTarget = 0.0f;
        if (over > kneeDb * 0.5f)
            grTarget = slope * over;
        else if (over > -kneeDb * 0.5f)
        {
            const float t = over + kneeDb * 0.5f;
            grTarget = slope * t * t / (2.0f * kneeDb);
        }

        // Fixed mode: program-dependent release (fast stage + slow stage that grows with history).
        const float share = fixedRelease ? 0.5f * memory : 0.0f;
        const float tFast = grTarget * (1.0f - share);
        const float tSlow = grTarget * share;
        const float relFast = fixedRelease ? relFastFixed : relManual;

        grFast += (tFast > grFast ? atkCoef : relFast) * (tFast - grFast);
        grSlow += (tSlow > grSlow ? atkCoef : relSlowCoef) * (tSlow - grSlow);
        const float gr = grFast + grSlow;

        const float memTarget = juce::jlimit (0.0f, 1.0f, gr * 0.1f);
        memory += (memTarget > memory ? memUpCoef : memDownCoef) * (memTarget - memory);

        const float gLin   = vt::dbToLin (-gr);
        const float makeup = makeupSm.getNextValue();
        const float mixV   = mixSm.getNextValue();
        const float outG   = outGainSm.getNextValue();

        float outP = 0.0f;
        for (int c = 0; c < nCh; ++c)
        {
            const float dry = x[c];
            const float wet = dry * gLin * makeup;
            float y = dry + mixV * (wet - dry);               // real-time parallel compression

            if (eqPost)
                y = eqProcess (c, y);

            if (satOn)
            {
                const float s = saturate (c, y);
                y = s - dcX1[c] + dcR * dcY1[c];               // remove DC from the asymmetric stage
                dcX1[c] = s;
                dcY1[c] = y;
            }
            else
            {
                satX1[c] = 0.0f; satF1[c] = 0.0;
                dcX1[c] = dcY1[c] = 0.0f;
            }

            y *= outG;
            outP += y * y;
            ch[c][i] = y;
        }
        outPow += meterCoef * (outP / (float) nCh - outPow);
    }

    meterIn.store (vt::powToDb (inPow));
    meterOut.store (vt::powToDb (outPow));
    meterGr.store (grFast + grSlow);
}

juce::AudioProcessorEditor* VoxTubeProcessor::createEditor()
{
    return new VoxTubeEditor (*this);
}

int VoxTubeProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String VoxTubeProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, (int) presets().size()))
        return presets()[(size_t) index].name;
    return {};
}

void VoxTubeProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size()))
        return;

    currentProgram = index;

    for (auto* param : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (r->paramID != "meter")
                r->setValueNotifyingHost (r->getDefaultValue());

    for (const auto& v : presets()[(size_t) index].values)
        if (auto* r = apvts.getParameter (v.id))
            r->setValueNotifyingHost (r->convertTo0to1 (v.value));
}

void VoxTubeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VoxTubeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoxTubeProcessor();
}
