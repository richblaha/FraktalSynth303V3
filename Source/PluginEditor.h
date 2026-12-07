#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "FraktalLookAndFeel.h"

class OscilloscopeComponent : public juce::Component, public juce::Timer
{
public:
    OscilloscopeComponent(Fraktal612AudioProcessor& p):proc(p){startTimerHz(30);}
    void timerCallback() override { proc.getScopeData(scopeData); repaint(); }
    void paint(juce::Graphics& g) override
    {
        auto b=getLocalBounds().toFloat();
        g.fillAll(juce::Colour(0xFF141517));
        g.setColour(juce::Colour(0xFF2C2E33)); g.drawRect(b,1.f);
        g.setColour(juce::Colour(0xFF23252A));
        g.drawHorizontalLine((int)b.getCentreY(),b.getX(),b.getRight());
        juce::Path p; bool started=false;
        float cy=b.getCentreY(), w=b.getWidth();
        for(int i=0;i<Fraktal612AudioProcessor::SCOPE_SIZE;++i){
            float x=b.getX()+(float)i/Fraktal612AudioProcessor::SCOPE_SIZE*w;
            float y=cy-scopeData[i]*cy*0.82f;
            if(!started){p.startNewSubPath(x,y);started=true;}else p.lineTo(x,y);
        }
        g.setColour(juce::Colour(0xFFC8FF00));
        g.strokePath(p,juce::PathStrokeType(1.2f));
    }
private:
    Fraktal612AudioProcessor& proc;
    std::array<float,Fraktal612AudioProcessor::SCOPE_SIZE> scopeData{};
};

// ═══════════════════════════════════════════════════════════════════
//  MidiLearnSlider – Knob mit MIDI-Learn (Rechtsklick)
//  NEU: Zoom beim Bearbeiten. Der Knob, an dem gerade gedreht wird,
//  wächst weich auf ZOOM_SCALE und gleitet danach zurück.
//  Die Maus-Koordinaten werden "entzoomt", damit sich die Drag-
//  Empfindlichkeit durch das Vergrößern nicht verändert.
// ═══════════════════════════════════════════════════════════════════
class MidiLearnSlider : public juce::Slider, private juce::Timer
{
public:
    static constexpr float ZOOM_SCALE   = 1.35f; // wie stark der Knob wächst
    static constexpr int   WHEEL_HOLD_MS = 450;  // Nachlaufzeit nach Mausrad

    MidiLearnSlider(Fraktal612AudioProcessor& p,const juce::String& id)
        :proc(p),paramId(id){}

    void mouseDown(const juce::MouseEvent& e) override
    {
        if(e.mods.isRightButtonDown()){
            juce::PopupMenu m;
            m.addItem(1,"MIDI Learn");
            for(auto& kv:proc.getCCMap())
                if(kv.second==paramId) m.addItem(2,"Clear CC "+juce::String(kv.first));
            m.showMenuAsync(juce::PopupMenu::Options(),[this](int r){
                if(r==1)proc.startMidiLearn(paramId);});
            return;
        }
        mouseHeld=true;
        setZoomTarget(ZOOM_SCALE);
        juce::Slider::mouseDown(unzoom(e));
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if(e.mods.isRightButtonDown()) return;
        juce::Slider::mouseDrag(unzoom(e));
    }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if(e.mods.isRightButtonDown()) return;
        juce::Slider::mouseUp(unzoom(e));
        mouseHeld=false;
        setZoomTarget(1.0f);
    }
    void mouseDoubleClick(const juce::MouseEvent& e) override { juce::Slider::mouseDoubleClick(unzoom(e)); }
    void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& w) override
    {
        setZoomTarget(ZOOM_SCALE);
        wheelHoldUntil=juce::Time::getMillisecondCounter()+(juce::uint32)WHEEL_HOLD_MS;
        juce::Slider::mouseWheelMove(unzoom(e),w);
    }

private:
    // Lokale Position so umrechnen, als wäre der Knob nicht vergrößert
    juce::MouseEvent unzoom(const juce::MouseEvent& e) const
    {
        if(std::abs(scale-1.f)<0.0001f) return e;
        auto c=getLocalBounds().toFloat().getCentre();
        return e.withNewPosition(c+(e.position-c)*scale);
    }

    void setZoomTarget(float t)
    {
        target=t;
        if(t>1.f) toFront(false);
        if(!isTimerRunning()) startTimerHz(60);
    }

    void timerCallback() override
    {
        // Mausrad: nach kurzer Pause wieder verkleinern
        if(!mouseHeld && target>1.f && wheelHoldUntil!=0
           && juce::Time::getMillisecondCounter()>wheelHoldUntil){
            target=1.f; wheelHoldUntil=0;
        }
        const float speed=(target>scale)?0.35f:0.22f; // rein schnell, raus sanft
        scale+=(target-scale)*speed;
        if(std::abs(target-scale)<0.002f) scale=target;
        applyScale();
        if(scale==target && (target==1.f || wheelHoldUntil==0)) stopTimer();
    }

    void applyScale()
    {
        if(scale==1.f){ setTransform({}); return; }
        auto c=getBounds().toFloat().getCentre(); // Mittelpunkt im Parent
        setTransform(juce::AffineTransform::scale(scale,scale,c.x,c.y));
    }

    Fraktal612AudioProcessor& proc; juce::String paramId;
    float scale=1.f, target=1.f;
    bool  mouseHeld=false;
    juce::uint32 wheelHoldUntil=0;
};

// ═══════════════════════════════════════════════════════════════════
//  LockButton – kleines Schloss im Sektions-Header.
//  Gesperrt (zu) = Modul wird von RANDOM nicht verändert.
// ═══════════════════════════════════════════════════════════════════
class LockButton : public juce::Button
{
public:
    LockButton():juce::Button("lock")
    {
        setClickingTogglesState(true);
        setTooltip("Lock: exclude this module from RANDOM");
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    void setAccent(juce::Colour c){accent=c;repaint();}

    void paintButton(juce::Graphics& g,bool over,bool) override
    {
        const bool locked=getToggleState();
        auto b=getLocalBounds().toFloat().reduced(1.5f);
        const float bw=juce::jmin(b.getWidth(),11.f), bh=7.f;
        juce::Rectangle<float> body(b.getCentreX()-bw*0.5f,b.getBottom()-bh,bw,bh);
        juce::Colour c=locked?accent:juce::Colour(0xFF8A8D93).withAlpha(over?0.95f:0.6f);

        // Bügel: zu = mittig, offen = nach oben/rechts verschoben
        const float sw=bw*0.62f, sh=6.f;
        float sx=body.getCentreX()-sw*0.5f, sy=body.getY()-sh;
        if(!locked){ sx+=bw*0.28f; sy-=2.f; }
        juce::Path shackle;
        shackle.startNewSubPath(sx,body.getY()+(locked?0.f:-2.f));
        shackle.lineTo(sx,sy+sw*0.5f);
        shackle.addArc(sx,sy,sw,sw,-juce::MathConstants<float>::halfPi,juce::MathConstants<float>::halfPi);
        shackle.lineTo(sx+sw,body.getY());
        g.setColour(c);
        g.strokePath(shackle,juce::PathStrokeType(1.4f));

        if(locked){ g.fillRoundedRectangle(body,1.5f); }
        else      { g.drawRoundedRectangle(body.reduced(0.5f),1.5f,1.2f); }
        // Schlüsselloch
        g.setColour(locked?juce::Colour(0xFF1C1E21):c);
        g.fillEllipse(body.getCentreX()-1.f,body.getCentreY()-1.2f,2.f,2.f);
    }
private:
    juce::Colour accent{0xFFC8FF00};
};

// ═══════════════════════════════════════════════════════════════════
//  ConfirmOverlay – Sicherheitsabfrage im Look des Synths
//  (z. B. "Preset überschreiben?"). Enter = Ja, Esc = Abbrechen.
// ═══════════════════════════════════════════════════════════════════
class ConfirmOverlay : public juce::Component
{
public:
    ConfirmOverlay()
    {
        for (auto* b : { &yesBtn, &noBtn })
        {
            b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xFF1E2024));
            addAndMakeVisible (b);
        }
        yesBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xFFFF4488));
        noBtn .setColour (juce::TextButton::textColourOffId, juce::Colour (0xFFC8FF00));
        yesBtn.onClick = [this] { finish (true);  };
        noBtn .onClick = [this] { finish (false); };
        setWantsKeyboardFocus (true);
    }

    // danger = true  → pinke Warnung (z. B. Überschreiben)
    // danger = false → normale Bestätigung (grün)
    void show (const juce::String& titleText, const juce::String& messageText,
               const juce::String& yesText, std::function<void()> onYes, bool danger = true)
    {
        title = titleText; message = messageText; callback = std::move (onYes);
        accent = danger ? juce::Colour (0xFFFF4488) : juce::Colour (0xFFC8FF00);
        yesBtn.setButtonText (yesText);
        yesBtn.setColour (juce::TextButton::textColourOffId, accent);
        noBtn .setColour (juce::TextButton::textColourOffId, juce::Colour (0xFFB8BBC1));
        if (auto* p = getParentComponent()) setBounds (p->getLocalBounds());
        setVisible (true);
        toFront (true);
        grabKeyboardFocus();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.55f));
        auto pr = panel().toFloat();
        g.setColour (juce::Colour (0xFF2A2C31)); g.fillRoundedRectangle (pr, 6.f);
        g.setColour (accent.withAlpha (0.8f)); g.drawRoundedRectangle (pr, 6.f, 1.2f);
        auto tr = panel().reduced (18, 14);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions ("Helvetica Neue", 14.f, juce::Font::bold));
        g.drawText (title, tr.removeFromTop (22), juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xFFB8BBC1));
        g.setFont (juce::FontOptions ("Helvetica Neue", 11.5f, juce::Font::plain));
        g.drawFittedText (message, tr.removeFromTop (44), juce::Justification::topLeft, 3);
    }
    void resized() override
    {
        auto r = panel().reduced (18, 14).removeFromBottom (26);
        noBtn .setBounds (r.removeFromRight (110));
        r.removeFromRight (10);
        yesBtn.setBounds (r.removeFromRight (130));
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { finish (false); return true; }
        if (k == juce::KeyPress::returnKey) { finish (true);  return true; }
        return true; // sonst nichts durchlassen, solange der Dialog offen ist
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! panel().contains (e.getPosition())) finish (false); // Klick daneben = Abbrechen
    }

private:
    juce::Rectangle<int> panel() const { return getLocalBounds().withSizeKeepingCentre (380, 136); }
    void finish (bool yes)
    {
        setVisible (false);
        auto cb = std::move (callback); callback = nullptr;
        if (yes && cb) cb();
    }
    juce::String title, message;
    juce::Colour accent { 0xFFFF4488 };
    std::function<void()> callback;
    juce::TextButton yesBtn { "OK" }, noBtn { "Cancel" };
};

// ComboBox, die ihre Einträge direkt vor dem Aufklappen aktualisieren kann
// (neue Preset-Ordner erscheinen so sofort, ohne Neustart)
class RefreshingComboBox : public juce::ComboBox
{
public:
    std::function<void()> beforePopup;
    void showPopup() override { if (beforePopup) beforePopup(); juce::ComboBox::showPopup(); }
};

// ═══════════════════════════════════════════════════════════════════
//  Fraktal612MainView – die komplette Oberfläche in Originalgröße
//  (980 × 960). Sie wird vom Editor unten als Ganzes skaliert.
// ═══════════════════════════════════════════════════════════════════
class Fraktal612MainView : public juce::Component,
                           public juce::Timer
{
public:
    static constexpr int DESIGN_W = 980, DESIGN_H = 960;   // Originalgröße
    explicit Fraktal612MainView(Fraktal612AudioProcessor&);
    ~Fraktal612MainView() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    Fraktal612AudioProcessor& processor;
    FraktalLookAndFeel laf;
    // Hintergrund: dunkles, edles Anthrazit statt Fast-Schwarz
    const juce::Colour C_BG{0xFF26282C},C_BG_TOP{0xFF2C2E33},C_BG_BOT{0xFF212327},
                       C_ACCENT{0xFFC8FF00},C_DIM{0xFF3A3D43},C_MUTED{0xFF73777E};

    OscilloscopeComponent scope{processor};
    juce::MidiKeyboardComponent keyboard{processor.keyboardState,
        juce::MidiKeyboardComponent::horizontalKeyboard};

    // ── ComboBoxes ────────────────────────────────────────────────
    juce::ComboBox waveSelector,wave2Selector;
    juce::ComboBox osc1OctBox,osc2OctBox;
    juce::ComboBox filterTypeBox;
    juce::ComboBox stutterModeBox,stutterDivBox;
    juce::ComboBox lfo2TargetBox;
    juce::ComboBox arpModeBox,arpDivBox,arpOctBox;
    juce::ComboBox smpRootBox,smpLoopBox;
    juce::ComboBox smp2RootBox;

    // ── Toggles ───────────────────────────────────────────────────
    juce::ToggleButton osc1OnBtn{""},osc2OnBtn{""}; // Section-Header zeigt "OSC 1/2" bereits
    juce::ToggleButton osc3OnBtn{""}, osc4OnBtn{""};
    juce::ToggleButton osc1FOnBtn{"LP"},osc1FHPBtn{"HP"};
    juce::ToggleButton osc2FOnBtn{"LP"},osc2FHPBtn{"HP"};
    juce::ToggleButton smp1FOnBtn{"FILT"}, smp2FOnBtn{"FILT"};
    juce::ToggleButton secFilterBtn{"FILTER"},secFXBtn{"FX"},secLFO2Btn{"LFO2"};
    juce::ToggleButton monoBtn{"MONO"};
    juce::TextButton   panicBtn{"PANIC"};
    juce::ToggleButton arpOnBtn{"ARP ON"};

    // ── Knobs OSC1 ────────────────────────────────────────────────
    MidiLearnSlider pwmKnob     {processor,"pwm"},     osc1VolKnob  {processor,"osc1Vol"};
    MidiLearnSlider gran1Knob   {processor,"gran1"},   gran2Knob    {processor,"gran2"};
    MidiLearnSlider osc1FCKnob  {processor,"osc1FilterCutoff"};
    // OSC2
    MidiLearnSlider osc2VolKnob {processor,"osc2Vol"}, osc2DetKnob  {processor,"osc2Detune"};
    MidiLearnSlider osc2PwmKnob {processor,"osc2Pwm"};
    MidiLearnSlider osc2FCKnob  {processor,"osc2FilterCutoff"};
    // FILTER
    MidiLearnSlider cutoffKnob    {processor,"cutoff"},   resonanceKnob{processor,"resonance"};
    MidiLearnSlider filterEnvKnob {processor,"filterEnvAmt"},driveKnob{processor,"drive"};
    MidiLearnSlider lfoRateKnob   {processor,"lfoRate"},  lfoDepthKnob {processor,"lfoDepth"};
    // ADSR
    MidiLearnSlider attackKnob  {processor,"attack"},  decayKnob  {processor,"decay"};
    MidiLearnSlider sustainKnob {processor,"sustain"}, releaseKnob{processor,"release"};
    MidiLearnSlider portaKnob   {processor,"portamento"};
    // FX
    MidiLearnSlider chaosKnob    {processor,"chaos"},    chaos2Knob   {processor,"chaos2"};
    MidiLearnSlider stutterKnob  {processor,"stutter"},  morphKnob    {processor,"morph"};
    MidiLearnSlider morphAutoKnob{processor,"morphAuto"},phaseDestKnob{processor,"phaseDest"};
    MidiLearnSlider timeFoldKnob {processor,"timeFold"};
    // SMP1
    MidiLearnSlider osc3VolKnob  {processor,"osc3Vol"},  smpStartKnob {processor,"smpStart"};
    MidiLearnSlider smpEndKnob   {processor,"smpEnd"},   smp1FCKnob   {processor,"smp1FilterCutoff"};
    // SMP2
    MidiLearnSlider osc4VolKnob  {processor,"osc4Vol"},  smp2StartKnob{processor,"smp2Start"};
    MidiLearnSlider smp2EndKnob  {processor,"smp2End"};
    MidiLearnSlider smp2GrainKnob{processor,"smp2GrainRate"};
    MidiLearnSlider smp2AccKnob  {processor,"smp2StutterAcc"};
    MidiLearnSlider smp2FCKnob   {processor,"smp2FilterCutoff"};
    // LFO2
    MidiLearnSlider lfo2AttackKnob {processor,"lfo2Attack"}, lfo2DecayKnob  {processor,"lfo2Decay"};
    MidiLearnSlider lfo2RateKnob   {processor,"lfo2Rate"},   lfo2DepthKnob  {processor,"lfo2Depth"};
    MidiLearnSlider lfo2SustainKnob{processor,"lfo2Sustain"},lfo2ReleaseKnob{processor,"lfo2Release"};
    // MASTER
    MidiLearnSlider delayMixKnob {processor,"delayMix"},  delayTimeKnob{processor,"delayTime"};
    MidiLearnSlider delayFBKnob  {processor,"delayFeedback"};
    MidiLearnSlider reverbMixKnob{processor,"reverbMix"}, reverbSizeKnob{processor,"reverbSize"};
    MidiLearnSlider uniDetuneKnob{processor,"unisonDetune"},uniSpreadKnob{processor,"unisonSpread"};
    MidiLearnSlider volumeKnob   {processor,"volume"};

    // ── Labels ────────────────────────────────────────────────────
    juce::Label pwmLabel,osc1VolLabel,gran1Label,gran2Label,osc1FCLabel;
    juce::Label osc2VolLabel,osc2DetLabel,osc2PwmLabel,osc2FCLabel;
    juce::Label cutoffLabel,resonanceLabel,filterEnvLabel,driveLabel,lfoRateLabel,lfoDepthLabel;
    juce::Label attackLabel,decayLabel,sustainLabel,releaseLabel,portaLabel;
    juce::Label chaosLabel,chaos2Label,stutterLabel,morphLabel,morphAutoLabel,phaseDestLabel,timeFoldLabel;
    juce::Label osc3VolLabel,smpStartLabel,smpEndLabel,smp1FCLabel;
    juce::Label osc4VolLabel,smp2StartLabel,smp2EndLabel,smp2GrainLabel,smp2AccLabel,smp2FCLabel;
    juce::Label lfo2AttackLabel,lfo2DecayLabel,lfo2RateLabel,lfo2DepthLabel,lfo2SustainLabel,lfo2ReleaseLabel;
    juce::Label delayMixLabel,delayTimeLabel,delayFBLabel,reverbMixLabel,reverbSizeLabel;
    juce::Label uniDetuneLabel,uniSpreadLabel,volumeLabel;

    // ── Sample file labels + buttons ──────────────────────────────
    juce::Label      smpFileLabel, smp2FileLabel;
    juce::TextButton smpLoadBtn{"LOAD SAMPLE"}, smp2LoadBtn{"LOAD SAMPLE"};
    std::unique_ptr<juce::FileChooser> fileChooser, fileChooser2;

    // ── Preset ────────────────────────────────────────────────────
    RefreshingComboBox presetCategoryBox;
    juce::ComboBox   presetNameBox;
    juce::TextButton presetSaveBtn{"SAVE"},presetLoadBtn{"LOAD"},randomBtn{"RANDOM"},undoBtn{"UNDO"};
    // Verlauf für UNDO: Zustand vor jedem RANDOM und vor jedem Preset-Laden
    std::vector<juce::ValueTree> undoHistory;
    static constexpr size_t UNDO_STEPS = 30;
    void pushUndo();
    void undo();
    juce::TextEditor presetNameEdit;

    // ── Attachments ───────────────────────────────────────────────
    using SA=juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA=juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<CA> waveAttach,wave2Attach,osc1OctAttach,osc2OctAttach;
    std::unique_ptr<CA> filterTypeAttach,stutterModeAttach,stutterDivAttach;
    std::unique_ptr<CA> lfo2TargetAttach,arpModeAttach,arpDivAttach,arpOctAttach;
    std::unique_ptr<CA> smpRootAttach,smpLoopAttach,smp2RootAttach;
    std::unique_ptr<BA> osc1OnAttach,osc2OnAttach,osc3OnAttach,osc4OnAttach;
    std::unique_ptr<BA> osc1FOnAttach,osc1FHPAttach,osc2FOnAttach,osc2FHPAttach;
    std::unique_ptr<BA> smp1FOnAttach,smp2FOnAttach;
    std::unique_ptr<BA> secFilterAttach,secFXAttach,secLFO2Attach,arpOnAttach,monoAttach;
    std::unique_ptr<SA> pwmAttach,osc1VolAttach,gran1Attach,gran2Attach,osc1FCAttach;
    std::unique_ptr<SA> osc2VolAttach,osc2DetAttach,osc2PwmAttach,osc2FCAttach;
    std::unique_ptr<SA> cutoffAttach,resonanceAttach,filterEnvAttach,driveAttach;
    std::unique_ptr<SA> lfoRateAttach,lfoDepthAttach;
    std::unique_ptr<SA> attackAttach,decayAttach,sustainAttach,releaseAttach,portaAttach;
    std::unique_ptr<SA> chaosAttach,chaos2Attach,stutterAttach,morphAttach;
    std::unique_ptr<SA> morphAutoAttach,phaseDestAttach,timeFoldAttach;
    std::unique_ptr<SA> osc3VolAttach,smpStartAttach,smpEndAttach,smp1FCAttach;
    std::unique_ptr<SA> osc4VolAttach,smp2StartAttach,smp2EndAttach;
    std::unique_ptr<SA> smp2GrainAttach,smp2AccAttach,smp2FCAttach;
    std::unique_ptr<SA> lfo2AttackAttach,lfo2DecayAttach,lfo2RateAttach,lfo2DepthAttach;
    std::unique_ptr<SA> lfo2SustainAttach,lfo2ReleaseAttach;
    std::unique_ptr<SA> delayMixAttach,delayTimeAttach,delayFBAttach;
    std::unique_ptr<SA> reverbMixAttach,reverbSizeAttach;
    std::unique_ptr<SA> uniDetuneAttach,uniSpreadAttach,volumeAttach;


    // ══════════════════════════════════════════════════════════════
    // ROW 3: Advanced Features
    // ══════════════════════════════════════════════════════════════

    // ── Lorenz Navigator ─────────────────────────────────────────
    MidiLearnSlider lorenzSigmaKnob{processor,"lorenzSigma"};
    MidiLearnSlider lorenzRhoKnob  {processor,"lorenzRho"};
    MidiLearnSlider lorenzBetaKnob {processor,"lorenzBeta"};
    MidiLearnSlider lorenzDtKnob   {processor,"lorenzDt"};
    juce::Label lorenzSigmaLabel, lorenzRhoLabel, lorenzBetaLabel, lorenzDtLabel;

    // ── Gray-Scott RD Oscillator ──────────────────────────────────
    juce::ToggleButton gsOnBtn{"GS"};
    MidiLearnSlider gsFeedKnob{processor,"gsFeed"}, gsKillKnob{processor,"gsKill"};
    MidiLearnSlider gsDaKnob  {processor,"gsDa"},   gsDbKnob  {processor,"gsDb"};
    MidiLearnSlider gsVolKnob {processor,"gsVol"};
    juce::Label gsFeedLabel, gsKillLabel, gsDaLabel, gsDbLabel, gsVolLabel;

    // ── Weierstrass ───────────────────────────────────────────────
    MidiLearnSlider weiDimKnob{processor,"weiDimension"};
    juce::ComboBox  weiLacBox, weiDepthBox;
    juce::Label     weiDimLabel;

    // ── Evolutionary Drift ────────────────────────────────────────
    juce::ToggleButton driftOnBtn{"DRIFT"};
    MidiLearnSlider driftSpeedKnob{processor,"driftSpeed"};
    MidiLearnSlider driftRangeKnob{processor,"driftRange"};
    juce::ComboBox  driftModeBox;
    juce::Label     driftSpeedLabel, driftRangeLabel;

    // ── Poly-Temporal LFO Multiplikatoren ─────────────────────────
    juce::ComboBox lfoMultBox, lfo2MultBox;
    juce::Label    lfoMultLabel, lfo2MultLabel;

    // ── Row 3 Attachments ─────────────────────────────────────────
    std::unique_ptr<SA> lorenzSigmaAttach, lorenzRhoAttach, lorenzBetaAttach, lorenzDtAttach;
    std::unique_ptr<SA> gsFeedAttach, gsKillAttach, gsDaAttach, gsDbAttach, gsVolAttach;
    std::unique_ptr<SA> weiDimAttach, driftSpeedAttach, driftRangeAttach;
    std::unique_ptr<CA> weiLacAttach, weiDepthAttach, driftModeAttach;
    std::unique_ptr<CA> lfoMultAttach, lfo2MultAttach;
    std::unique_ptr<BA> gsOnAttach, driftOnAttach;

    // ── Random-Locks (ein Schloss pro Modul) ──────────────────────
    std::array<LockButton,Fraktal612AudioProcessor::NUM_LOCKS> lockBtns;
    juce::TooltipWindow tooltipWindow{this,600};
    ConfirmOverlay      confirmOverlay;   // Sicherheitsabfragen (z. B. Überschreiben)

    void styleKnob(juce::Slider&,juce::Label&,const juce::String&,juce::Colour);
    void styleCombo(juce::ComboBox&,juce::Colour);
    void styleToggle(juce::ToggleButton&,juce::Colour);
    void drawSection(juce::Graphics&,const juce::String&,juce::Rectangle<int>,juce::Colour,bool on=true);
    void refreshPresetList();
    void refreshCategories();
    void applyPresetSample(int slot,const juce::String& stored);
    void randomiseAll();
    void updateKeyboardColour();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Fraktal612MainView)
};

// ═══════════════════════════════════════════════════════════════════
//  Editor-Fenster: frei skalierbar (Ecke ziehen), Seitenverhältnis
//  bleibt fest. Die ganze Oberfläche wird proportional mitskaliert.
//  Die gewählte Größe wird im Projekt gespeichert.
// ═══════════════════════════════════════════════════════════════════
class Fraktal612AudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    static constexpr float MIN_SCALE = 0.45f, MAX_SCALE = 1.6f;

    explicit Fraktal612AudioProcessorEditor (Fraktal612AudioProcessor& p)
        : juce::AudioProcessorEditor (&p), proc (p), view (p)
    {
        constexpr int DW = Fraktal612MainView::DESIGN_W, DH = Fraktal612MainView::DESIGN_H;
        float s = proc.getUiScale();     // vor allem anderen lesen (setResizeLimits ruft resized() auf)
        addAndMakeVisible (view);
        view.setBounds (0, 0, DW, DH);

        setResizable (true, true);
        setResizeLimits (juce::roundToInt (DW * MIN_SCALE), juce::roundToInt (DH * MIN_SCALE),
                         juce::roundToInt (DW * MAX_SCALE), juce::roundToInt (DH * MAX_SCALE));
        if (auto* c = getConstrainer())
            c->setFixedAspectRatio ((double) DW / (double) DH);

        // Startgröße: zuletzt gewählte Größe, sonst passend zum Bildschirm
        if (s <= 0.f)
        {
            s = 1.f;
            if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            {
                auto area = d->userArea;
                s = juce::jmin (1.f, (area.getHeight() - 110) / (float) DH,
                                     (area.getWidth()  -  60) / (float) DW);
            }
        }
        s = juce::jlimit (MIN_SCALE, MAX_SCALE, s);
        setSize (juce::roundToInt (DW * s), juce::roundToInt (DH * s));
    }

    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xFF212327)); }

    void resized() override
    {
        const float s = (float) getWidth() / (float) Fraktal612MainView::DESIGN_W;
        view.setTransform (juce::AffineTransform::scale (s));
        proc.setUiScale (s);
    }

private:
    Fraktal612AudioProcessor& proc;
    Fraktal612MainView view;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Fraktal612AudioProcessorEditor)
};
