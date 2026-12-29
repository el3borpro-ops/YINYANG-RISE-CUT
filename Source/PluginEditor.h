#pragma once
#include "PluginProcessor.h"
#include <memory>

struct LookAndFeelYY : juce::LookAndFeel_V4 {
  LookAndFeelYY();
  void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
};

class Canvas;
class RiseCutEditor : public juce::AudioProcessorEditor {
public:
  explicit RiseCutEditor(RiseCutProcessor&);
  ~RiseCutEditor() override;
  void resized() override;
private:
  LookAndFeelYY laf;
  std::unique_ptr<Canvas> canvas;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RiseCutEditor)
};
