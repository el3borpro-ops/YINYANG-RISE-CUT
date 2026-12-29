#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout layout;
  for (int i = 0; i < yy::numParams; ++i) {
    const auto& d = yy::info(i);
    const juce::ParameterID id { d.id, 1 };
    if (d.type == 'B')
      layout.add(std::make_unique<juce::AudioParameterBool>(id, d.name, d.def > 0.5f));
    else if (d.type == 'C')
      layout.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, juce::StringArray::fromTokens(d.extra, "|", ""), (int)d.def));
    else {
      juce::NormalisableRange<float> range(d.min, d.max);
      if (juce::String(d.extra) == "Hz") range.setSkewForCentre(std::sqrt(d.min * d.max));
      if (i == yy::riseTime) range.setSkewForCentre(2.5f);
      const juce::String unit(d.extra);
      auto text = [unit](float v, int) {
        const int decimals = (unit == "s" || unit == "dB" || unit == "x" || unit == "ms") ? 1 : 0;
        const auto n = decimals ? juce::String(v, decimals) : juce::String(juce::roundToInt(v));
        return n + (unit == "%" || unit == "s" ? unit : " " + unit);
      };
      layout.add(std::make_unique<juce::AudioParameterFloat>(id, d.name, range, d.def,
          juce::AudioParameterFloatAttributes().withStringFromValueFunction(text)));
    }
  }
  return layout;
}

RiseCutProcessor::RiseCutProcessor()
  : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                    .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
    apvts(*this, &undo, "RISECUT", makeLayout()) {
  for (int i = 0; i < yy::numParams; ++i) raw[(size_t)i] = apvts.getRawParameterValue(yy::info(i).id);
}

bool RiseCutProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
  const auto out = l.getMainOutputChannelSet();
  return out == l.getMainInputChannelSet() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void RiseCutProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
  juce::ScopedNoDenormals noDenormals;
  const int n = buffer.getNumSamples();
  if (n == 0 || buffer.getNumChannels() == 0) return;
  yy::Values v;
  for (int i = 0; i < yy::numParams; ++i) v[i] = raw[(size_t)i]->load();

  yy::Transport t;
  if (auto* head = getPlayHead())
    if (auto pos = head->getPosition()) {
      if (auto b = pos->getBpm()) t.bpm = *b;
      if (auto q = pos->getPpqPosition()) { t.ppq = *q; t.hasHost = true; }
      if (auto s = pos->getTimeSignature()) if (s->denominator > 0) t.beatsPerBar = 4.0 * s->numerator / s->denominator;
      t.playing = pos->getIsPlaying();
    }

  auto* left = buffer.getWritePointer(0);
  auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
  engine.process(left, right, n, v, t);

  const float l = buffer.getMagnitude(0, 0, n), r = right ? buffer.getMagnitude(1, 0, n) : l;
  peakL = juce::jmax(peakL.load(), l); peakR = juce::jmax(peakR.load(), r);
  if (l >= 0.98f || r >= 0.98f) clipped = true;
  progress = engine.riseProgress(); bpm = (float)t.bpm; playing = t.playing;
}

yy::Values RiseCutProcessor::snapshot() const {
  yy::Values v;
  for (int i = 0; i < yy::numParams; ++i) v[i] = raw[(size_t)i]->load();
  return v;
}
void RiseCutProcessor::apply(const yy::Values& v) {
  for (int i = 0; i < yy::numParams; ++i) {
    auto* p = param(i);
    const float norm = p->convertTo0to1(v[i]);
    if (std::abs(norm - p->getValue()) < 1.0e-6f) continue;
    p->beginChangeGesture(); p->setValueNotifyingHost(norm); p->endChangeGesture();
  }
}
void RiseCutProcessor::loadFactory(int index) {
  yy::Values v;
  if (index >= 0 && index < yy::numPresets && yy::applyPreset(yy::factoryPresets[index], v)) {
    undo.beginNewTransaction(); apply(v);
  }
}
void RiseCutProcessor::randomize() {
  auto v = snapshot();
  auto& r = juce::Random::getSystemRandom();
  for (int i : { yy::riseAmount, yy::riseShape, yy::riseBars, yy::filterType, yy::filterReso, yy::pitchOn, yy::noiseType,
                 yy::revSize, yy::revDecay, yy::revWet, yy::cutMode, yy::cutRate, yy::cutIntensity, yy::gatePattern,
                 yy::glitchProb, yy::cutLength }) {
    const auto& d = yy::info(i);
    const float x = d.min + r.nextFloat() * (d.max - d.min);
    v[i] = d.type == 'F' ? x : (float)r.nextInt((int)d.max + 1);
  }
  v[yy::noiseLevel] = r.nextFloat() * 50;
  v[yy::filterStart] = v[yy::filterType] > 1.5f ? 18000.0f : 30.0f;
  v[yy::filterEnd] = 400.0f + r.nextFloat() * 5000.0f;
  undo.beginNewTransaction(); apply(v);
}
void RiseCutProcessor::toggleAB() {
  const auto current = snapshot();
  undo.beginNewTransaction();
  if (hasOther) apply(other);
  other = current; hasOther = true; abSlot ^= 1;
}
bool RiseCutProcessor::savePreset(const juce::File& f) {
  auto xml = apvts.copyState().createXml();
  return xml != nullptr && xml->writeTo(f);
}
bool RiseCutProcessor::loadPreset(const juce::File& f) {
  auto xml = juce::XmlDocument::parse(f);
  if (xml == nullptr || ! xml->hasTagName("RISECUT")) return false;
  yy::Values v;
  for (auto* e : xml->getChildWithTagNameIterator("PARAM"))
    for (int i = 0; i < yy::numParams; ++i)
      if (e->getStringAttribute("id") == yy::info(i).id)
        v[i] = juce::jlimit(yy::info(i).min, yy::info(i).max, (float)e->getDoubleAttribute("value", yy::info(i).def));
  undo.beginNewTransaction(); apply(v);
  return true;
}
void RiseCutProcessor::getStateInformation(juce::MemoryBlock& dest) {
  if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}
void RiseCutProcessor::setStateInformation(const void* data, int size) {
  if (auto xml = getXmlFromBinary(data, size))
    if (xml->hasTagName("RISECUT")) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* RiseCutProcessor::createEditor() { return new RiseCutEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RiseCutProcessor(); }
