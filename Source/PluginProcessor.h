#pragma once
#include <JuceHeader.h>
#include "WaveEngine.h"
#include "SynthVoice.h"
#include "SynthSound.h"
#include "Arpeggiator.h"
#include "SampleOscillator.h"
#include "EvolutionaryDrift.h"
#include <array>
#include <unordered_map>

// ═══════════════════════════════════════════════════════════════════
//  PresetManager
// ═══════════════════════════════════════════════════════════════════
class PresetManager
{
public:
    // Standard-Kategorien (werden immer angeboten, auch wenn der Ordner noch fehlt)
    static juce::StringArray getDefaultCategories()
    {
        return { "Bass", "Lead", "Pad", "Drone", "Pluck",
                 "Dark", "Organic", "Broken", "Chaos", "Experiment",
                 "ARP", "Stutter" };
    }
    // Alle Kategorien = Standard-Kategorien + jeder Unterordner im Preset-Ordner.
    // Neue Kategorie anlegen = einfach im Finder einen Ordner erstellen.
    static juce::StringArray getCategories()
    {
        auto cats = getDefaultCategories();
        auto root = getPresetRoot();
        if (root.isDirectory())
            for (auto& d : root.findChildFiles (juce::File::findDirectories, false))
            {
                auto n = d.getFileName();
                if (n.isNotEmpty() && ! n.startsWithChar ('.'))
                    cats.addIfNotAlreadyThere (n, true);
            }
        cats.sortNatural();
        return cats;
    }
    // ~/Documents/Fraktal612/Presets
    // Beim ersten Start werden vorhandene Presets aus ~/Documents/Fraktal611
    // einmalig hierher kopiert (der alte Ordner bleibt unangetastet).
    static juce::File getPresetRoot()
    {
        auto docs = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
        auto root = docs.getChildFile ("Fraktal612").getChildFile ("Presets");
        static bool migrated = false;
        if (! migrated)
        {
            migrated = true;
            auto oldRoot = docs.getChildFile ("Fraktal611").getChildFile ("Presets");
            if (! root.exists() && oldRoot.isDirectory())
                oldRoot.copyDirectoryTo (root);
        }
        return root;
    }
    static juce::File getPresetDir (const juce::String& category)
    {
        return getPresetRoot().getChildFile (category);
    }
    static juce::StringArray getPresetsInCategory (const juce::String& category)
    {
        juce::StringArray names;
        auto dir = getPresetDir (category);
        if (dir.exists())
            for (auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.xml"))
                names.add (f.getFileNameWithoutExtension());
        names.sort (true);
        return names;
    }
    // ── Samples ───────────────────────────────────────────────────
    // Alle Samples gehören nach ~/Documents/Fraktal612/Samples (Unterordner erlaubt).
    // In Presets wird der Pfad dann RELATIV gespeichert ("Samples/Drums/kick.wav"),
    // damit Presets auf jedem Rechner funktionieren (auch nach Installation).
    static juce::File getSamplesRoot()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("Fraktal612").getChildFile ("Samples");
    }

    // Absoluten Pfad in Speicherform umwandeln
    static juce::String toStoredPath (const juce::String& absolutePath)
    {
        if (absolutePath.isEmpty()) return {};
        juce::File f (absolutePath);
        auto root = getSamplesRoot();
        if (f.isAChildOf (root))
            return "Samples/" + f.getRelativePathFrom (root).replaceCharacter ('\\', '/');
        return absolutePath; // liegt woanders → absolut speichern (nur auf diesem Rechner sicher)
    }

    // Gespeicherten Pfad wieder in eine Datei auflösen.
    // Findet er die Datei nicht, sucht er im Samples-Ordner nach dem Dateinamen.
    static juce::File resolveSample (const juce::String& stored)
    {
        if (stored.isEmpty()) return {};
        auto root = getSamplesRoot();
        juce::File f;
        if (stored.startsWith ("Samples/"))
            f = root.getChildFile (stored.substring (8));
        else if (juce::File::isAbsolutePath (stored))
            f = juce::File (stored);
        if (f.existsAsFile()) return f;

        auto fileName = stored.fromLastOccurrenceOf ("/", false, false)
                              .fromLastOccurrenceOf ("\\", false, false);
        if (fileName.isNotEmpty() && root.isDirectory())
        {
            auto hits = root.findChildFiles (juce::File::findFiles, true, fileName);
            if (! hits.isEmpty()) return hits.getFirst();
        }
        return f; // existiert nicht → Editor zeigt "not found"
    }

    static bool savePreset (juce::AudioProcessorValueTreeState& apvts,
                            const juce::String& category, const juce::String& name,
                            const juce::String& samplePath1 = {},
                            const juce::String& samplePath2 = {})
    {
        auto dir = getPresetDir (category);
        dir.createDirectory();
        auto state = apvts.copyState();
        auto xml   = state.createXml();
        if (!xml) return false;
        xml->setAttribute ("presetCategory", category);
        xml->setAttribute ("presetName",     name);
        // Sample-Pfade mitspeichern (SMP 1 und SMP 2, leer = kein Sample)
        if (samplePath1.isNotEmpty()) xml->setAttribute ("samplePath",  toStoredPath (samplePath1));
        if (samplePath2.isNotEmpty()) xml->setAttribute ("samplePath2", toStoredPath (samplePath2));
        return xml->writeTo (dir.getChildFile (name + ".xml"));
    }

    struct PresetSamples { bool loaded = false; juce::String sample1, sample2; };

    // Lädt das Preset; gibt die gespeicherten Sample-Pfade zurück
    static PresetSamples loadPreset (juce::AudioProcessorValueTreeState& apvts,
                                     const juce::String& category, const juce::String& name)
    {
        PresetSamples r;
        auto file = getPresetDir (category).getChildFile (name + ".xml");
        if (!file.existsAsFile()) return r;
        auto xml = juce::XmlDocument::parse (file);
        if (!xml) return r;
        auto tree = juce::ValueTree::fromXml (*xml);
        if (!tree.isValid()) return r;
        apvts.replaceState (tree);
        r.loaded  = true;
        r.sample1 = xml->getStringAttribute ("samplePath",  {});
        r.sample2 = xml->getStringAttribute ("samplePath2", {});
        return r;
    }
};

// ═══════════════════════════════════════════════════════════════════
//  PluginProcessor
// ═══════════════════════════════════════════════════════════════════
class Fraktal612AudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int SCOPE_SIZE = 1024;

    // ── Random-Locks: gesperrte Module werden von RANDOM ausgelassen ──
    enum LockId { LockOsc1=0, LockOsc2, LockFilter, LockADSR, LockFX, LockLFO2, LockMaster, NUM_LOCKS };
    // Fenstergröße (Skalierung) des Editors – wird mit dem Projekt gespeichert
    float getUiScale() const      { return uiScale; }
    void  setUiScale (float s)    { uiScale = s; }

    bool isLocked (int id) const        { return id>=0 && id<NUM_LOCKS && randomLocks[(size_t)id]; }
    void setLocked (int id, bool l)     { if(id>=0 && id<NUM_LOCKS) randomLocks[(size_t)id]=l; }

    Fraktal612AudioProcessor();
    ~Fraktal612AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Fraktal612"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // MIDI-Learn
    void startMidiLearn (const juce::String& paramId);
    bool isMidiLearnActive() const { return midiLearnActive; }
    const std::unordered_map<int,juce::String>& getCCMap() const { return ccMap; }
    void panic();  // Alle Noten stoppen

    // Scope
    void getScopeData (std::array<float, SCOPE_SIZE>& out);

    // Synth-Zugriff für Editor
    juce::Synthesiser&    getSynth()         { return synth; }
    SharedSampleBuffer&   getSharedSample()  { return sharedSample; }
    SharedSampleBuffer&   getSharedSample2() { return sharedSample2; }

    // Keyboard State für Editor
    juce::MidiKeyboardState keyboardState;

    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    void applyMidiLearnCC (const juce::MidiBuffer&);

    juce::Synthesiser  synth;
    WaveEngine         waveEngine;
    Arpeggiator        arp;
    SharedSampleBuffer sharedSample;
    SharedSampleBuffer sharedSample2;   // SMP 2 (vorher global → wurde von allen Instanzen geteilt)

    // Globaler Delay + Reverb (stereo, post-mix)
    static constexpr int DELAY_BUF_SIZE = 131072; // ~3s @ 44100, Potenz von 2
    float globalDelayLine[2][DELAY_BUF_SIZE] = {};
    float globalReverbBuf[2][4]              = {};
    int   globalDelayWrite                   = 0;

    // Scope
    std::array<float, SCOPE_SIZE> scopeBuffer {};
    int                           scopeWritePos = 0;
    juce::CriticalSection         scopeLock;
    juce::AudioBuffer<float>      oscBuffer;

    // MIDI-Learn
    bool              midiLearnActive  = false;
    juce::String      midiLearnParamId;
    std::unordered_map<int, juce::String> ccMap;

    // Random-Locks (werden mit dem DAW-Projekt gespeichert, nicht in Presets)
    std::array<bool, NUM_LOCKS> randomLocks {};
    float uiScale = 0.f;   // 0 = noch nicht gewählt → passend zum Bildschirm

    EvolutionaryDrift drift;  // lebt im Audio-Thread
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Fraktal612AudioProcessor)
};
