#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/Engine.h"
#include "Presets/FactoryPresets.h"
#include <array>
#include <atomic>

class RiseCutProcessor : public juce::AudioProcessor {
public:
  RiseCutProcessor();
  void prepareToPlay(double sampleRate, int) override { engine.prepare(sampleRate); }
  void releaseResources() override {}
  void reset() override { engine.reset(); }
  bool isBusesLayoutSupported(const BusesLayout&) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "YINYANG RISE CUT"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 8.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;
  juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter("bypass"); }

  // Solo hilo de interfaz
  juce::RangedAudioParameter* param(int i) const { return apvts.getParameter(yy::info(i).id); }
  yy::Values snapshot() const;
  void apply(const yy::Values&);
  void loadFactory(int index);
  void randomize();
  void toggleAB();
  bool savePreset(const juce::File&);
  bool loadPreset(const juce::File&);

  juce::UndoManager undo;
  juce::AudioProcessorValueTreeState apvts;
  int abSlot = 0;
  std::atomic<float> peakL { 0 }, peakR { 0 }, progress { 0 }, bpm { 120 };
  std::atomic<bool> clipped { false }, playing { false };
private:
  yy::Engine engine;
  std::array<std::atomic<float>*, yy::numParams> raw {};
  yy::Values other; bool hasOther = false;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RiseCutProcessor)
};
