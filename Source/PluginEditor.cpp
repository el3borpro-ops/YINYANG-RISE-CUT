#include "PluginEditor.h"
using namespace juce;

namespace {
const Colour purple(0xffb23cff), blue(0xff16c8ff), panel(0xff101019), ink(0xffe9e9f2);
constexpr int W = 1536, H = 1090;
Font bold(float h, int extra = 0) { return Font(FontOptions(h, Font::bold | extra)); }

void yinYang(Graphics& g, Point<float> c, float r) {
  const Colour white(0xffe8e8ee), black(0xff0b0b10);
  g.setColour(white); g.fillEllipse(Rectangle<float>(2 * r, 2 * r).withCentre(c));
  Path half; half.addCentredArc(c.x, c.y, r, r, 0, 0, MathConstants<float>::pi, true); half.closeSubPath();
  g.setColour(black); g.fillPath(half);
  auto dot = [&](float dy, float rr, Colour col) { g.setColour(col); g.fillEllipse(Rectangle<float>(2 * rr, 2 * rr).withCentre({ c.x, c.y + dy })); };
  dot(-r / 2, r / 2, black); dot(r / 2, r / 2, white);
  dot(-r / 2, r / 7, white); dot(r / 2, r / 7, black);
}

// Boton con icono ligado a una opcion de un parametro tipo lista
struct IconButton : Button {
  RiseCutProcessor& proc; int id, index; Colour accent;
  IconButton(RiseCutProcessor& p, int i, int n, Colour c) : Button(yy::info(i).name), proc(p), id(i), index(n), accent(c) {
    setTooltip(StringArray::fromTokens(yy::info(i).extra, "|", "")[n]);
    onClick = [this] {
      auto* par = proc.param(id); proc.undo.beginNewTransaction();
      par->beginChangeGesture(); par->setValueNotifyingHost(par->convertTo0to1((float)index)); par->endChangeGesture();
    };
  }
  void paintButton(Graphics& g, bool over, bool) override {
    const bool on = roundToInt(proc.snapshot()[id]) == index;
    auto b = getLocalBounds().toFloat().reduced(3);
    g.setColour(on ? accent.withAlpha(0.2f) : Colour(0xff15151e)); g.fillRoundedRectangle(b, 10);
    g.setColour(on ? accent : ink.withAlpha(over ? 0.6f : 0.25f)); g.drawRoundedRectangle(b, 10, on ? 3.0f : 1.5f);
    g.setColour(on && id == yy::cutMode ? accent : ink);
    auto a = b.reduced(20, 18); Path p;
    if (id == yy::riseShape) {
      for (int i = 0; i <= 48; ++i) {
        const float x = (float)i / 48, y = yy::shapeCurve(index, x);
        const Point<float> pt(a.getX() + x * a.getWidth(), a.getBottom() - y * a.getHeight());
        if (i == 0) p.startNewSubPath(pt); else p.lineTo(pt);
      }
      g.strokePath(p, PathStrokeType(5));
    } else if (index == 0) {
      for (int i = 0; i < 3; ++i) g.fillRoundedRectangle(a.getX() + 8 + i * 20.0f, a.getY() + (i == 1 ? 0 : 6), 7, a.getHeight() - (i == 1 ? 0 : 12), 3);
    } else if (index == 1) {
      for (int x = 0; x < 5; ++x) for (int y = 0; y < 3; ++y) g.fillRect(a.getX() + x * 13.0f, a.getY() + 6 + y * 15.0f, x % 2 ? 10.0f : 7.0f, 8.0f);
    } else {
      p.startNewSubPath(a.getX(), a.getCentreY());
      if (index == 2) { p.cubicTo(a.getX() + 18, a.getY() - 12, a.getX() + 22, a.getBottom() + 12, a.getCentreX(), a.getCentreY()); p.cubicTo(a.getCentreX() + 12, a.getY(), a.getRight() - 14, a.getBottom(), a.getRight(), a.getCentreY()); }
      else { p.clear(); p.startNewSubPath(a.getX(), a.getBottom()); p.lineTo(a.getX() + 20, a.getBottom()); p.lineTo(a.getX() + 20, a.getY()); p.lineTo(a.getRight() - 20, a.getY()); p.lineTo(a.getRight() - 20, a.getBottom()); p.lineTo(a.getRight(), a.getBottom()); }
      g.strokePath(p, PathStrokeType(4));
    }
  }
};

// Panel con el resto de controles
struct Advanced : Component {
  struct Item { std::unique_ptr<Label> label; std::unique_ptr<Component> control; };
  std::vector<Item> items;
  std::vector<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>> sliders;
  std::vector<std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment>> buttons;
  std::vector<std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>> combos;
  Advanced(RiseCutProcessor& p) {
    using namespace yy;
    for (int i : { riseOn, riseSync, riseBars, riseLoop, filterType, filterStart, filterEnd, filterReso, pitchOn, pitchAmount,
                   pitchSpeed, noiseType, noiseLevel, noiseFilter, noiseMix, revSize, revDecay, revWet, cutOn, cutSync,
                   freeBpm, cutSpeed, cutMix, gatePattern, glitchProb, cutLength, cutAttack, cutRelease, limiter }) {
      const auto& d = info(i); Item it;
      it.label = std::make_unique<Label>(String(), d.name); it.label->setFont(bold(17));
      it.label->setColour(Label::textColourId, i >= cutOn ? blue : purple);
      if (d.type == 'B') {
        auto b = std::make_unique<ToggleButton>("Activado");
        buttons.push_back(std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, d.id, *b)); it.control = std::move(b);
      } else if (d.type == 'C') {
        auto c = std::make_unique<ComboBox>(); c->addItemList(StringArray::fromTokens(d.extra, "|", ""), 1);
        combos.push_back(std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, d.id, *c)); it.control = std::move(c);
      } else {
        auto s = std::make_unique<Slider>(Slider::LinearHorizontal, Slider::TextBoxRight);
        s->setTextBoxStyle(Slider::TextBoxRight, false, 90, 24);
        sliders.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.apvts, d.id, *s)); it.control = std::move(s);
      }
      addAndMakeVisible(*it.label); addAndMakeVisible(*it.control); items.push_back(std::move(it));
    }
  }
  void paint(Graphics& g) override { g.setColour(panel); g.fillRoundedRectangle(getLocalBounds().toFloat(), 16); g.setColour(purple); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1), 16, 2); }
  void resized() override {
    const int cw = (getWidth() - 40) / 4;
    for (size_t i = 0; i < items.size(); ++i) {
      const int x = 20 + (int)(i % 4) * cw, y = 14 + (int)(i / 4) * 74;
      items[i].label->setBounds(x, y, cw - 20, 24); items[i].control->setBounds(x, y + 26, cw - 24, 32);
    }
  }
};
}

LookAndFeelYY::LookAndFeelYY() {
  setColour(ComboBox::backgroundColourId, panel); setColour(TextButton::buttonColourId, panel);
  setColour(TextButton::buttonOnColourId, purple.darker()); setColour(PopupMenu::backgroundColourId, panel);
  setColour(Slider::trackColourId, purple); setColour(Slider::thumbColourId, ink);
}
void LookAndFeelYY::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) {
  const auto c = Rectangle<float>((float)x, (float)y, (float)w, (float)h).getCentre();
  const float r = jmin(w, h) * 0.5f - 8, a = a0 + pos * (a1 - a0);
  const Colour col = s.findColour(Slider::rotarySliderFillColourId);
  const bool isMix = s.getName() == "mix";
  if (isMix) {
    constexpr int segments = 34;
    for (int i = 0; i < segments; ++i) {
      const float f0 = a0 + (a1 - a0) * i / segments;
      Path seg; seg.addCentredArc(c.x, c.y, r - 6, r - 6, 0, f0 + 0.02f, f0 + (a1 - a0) / segments - 0.02f, true);
      g.setColour((i < segments / 2 ? purple : blue).withAlpha((float)i / segments < pos ? 1.0f : 0.18f));
      g.strokePath(seg, PathStrokeType(22));
    }
  } else {
    Path back, val; back.addCentredArc(c.x, c.y, r, r, 0, a0, a1, true); val.addCentredArc(c.x, c.y, r, r, 0, a0, a, true);
    g.setColour(col.withAlpha(0.18f)); g.strokePath(back, PathStrokeType(9));
    g.setColour(col.withAlpha(0.25f)); g.strokePath(val, PathStrokeType(18));
    g.setColour(col); g.strokePath(val, PathStrokeType(8));
  }
  const float k = r * (isMix ? 0.72f : 0.74f);
  g.setGradientFill(ColourGradient(Colour(0xff6c6c74), c.x - k, c.y - k, Colour(0xff121216), c.x + k, c.y + k, false));
  g.fillEllipse(Rectangle<float>(2 * k, 2 * k).withCentre(c));
  g.setColour(Colours::black); g.drawEllipse(Rectangle<float>(2 * k, 2 * k).withCentre(c), 4);
  if (isMix) yinYang(g, c, k * 0.62f);
  else { g.setColour(col.brighter()); g.drawLine({ c.getPointOnCircumference(k * 0.3f, a), c.getPointOnCircumference(k * 0.9f, a) }, jmax(3.0f, k * 0.08f)); }
}

class Canvas : public Component, private Timer {
public:
  Canvas(RiseCutProcessor& p) : proc(p), advanced(p) {
    setSize(W, H);
    knob(amount, yy::riseAmount, purple, { 72, 388, 240, 240 });
    knob(time, yy::riseTime, purple, { 368, 432, 164, 164 });
    knob(bars, yy::riseBars, purple, { 368, 432, 164, 164 });
    knob(intensity, yy::cutIntensity, blue, { 1004, 388, 240, 240 });
    knob(rate, yy::cutRate, blue, { 1306, 432, 164, 164 });
    knob(mixK, yy::mix, purple, { 598, 295, 340, 340 }); mixK.setName("mix");
    knob(out, yy::outGain, blue, { 1222, 768, 122, 122 });
    for (int i = 0; i < 4; ++i) {
      shapes.add(new IconButton(proc, yy::riseShape, i, purple))->setBounds(54 + i * 120, 784, 108, 92);
      modes.add(new IconButton(proc, yy::cutMode, i, blue))->setBounds(608 + i * 126, 784, 108, 92);
      addAndMakeVisible(shapes[i]); addAndMakeVisible(modes[i]);
    }
    presets.setTextWhenNothingSelected("Presets...");
    String category;
    for (int i = 0; i < yy::numPresets; ++i) {
      if (category != yy::factoryPresets[i].category) { category = yy::factoryPresets[i].category; presets.addSectionHeading(category); }
      presets.addItem(yy::factoryPresets[i].name, i + 1);
    }
    presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.loadFactory(presets.getSelectedId() - 1); };
    presets.setBounds(28, 1028, 300, 44); addAndMakeVisible(presets);
    button(undoB, "Undo", 340, 86, [this] { proc.undo.undo(); });
    button(redoB, "Redo", 432, 86, [this] { proc.undo.redo(); });
    button(abB, proc.abSlot ? "B" : "A", 524, 70, [this] { proc.toggleAB(); abB.setButtonText(proc.abSlot ? "B" : "A"); });
    button(randomB, "Random", 600, 110, [this] { proc.randomize(); });
    button(saveB, "Guardar", 716, 110, [this] { chooseFile(true); });
    button(loadB, "Cargar", 832, 110, [this] { chooseFile(false); });
    toggle(riseSyncB, riseSyncA, "riseSync", "Rise Sync", 962, 124);
    toggle(cutSyncB, cutSyncA, "cutSync", "Cut Sync", 1090, 118);
    toggle(bypassB, bypassA, "bypass", "Bypass", 1214, 112);
    button(advB, "Avanzado", 1366, 142, [this] { advanced.setVisible(! advanced.isVisible()); });
    button(leftB, "<", 646, 0, [this] { nudge(-5); }); leftB.setBounds(646, 652, 44, 40);
    button(rightB, ">", 846, 0, [this] { nudge(5); }); rightB.setBounds(846, 652, 44, 40);
    addChildComponent(advanced); advanced.setBounds(28, 290, 1480, 620);
    drawBackground();
    startTimerHz(30);
  }

  void paint(Graphics& g) override {
    g.drawImageAt(background, 0, 0);
    // Ondas: historial real del nivel de salida
    for (int i = 0; i < 90; ++i) {
      const float v = history[(size_t)((head + i) % 90)];
      for (int side = 0; side < 2; ++side) {
        const float x = side == 0 ? 20.0f + i * 4.6f : 1102.0f + i * 4.6f, h = 3 + v * 190;
        g.setColour((side == 0 ? purple : blue).withAlpha(0.85f)); g.fillRect(x, 195 - h / 2, 2.5f, h);
      }
    }
    const auto values = proc.snapshot();
    auto text = [&](int id, int x, int y, int w) {
      g.setColour(ink); g.setFont(bold(36));
      g.drawText(proc.param(id)->getCurrentValueAsText(), x, y, w, 40, Justification::centred);
    };
    text(yy::riseAmount, 92, 622, 200); text(values[yy::riseSync] > 0.5f ? yy::riseBars : yy::riseTime, 350, 600, 200);
    text(yy::cutIntensity, 1024, 622, 200); text(yy::cutRate, 1288, 600, 200);
    text(yy::mix, 690, 652, 156); text(yy::outGain, 1200, 880, 170);
    g.setColour(purple); g.fillRect(56.0f, 362.0f, 484.0f * proc.progress.load(), 5.0f);
    for (int c = 0; c < 2; ++c)
      for (int i = 0; i < 12; ++i) {
        const bool lit = level[c] > -48.0f + i * 4.0f;
        g.setColour((i < 4 ? purple : i < 11 ? blue : Colours::red).withAlpha(lit ? 1.0f : 0.15f));
        g.fillRect(1420 + c * 38, 878 - i * 11, 28, 8);
      }
    g.setFont(bold(17)); g.setColour(proc.clipped ? Colours::red : ink.withAlpha(0.35f));
    g.drawText("CLIP", 1410, 724, 80, 18, Justification::centred);
    g.setColour(ink.withAlpha(0.7f));
    g.drawText(String(proc.bpm.load(), 1) + " BPM  " + (proc.playing ? "PLAY" : "STOP"), 660, 962, 216, 22, Justification::centred);
  }
  void mouseDown(const MouseEvent& e) override { if (e.x > 1400 && e.y > 720 && e.y < 900) proc.clipped = false; }

private:
  void knob(Slider& s, int id, Colour col, Rectangle<int> b) {
    s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters(MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    s.setColour(Slider::rotarySliderFillColourId, col); s.setBounds(b); addAndMakeVisible(s);
    attachments.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, yy::info(id).id, s));
    s.setDoubleClickReturnValue(true, yy::info(id).def);
  }
  void button(TextButton& b, const String& t, int x, int w, std::function<void()> fn) {
    b.setButtonText(t); b.setBounds(x, 1028, w, 44); b.onClick = std::move(fn); addAndMakeVisible(b);
  }
  void toggle(TextButton& b, std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment>& a, const char* id, const String& t, int x, int w) {
    b.setButtonText(t); b.setClickingTogglesState(true); b.setBounds(x, 1028, w, 44); addAndMakeVisible(b);
    a = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, id, b);
  }
  void nudge(float d) { proc.undo.beginNewTransaction(); mixK.setValue(mixK.getValue() + d, sendNotificationSync); }
  void chooseFile(bool save) {
    const auto dir = File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("YIN YANG MUSIK/RISE CUT");
    dir.createDirectory();
    chooser = std::make_unique<FileChooser>(save ? "Guardar preset" : "Cargar preset", dir, "*.yyrc");
    const int flags = save ? FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting : FileBrowserComponent::openMode;
    chooser->launchAsync(flags | FileBrowserComponent::canSelectFiles, [safe = Component::SafePointer<Canvas>(this), save](const FileChooser& fc) {
      const auto f = fc.getResult();
      if (safe == nullptr || f == File()) return;
      const bool ok = save ? safe->proc.savePreset(f.withFileExtension("yyrc")) : safe->proc.loadPreset(f);
      if (! ok) AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon, "Preset", "No se pudo leer o escribir el archivo.");
    });
  }
  void drawBackground() {
    background = Image(Image::RGB, W, H, true); Graphics g(background);
    g.fillAll(Colour(0xff07070b));
    auto box = [&](int x, int y, int w, int h, Colour c, const String& title) {
      const Rectangle<float> r((float)x, (float)y, (float)w, (float)h);
      g.setColour(panel); g.fillRoundedRectangle(r, 16); g.setColour(c.withAlpha(0.6f)); g.drawRoundedRectangle(r, 16, 2);
      g.setColour(ink); g.setFont(bold(26)); g.drawText(title, x + 30, y + 14, w - 40, 34, Justification::centredLeft);
    };
    box(32, 298, 530, 400, purple, "RISE CONTROL"); box(982, 298, 522, 400, blue, "CUT EFFECTS");
    box(28, 722, 524, 178, purple, "RISE SHAPE"); box(582, 722, 536, 178, blue, "CUT MODE"); box(1158, 722, 352, 190, blue, "OUTPUT");
    g.setFont(bold(20));
    auto label = [&](const String& t, int x, int y, int w, Colour c) { g.setColour(c); g.drawText(t, x, y, w, 26, Justification::centred); };
    label("RISE AMOUNT", 92, 662, 200, purple); label("RISE TIME", 350, 642, 200, purple);
    label("CUT INTENSITY", 1024, 662, 200, blue); label("CUT RATE", 1288, 642, 200, blue); label("YIN YANG MIX", 668, 624, 200, purple);
    yinYang(g, { 90, 62 }, 34);
    g.setColour(ink); g.setFont(bold(36)); g.drawText("YIN YANG", 142, 30, 260, 36, Justification::centredLeft);
    g.setColour(purple); g.setFont(bold(20)); g.drawText("M  U  S  I  K", 144, 68, 220, 24, Justification::centredLeft);
    g.drawText("VST3 PLUGIN  v1.0", 1290, 40, 220, 24, Justification::centredRight);
    g.setColour(ink); g.setFont(bold(92, Font::italic)); g.drawText("YINYANG", 468, 14, 600, 90, Justification::centred);
    g.setFont(bold(108, Font::italic));
    g.setColour(purple); g.drawText("RISE", 430, 104, 340, 112, Justification::centredRight);
    g.setColour(blue); g.drawText("CUT", 800, 104, 320, 112, Justification::centredLeft);
    g.setColour(ink); g.setFont(bold(24)); g.drawText("RISE  -  CUT  -  TRANSFORM", 468, 238, 600, 30, Justification::centred);
    g.drawText("CREATE EPIC RISERS & CUT EFFECTS", 468, 930, 600, 30, Justification::centred);
  }
  void timerCallback() override {
    const float l = proc.peakL.exchange(0), r = proc.peakR.exchange(0);
    const float in[2] = { l, r };
    for (int c = 0; c < 2; ++c) level[c] = jmax(Decibels::gainToDecibels(in[c], -60.0f), level[c] - 2.0f);
    history[(size_t)head] = jmin(1.0f, jmax(l, r)); head = (head + 1) % 90;
    const auto v = proc.snapshot();
    const bool sync = v[yy::riseSync] > 0.5f;
    bars.setVisible(sync); time.setVisible(! sync);
    if (! ModifierKeys::currentModifiers.isAnyMouseButtonDown()) proc.undo.beginNewTransaction();
    repaint(0, 90, 470, 200); repaint(1090, 90, 446, 200);
    repaint(40, 355, 510, 16); repaint(92, 600, 460, 70); repaint(1024, 600, 470, 70); repaint(690, 652, 156, 40);
    repaint(1158, 722, 352, 200); repaint(660, 962, 216, 24);
    for (auto* b : shapes) b->repaint();
    for (auto* b : modes) b->repaint();
  }

  RiseCutProcessor& proc;
  Slider amount, time, bars, intensity, rate, mixK, out;
  std::vector<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>> attachments;
  OwnedArray<IconButton> shapes, modes;
  ComboBox presets;
  TextButton undoB, redoB, abB, randomB, saveB, loadB, advB, leftB, rightB, riseSyncB, cutSyncB, bypassB;
  std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> riseSyncA, cutSyncA, bypassA;
  std::unique_ptr<FileChooser> chooser;
  Advanced advanced;
  Image background;
  std::array<float, 90> history {};
  int head = 0; float level[2] { -60, -60 };
};

RiseCutEditor::RiseCutEditor(RiseCutProcessor& p) : AudioProcessorEditor(p) {
  setLookAndFeel(&laf);
  canvas = std::make_unique<Canvas>(p); addAndMakeVisible(*canvas);
  setResizable(true, true);
  setResizeLimits(768, 545, W, H);
  getConstrainer()->setFixedAspectRatio((double)W / H);
  setSize(960, roundToInt(960.0 * H / W));
}
RiseCutEditor::~RiseCutEditor() { canvas.reset(); setLookAndFeel(nullptr); }
void RiseCutEditor::resized() { if (canvas) canvas->setTransform(AffineTransform::scale((float)getWidth() / W)); }
