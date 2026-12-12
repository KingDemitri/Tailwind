#include "PluginEditor.h"
#include "HelpText.h"

using namespace juce;

// ============================================================ look & feel
TFLook::TFLook()
{
    setColour(ResizableWindow::backgroundColourId, pal::bg);
    setColour(Label::textColourId, pal::text);
    setColour(Slider::textBoxTextColourId, pal::text);
    setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour(Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour(Slider::textBoxHighlightColourId, pal::accent.withAlpha(0.4f));
    setColour(ComboBox::backgroundColourId, pal::panelHi);
    setColour(ComboBox::outlineColourId, pal::border);
    setColour(ComboBox::textColourId, pal::text);
    setColour(ComboBox::arrowColourId, pal::dim);
    setColour(PopupMenu::backgroundColourId, Colour(0xff1b1e24));
    setColour(PopupMenu::textColourId, pal::text);
    setColour(PopupMenu::highlightedBackgroundColourId, pal::accent.withAlpha(0.85f));
    setColour(PopupMenu::highlightedTextColourId, Colours::black);
    setColour(PopupMenu::headerTextColourId, pal::dim);
    setColour(TextButton::buttonColourId, pal::panelHi);
    setColour(TextButton::buttonOnColourId, pal::accent);
    setColour(TextButton::textColourOffId, pal::text);
    setColour(TextButton::textColourOnId, Colours::black);
    setColour(ToggleButton::textColourId, pal::text);
    setColour(TextEditor::backgroundColourId, pal::panelHi);
    setColour(TextEditor::textColourId, pal::text);
    setColour(TextEditor::highlightColourId, pal::accent.withAlpha(0.4f));
    setColour(CaretComponent::caretColourId, pal::accent);
}

void TFLook::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const auto b = Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(3.0f);
    const float r = jmin(b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool bip = (bool)s.getProperties().getWithDefault("bipolar", false);
    const float from = bip ? (a0 + a1) * 0.5f : a0;
    const float stroke = jmax(3.0f, r * 0.16f);

    Path trackArc; trackArc.addCentredArc(c.x, c.y, r - stroke * 0.5f, r - stroke * 0.5f, 0, a0, a1, true);
    g.setColour(pal::track); g.strokePath(trackArc, PathStrokeType(stroke, PathStrokeType::curved, PathStrokeType::rounded));

    Path val; val.addCentredArc(c.x, c.y, r - stroke * 0.5f, r - stroke * 0.5f, 0, jmin(from, ang), jmax(from, ang), true);
    const auto col = s.isEnabled() ? pal::accent : pal::dim;
    g.setColour(col); g.strokePath(val, PathStrokeType(stroke, PathStrokeType::curved, PathStrokeType::rounded));

    const float inner = r - stroke * 1.9f;
    g.setGradientFill(ColourGradient(Colour(0xff2a2e36), c.x, c.y - inner, Colour(0xff15171b), c.x, c.y + inner, false));
    g.fillEllipse(Rectangle<float>(inner * 2, inner * 2).withCentre(c));
    g.setColour(pal::border); g.drawEllipse(Rectangle<float>(inner * 2, inner * 2).withCentre(c), 1.0f);
    const Point<float> tip = c.getPointOnCircumference(inner * 0.82f, ang);
    const Point<float> base = c.getPointOnCircumference(inner * 0.25f, ang);
    g.setColour(pal::text); g.drawLine({ base, tip }, 2.2f);
}

void TFLook::drawToggleButton(Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced(1.0f);
    const bool on = b.getToggleState();
    g.setColour(on ? pal::accent : (highlighted ? pal::panelHi.brighter(0.1f) : pal::panelHi));
    g.fillRoundedRectangle(r, r.getHeight() * 0.5f);
    g.setColour(on ? pal::accent : pal::border);
    g.drawRoundedRectangle(r, r.getHeight() * 0.5f, 1.0f);
    g.setColour(on ? Colours::black : pal::text);
    g.setFont(pal::font(12.5f, true));
    g.drawFittedText(b.getButtonText(), r.toNearestInt(), Justification::centred, 1);
}

void TFLook::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = b.getToggleState();
    auto col = on ? pal::accent : pal::panelHi;
    if (!on && highlighted) col = col.brighter(0.12f);
    if (down) col = col.darker(0.1f);
    g.setColour(col); g.fillRoundedRectangle(r, 5.0f);
    g.setColour(on ? pal::accent : pal::border); g.drawRoundedRectangle(r, 5.0f, 1.0f);
}

void TFLook::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float>(0, 0, (float)w, (float)h).reduced(0.5f);
    g.setColour(box.findColour(ComboBox::backgroundColourId)); g.fillRoundedRectangle(r, 5.0f);
    g.setColour(pal::border); g.drawRoundedRectangle(r, 5.0f, 1.0f);
    Path arrow; const float ax = (float)w - 16.0f, ay = (float)h * 0.5f;
    arrow.addTriangle(ax - 5, ay - 2.5f, ax + 5, ay - 2.5f, ax, ay + 3.5f);
    g.setColour(pal::dim); g.fillPath(arrow);
}

// ============================================================ controls
Knob::Knob(AudioProcessorValueTreeState& s, const String& id, const String& label, bool bipolar)
{
    slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 18);
    slider.setColour(Slider::textBoxTextColourId, pal::dim);
    slider.getProperties().set("bipolar", bipolar);
    slider.setMouseDragSensitivity(220);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(s, id, slider);
    slider.setTooltip(tfhelp::helpFor(id));
    slider.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour(Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    if (auto* p = s.getParameter(id)) {
        slider.setDoubleClickReturnValue(true, p->convertFrom0to1(p->getDefaultValue()));
        const auto unit = p->getLabel();
        const bool isInt = dynamic_cast<AudioParameterInt*>(p) != nullptr;
        const bool zeroIsOff = unit == "Hz" && p->convertFrom0to1(0.0f) <= 0.0f; // e.g. Split, Mono <
        const bool topIsOff = unit == "Hz" && p->convertFrom0to1(1.0f) >= 19999.0f; // e.g. High Cut
        const bool bottomIsOff = unit == "dB" && p->convertFrom0to1(0.0f) <= -89.0f;  // e.g. Gate threshold
        slider.textFromValueFunction = [unit, isInt, bipolar, zeroIsOff, topIsOff, bottomIsOff](double v) {
            if (zeroIsOff && v < 20.0) return String("Off");
            if (bottomIsOff && v <= -89.5) return String("Off");
            if (topIsOff && v >= 19500.0) return String("Off");
            if (unit == "note") return MidiMessage::getMidiNoteName(roundToInt(v), true, true, 3);
            const double a = std::abs(v);
            const int dec = isInt ? 0 : a >= 100 ? 0 : a >= 10 ? 1 : 2;
            String s = (bipolar && v > 0.0005 ? "+" : "") + String(v, dec);
            return unit.isNotEmpty() ? s + " " + unit : s;
        };
        slider.valueFromTextFunction = [](const String& t) { return t.retainCharacters("-0123456789.").getDoubleValue(); };
        slider.updateText();
    }
    name.setText(label.toUpperCase(), dontSendNotification);
    name.setFont(pal::font(12.5f, true));
    name.setJustificationType(Justification::centred);
    name.setColour(Label::textColourId, pal::text);
    addAndMakeVisible(slider); addAndMakeVisible(name);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    name.setBounds(r.removeFromTop(18));
    slider.setBounds(r);
}

ChoiceBox::ChoiceBox(AudioProcessorValueTreeState& s, const String& id, const String& label)
{
    att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(s, id, box);
    box.setTooltip(tfhelp::helpFor(id));
    if (auto* p = dynamic_cast<AudioParameterChoice*>(s.getParameter(id))) {
        box.addItemList(p->choices, 1);
        box.setSelectedItemIndex(p->getIndex(), dontSendNotification);
    }
    name.setText(label.toUpperCase(), dontSendNotification);
    name.setFont(pal::font(12.5f, true));
    name.setJustificationType(Justification::centred);
    addAndMakeVisible(box); addAndMakeVisible(name);
}

void ChoiceBox::resized()
{
    auto r = getLocalBounds();
    name.setBounds(r.removeFromTop(18));
    box.setBounds(r.withSizeKeepingCentre(r.getWidth() - 6, 30).withY(r.getY() + 14));
}

Toggle::Toggle(AudioProcessorValueTreeState& s, const String& id, const String& label)
{
    button.setButtonText(label);
    att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(s, id, button);
    button.setTooltip(tfhelp::helpFor(id));
    addAndMakeVisible(button);
}

void Panel::paint(Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(pal::panel); g.fillRoundedRectangle(r, 8.0f);
    g.setColour(pal::border.interpolatedWith(pal::accent, flashAmt)); g.drawRoundedRectangle(r, 8.0f, 1.0f + 1.5f * flashAmt);
    g.setColour(pal::accent); g.setFont(pal::font(13.0f, true));
    g.drawText(title, 14, 6, getWidth() - 28, 18, Justification::left);
}

void Panel::resized()
{
    auto r = getLocalBounds().reduced(12, 0);
    r.removeFromTop(28); r.removeFromBottom(8);
    int pref = 0; for (auto& i : items) pref += i.second;
    const float extra = items.empty() ? 0.0f : (float)(r.getWidth() - pref) / (float)items.size();
    float x = (float)r.getX();
    for (size_t k = 0; k < items.size(); ++k) {
        const int w = (int)std::round((float)items[k].second + extra);
        const Rectangle<int> cell((int)std::round(x), r.getY(), w, r.getHeight());
        if (items[k].first != nullptr) items[k].first->setBounds(cell);
        else for (auto& col : columns) if (col.slot == (int)k) {
            const int hh = jmin(34, cell.getHeight() / (int)col.stack.size());
            int yy = cell.getY() + (cell.getHeight() - hh * (int)col.stack.size()) / 2;
            for (auto* c : col.stack) { c->setBounds(cell.getX(), yy, cell.getWidth(), hh); yy += hh; }
        }
        x += (float)w;
    }
}

// ============================================================ lane editor
LaneEditor::LaneEditor(TailformProcessor& p) : proc(p)
{
    for (int i = 0; i < tf::NumLanes; ++i) {
        tabs[i].setButtonText(laneInfo(i).name);
        tabs[i].setClickingTogglesState(true);
        tabs[i].setRadioGroupId(77);
        tabs[i].onClick = [this, i] { if (tabs[i].getToggleState()) selectLane(i); };
        addAndMakeVisible(tabs[i]);
    }
    tabs[cur].setToggleState(true, dontSendNotification);

    loopBtn.onClick = [this] {
        auto& l = lane();
        l.loop = loopBtn.getToggleState();
        if (l.loop && l.loopStart >= (int)l.pts.size() - 1) l.loopStart = jmax(0, (int)l.pts.size() - 2);
        commit();
    };
    addAndMakeVisible(loopBtn);

    syncBtn.onClick = [this] {
        // convert times so the shape keeps its length at the current tempo
        auto& l = lane();
        const float k = (float)(proc.hostBpm() / 60.0);
        const bool toBeats = syncBtn.getToggleState();
        for (auto& pt : l.pts) pt.t = toBeats ? pt.t * k : pt.t / k;
        l.sync = toBeats;
        refreshViewBox(); commit();
    };
    freeBtn.onClick = [this] { lane().freeRun = freeBtn.getToggleState(); commit(); };
    syncBtn.setTooltip("Time in beats, locked to the project tempo");
    freeBtn.setTooltip("Keep moving across notes instead of restarting on each note");
    addAndMakeVisible(syncBtn); addAndMakeVisible(freeBtn);

    clearBtn.setButtonText("SHAPE");
    clearBtn.setTooltip("Start from a ready-made shape");
    clearBtn.onClick = [this] { showShapeMenu(); };
    addAndMakeVisible(clearBtn);

    viewBox.onChange = [this] {
        const int i = viewBox.getSelectedItemIndex();
        if (i < 0) return;
        if (lane().sync) { const float b[] = { 0.25f, 0.5f, 1, 2, 4, 8, 16 }; viewBeats = b[jlimit(0, 6, i)]; }
        else             { const float s[] = { 0.05f, 0.1f, 0.25f, 0.5f, 1, 2, 4, 8 }; viewSecs = s[jlimit(0, 7, i)]; }
        repaint();
    };
    addAndMakeVisible(viewBox);

    hint.setText("double-click: add / remove point    drag diamond: bend    right-click point: loop start    shift: no snap", dontSendNotification);
    hint.setFont(pal::font(12.0f));
    hint.setColour(Label::textColourId, pal::dim);
    hint.setJustificationType(Justification::right);
    addAndMakeVisible(hint);

    syncFromProcessor();
}

void LaneEditor::syncFromProcessor()
{
    lanes = proc.getLanes();
    for (auto& l : lanes) if (l.pts.empty()) l.pts.push_back({ 0, 0 });
    updateLoopButton();
    repaint();
}

void LaneEditor::selectLane(int i) { cur = i; hoverPt = hoverHandle = -1; updateLoopButton(); repaint(); }
void LaneEditor::updateLoopButton() { loopBtn.setToggleState(lane().loop, dontSendNotification); updateModeButtons(); refreshViewBox(); }
void LaneEditor::updateModeButtons()
{
    syncBtn.setToggleState(lane().sync, dontSendNotification);
    freeBtn.setToggleState(lane().freeRun, dontSendNotification);
}
void LaneEditor::refreshViewBox()
{
    viewBox.clear(dontSendNotification);
    if (lane().sync) {
        viewBox.addItemList({ "1/16", "1/8", "1 beat", "2 beats", "1 bar", "2 bars", "4 bars" }, 1);
        const float b[] = { 0.25f, 0.5f, 1, 2, 4, 8, 16 };
        for (int i = 0; i < 7; ++i) if (std::abs(b[i] - viewBeats) < 0.001f) viewBox.setSelectedItemIndex(i, dontSendNotification);
    } else { // short views for fast pitch wobbles and springy hits
        viewBox.addItemList({ "50 ms", "100 ms", "250 ms", "500 ms", "1 s", "2 s", "4 s", "8 s" }, 1);
        const float sv[] = { 0.05f, 0.1f, 0.25f, 0.5f, 1, 2, 4, 8 };
        for (int i = 0; i < 8; ++i) if (std::abs(sv[i] - viewSecs) < 0.001f) viewBox.setSelectedItemIndex(i, dontSendNotification);
    }
    repaint();
}
void LaneEditor::commit() { proc.setLanes(lanes); repaint(); }

void LaneEditor::showShapeMenu() // a member function: MSVC mis-reads `this` in a lambda nested inside another lambda
{
    PopupMenu m;
    m.addItem(1, "Flat");
    m.addItem(2, "Rise");
    m.addItem(3, "Fall");
    m.addItem(4, "Reverse swell (slow, then rushing in)");
    m.addItem(5, "Decay (fast, then slow)");
    m.addItem(6, lane().sync ? "Gate 1/16 (looped)" : "Gate 60 ms (looped)");
    m.addItem(7, lane().sync ? "Wobble 1/8 (looped)" : "Wobble 8 Hz (looped)");
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(&clearBtn),
                    [safe = Component::SafePointer<LaneEditor>(this)](int r) { if (safe != nullptr && r > 0) safe->applyShape(r); });
}

void LaneEditor::applyShape(int shape)
{
    auto& l = lane();
    const float L = viewLen() * 0.9f;
    auto v = [this](float n) { return denorm(cur, n); };
    const float now = l.pts.empty() ? laneInfo(cur).def : l.pts.front().v;
    l.loop = false; l.loopStart = 0;
    switch (shape) {
        case 1: l.pts = { { 0.0f, now } }; break;
        case 2: l.pts = { { 0.0f, v(0.0f) }, { L, v(1.0f), 0.0f } }; break;
        case 3: l.pts = { { 0.0f, v(1.0f) }, { L, v(0.0f), 0.0f } }; break;
        case 4: l.pts = { { 0.0f, v(0.0f) }, { L, v(1.0f), 4.0f }, { L * 1.002f, v(0.0f), 0.0f } }; break;
        case 5: l.pts = { { 0.0f, v(1.0f) }, { L, v(0.0f), -4.0f } }; break;
        case 6: { const float st = l.sync ? 0.25f : 0.06f;
                  l.pts = { { 0.0f, v(1.0f) }, { st * 0.45f, v(1.0f) }, { st * 0.5f, v(0.0f) }, { st * 0.95f, v(0.0f) }, { st, v(1.0f) } };
                  l.loop = true; break; }
        case 7: { const float st = l.sync ? 0.5f : 0.125f;
                  l.pts = { { 0.0f, v(0.5f) }, { st * 0.25f, v(1.0f), -1.5f }, { st * 0.5f, v(0.5f), 1.5f }, { st * 0.75f, v(0.0f), -1.5f }, { st, v(0.5f), 1.5f } };
                  l.loop = true; break; }
        default: break;
    }
    updateLoopButton(); commit();
}

float LaneEditor::norm(int li, float v) const
{
    const auto& in = laneInfo(li);
    if (in.logScale) return std::log(jmax(v, in.lo) / in.lo) / std::log(in.hi / in.lo);
    return (v - in.lo) / (in.hi - in.lo);
}

float LaneEditor::denorm(int li, float n) const
{
    const auto& in = laneInfo(li);
    n = jlimit(0.0f, 1.0f, n);
    if (in.logScale) return in.lo * std::pow(in.hi / in.lo, n);
    return in.lo + n * (in.hi - in.lo);
}

void LaneEditor::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop(40).reduced(10, 6);
    for (int i = 0; i < tf::NumLanes; ++i) tabs[i].setBounds(top.removeFromLeft(74).reduced(2, 0));
    top.removeFromLeft(8);
    loopBtn.setBounds(top.removeFromLeft(56).reduced(2, 1));
    syncBtn.setBounds(top.removeFromLeft(56).reduced(2, 1));
    freeBtn.setBounds(top.removeFromLeft(56).reduced(2, 1));
    clearBtn.setBounds(top.removeFromLeft(54).reduced(3, 0));
    viewBox.setBounds(top.removeFromRight(84));
    auto bottom = r.removeFromBottom(22);
    hint.setBounds(bottom.reduced(10, 0));
    graph = r.toFloat().reduced(10, 6).withTrimmedLeft(48).withTrimmedBottom(16);
}

Point<float> LaneEditor::handlePos(int i) const
{
    const auto& l = lanes[(size_t)cur];
    const float tm = 0.5f * (l.pts[(size_t)i - 1].t + l.pts[(size_t)i].t);
    return { toX(tm), toY(cur, l.eval(tm)) };
}

int LaneEditor::hitPoint(Point<float> p) const
{
    const auto& l = lanes[(size_t)cur];
    for (int i = (int)l.pts.size() - 1; i >= 0; --i)
        if (p.getDistanceFrom({ toX(l.pts[(size_t)i].t), toY(cur, l.pts[(size_t)i].v) }) < 9.0f) return i;
    return -1;
}

int LaneEditor::hitHandle(Point<float> p) const
{
    const auto& l = lanes[(size_t)cur];
    for (int i = 1; i < (int)l.pts.size(); ++i)
        if (p.getDistanceFrom(handlePos(i)) < 8.0f) return i;
    return -1;
}

void LaneEditor::paint(Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(pal::panel); g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(pal::border); g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    g.setColour(Colour(0xff121418)); g.fillRect(graph);
    const auto& in = laneInfo(cur);
    const auto& l = lanes[(size_t)cur];

    // value grid
    g.setFont(pal::font(11.0f));
    std::vector<float> gridV;
    const int nScenes = proc.getSceneCount();
    if (cur == tf::LaneFilter) gridV = { 50, 100, 200, 500, 1000, 2000, 5000 };
    else if (cur == tf::LaneDrift) gridV = { -12, -6, 0, 6, 12 };
    else if (cur == tf::LaneScene && nScenes > 1) for (int k = 0; k < nScenes; ++k) gridV.push_back((float)k / (float)(nScenes - 1));
    else gridV = { 0, 0.25f, 0.5f, 0.75f, 1.0f };
    for (float v : gridV) {
        const float y = toY(cur, v);
        g.setColour(pal::border.withAlpha(v == 0 && cur == tf::LaneDrift ? 0.9f : 0.5f));
        g.drawHorizontalLine((int)y, graph.getX(), graph.getRight());
        String s = cur == tf::LaneFilter ? (v >= 1000 ? String(v / 1000, 0) + "k" : String((int)v))
                 : cur == tf::LaneDrift ? (v > 0 ? "+" : "") + String((int)v)
                 : (cur == tf::LaneScene && nScenes > 1) ? "scene " + String::charToString((juce_wchar)('A' + roundToInt(v * (float)(nScenes - 1))))
                 : String(v, 2);
        g.setColour(pal::dim);
        g.drawText(s, (int)graph.getX() - 50, (int)y - 7, 46, 14, Justification::right);
    }
    // time grid: seconds, or bars.beats with 1/16 lines when synced
    const float VL = viewLen();
    if (l.sync) {
        const float step = VL <= 4 ? 0.25f : VL <= 8 ? 0.5f : 1.0f;
        for (float t = 0; t <= VL + 1e-4f; t += step) {
            const float x = toX(t);
            const bool beat = std::abs(t - std::round(t)) < 1e-3f, bar = beat && ((int)std::round(t)) % 4 == 0;
            g.setColour(pal::border.withAlpha(bar ? 0.9f : beat ? 0.55f : 0.22f));
            g.drawVerticalLine((int)x, graph.getY(), graph.getBottom());
            if (beat) {
                const int b = (int)std::round(t);
                g.setColour(pal::dim);
                g.drawText(String(b / 4 + 1) + "." + String(b % 4 + 1), (int)x - 24, (int)graph.getBottom() + 2, 48, 14, Justification::centred);
            }
        }
    } else {
        const float step = VL <= 1 ? 0.125f : VL <= 2 ? 0.25f : VL <= 4 ? 0.5f : 1.0f;
        for (float t = 0; t <= VL + 1e-4f; t += step) {
            const float x = toX(t);
            g.setColour(pal::border.withAlpha(0.45f));
            g.drawVerticalLine((int)x, graph.getY(), graph.getBottom());
            g.setColour(pal::dim);
            g.drawText(String(t, t < 1 && step < 0.25f ? 3 : 2) + "s", (int)x - 24, (int)graph.getBottom() + 2, 48, 14, Justification::centred);
        }
    }

    g.saveState();
    g.reduceClipRegion(graph.toNearestInt().expanded(6));

    // loop region
    if (l.loop && l.pts.size() >= 2) {
        const float x0 = toX(l.pts[(size_t)jlimit(0, (int)l.pts.size() - 1, l.loopStart)].t), x1 = toX(l.pts.back().t);
        g.setColour(pal::lane(cur).withAlpha(0.08f));
        g.fillRect(Rectangle<float>(x0, graph.getY(), x1 - x0, graph.getHeight()));
        g.setColour(pal::lane(cur).withAlpha(0.5f));
        g.drawVerticalLine((int)x0, graph.getY(), graph.getBottom());
        g.drawVerticalLine((int)x1, graph.getY(), graph.getBottom());
    }

    // ghost lanes
    const int N = jmax(64, (int)graph.getWidth() / 2);
    for (int li = 0; li < tf::NumLanes; ++li) {
        if (li == cur) continue;
        Path p;
        if (lanes[(size_t)li].sync != l.sync) continue; // different time base: not comparable on this grid
        for (int k = 0; k <= N; ++k) {
            const float t = VL * (float)k / (float)N;
            const Point<float> pt(toX(t), graph.getBottom() - norm(li, lanes[(size_t)li].eval(t)) * graph.getHeight());
            if (k == 0) p.startNewSubPath(pt); else p.lineTo(pt);
        }
        g.setColour(pal::lane(li).withAlpha(0.22f));
        g.strokePath(p, PathStrokeType(1.2f));
    }

    // main curve
    Path curve, fill;
    const float baseY = cur == tf::LaneDrift ? toY(cur, 0.0f) : graph.getBottom();
    for (int k = 0; k <= N; ++k) {
        const float t = VL * (float)k / (float)N;
        const Point<float> pt(toX(t), toY(cur, l.eval(t)));
        if (k == 0) { curve.startNewSubPath(pt); fill.startNewSubPath(pt.x, baseY); fill.lineTo(pt); }
        else { curve.lineTo(pt); fill.lineTo(pt); }
    }
    fill.lineTo(graph.getRight(), baseY); fill.closeSubPath();
    const auto col = pal::lane(cur);
    g.setGradientFill(ColourGradient(col.withAlpha(0.28f), 0, graph.getY(), col.withAlpha(0.02f), 0, graph.getBottom(), false));
    g.fillPath(fill);
    g.setColour(col); g.strokePath(curve, PathStrokeType(2.2f));

    // handles
    for (int i = 1; i < (int)l.pts.size(); ++i) {
        const auto hp = handlePos(i);
        Path d; d.addPolygon(hp, 4, i == hoverHandle ? 6.5f : 5.0f, MathConstants<float>::pi / 4.0f);
        g.setColour(i == hoverHandle ? pal::text : col.withAlpha(0.55f)); g.fillPath(d);
    }
    // points
    for (int i = 0; i < (int)l.pts.size(); ++i) {
        const Point<float> pt(toX(l.pts[(size_t)i].t), toY(cur, l.pts[(size_t)i].v));
        const float rr = i == hoverPt || (drag == Drag::Point && i == dragIdx) ? 7.0f : 5.5f;
        g.setColour(pal::bg); g.fillEllipse(Rectangle<float>(rr * 2 + 3, rr * 2 + 3).withCentre(pt));
        g.setColour(i == 0 ? col.darker(0.2f) : col); g.fillEllipse(Rectangle<float>(rr * 2, rr * 2).withCentre(pt));
        if (l.loop && i == l.loopStart) { g.setColour(pal::text); g.drawEllipse(Rectangle<float>(rr * 2 + 6, rr * 2 + 6).withCentre(pt), 1.3f); }
    }

    // playhead
    if (lastPlay >= 0 && lastPlay <= VL) {
        const float x = toX(lastPlay);
        g.setColour(pal::text.withAlpha(0.55f)); g.drawVerticalLine((int)x, graph.getY(), graph.getBottom());
        g.setColour(pal::text); g.fillEllipse(Rectangle<float>(7, 7).withCentre({ x, toY(cur, l.eval(lastPlay)) }));
    }
    g.restoreState();

    // value readout for hovered / dragged point
    const int show = drag == Drag::Point ? dragIdx : hoverPt;
    if (show >= 0 && show < (int)l.pts.size()) {
        const auto& p = l.pts[(size_t)show];
        String txt = (l.sync ? String(p.t, 2) + " beats   " : String(p.t, 3) + " s   ") + (cur == tf::LaneFilter ? String((int)p.v) : String(p.v, 2)) + (String(in.unit).isNotEmpty() ? " " + String(in.unit) : "");
        g.setColour(pal::text); g.setFont(pal::font(12.5f, true));
        g.drawText(txt, graph.reduced(8, 6).toNearestInt(), Justification::topRight);
    }
}

void LaneEditor::tick()
{
    const float t = proc.engine().uiLaneTime[(size_t)cur].load();
    if (std::abs(t - lastPlay) > 1e-4f) { lastPlay = t; repaint(graph.toNearestInt().expanded(8)); }
}

void LaneEditor::mouseMove(const MouseEvent& e)
{
    const int hp = hitPoint(e.position), hh = hp >= 0 ? -1 : hitHandle(e.position);
    if (hp != hoverPt || hh != hoverHandle) { hoverPt = hp; hoverHandle = hh; repaint(); }
    setMouseCursor(hp >= 0 ? MouseCursor::DraggingHandCursor : hh >= 0 ? MouseCursor::UpDownResizeCursor : MouseCursor::NormalCursor);
}

void LaneEditor::mouseDown(const MouseEvent& e)
{
    drag = Drag::None;
    const int hp = hitPoint(e.position);
    if (e.mods.isPopupMenu() && hp >= 0) {
        PopupMenu m;
        m.addItem(1, "Loop from this point", hp < (int)lane().pts.size() - 1);
        m.addItem(2, "Reset curve", hp > 0);
        m.addItem(3, "Delete point", hp > 0);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(this).withMousePosition(),
                        [safe = Component::SafePointer<LaneEditor>(this), hp](int r) {
            if (safe == nullptr || r == 0) return; // editor closed while the menu was open
            auto* self = safe.getComponent();
            auto& l = self->lane();
            if (hp >= (int)l.pts.size()) return;
            if (r == 1) { l.loopStart = hp; l.loop = true; self->updateLoopButton(); }
            if (r == 2) l.pts[(size_t)hp].curve = 0;
            if (r == 3) { l.pts.erase(l.pts.begin() + hp); if (l.loopStart >= hp && l.loopStart > 0) --l.loopStart; }
            self->commit();
        });
        return;
    }
    if (hp >= 0) { drag = Drag::Point; dragIdx = hp; return; }
    const int hh = hitHandle(e.position);
    if (hh >= 0) { drag = Drag::Curve; dragIdx = hh; dragStartY = e.position.y; dragStartCurve = lane().pts[(size_t)hh].curve; }
}

void LaneEditor::mouseDrag(const MouseEvent& e)
{
    auto& l = lane();
    if (drag == Drag::Point && dragIdx >= 0 && dragIdx < (int)l.pts.size()) {
        auto& p = l.pts[(size_t)dragIdx];
        if (dragIdx == 0) p.t = 0;
        else {
            const float lo = l.pts[(size_t)dragIdx - 1].t + 0.005f;
            const float hi = dragIdx + 1 < (int)l.pts.size() ? l.pts[(size_t)dragIdx + 1].t - 0.005f : viewLen();
            p.t = jlimit(lo, jmax(lo, hi), snap(fromX(e.position.x), e));
        }
        p.v = fromY(cur, jlimit(graph.getY(), graph.getBottom(), e.position.y));
        if (cur == tf::LaneDrift && std::abs(p.v) < 0.15f) p.v = 0; // snap to zero
        commit();
    } else if (drag == Drag::Curve && dragIdx > 0 && dragIdx < (int)l.pts.size()) {
        const auto& a = l.pts[(size_t)dragIdx - 1];
        auto& b = l.pts[(size_t)dragIdx];
        const float sign = toY(cur, b.v) < toY(cur, a.v) ? -1.0f : 1.0f;
        b.curve = jlimit(-10.0f, 10.0f, dragStartCurve + sign * (dragStartY - e.position.y) / graph.getHeight() * 14.0f);
        commit();
    }
}

void LaneEditor::mouseUp(const MouseEvent&) { drag = Drag::None; repaint(); }

void LaneEditor::mouseDoubleClick(const MouseEvent& e)
{
    auto& l = lane();
    const int hp = hitPoint(e.position);
    if (hp > 0) {
        l.pts.erase(l.pts.begin() + hp);
        if (l.loopStart >= hp && l.loopStart > 0) --l.loopStart;
        if (l.loop && l.pts.size() < 2) l.loop = false;
        updateLoopButton(); commit(); return;
    }
    if (hp == 0 || hitHandle(e.position) >= 0 || !graph.contains(e.position) || l.pts.size() >= 48) return;
    const tf::LanePoint np { jlimit(0.001f, viewLen(), snap(fromX(e.position.x), e)), fromY(cur, e.position.y), 0.0f };
    for (auto& q : l.pts) if (std::abs(q.t - np.t) < 1e-4f) return; // a point is already there
    auto it = std::upper_bound(l.pts.begin(), l.pts.end(), np.t, [](float t, const tf::LanePoint& p) { return t < p.t; });
    const int idx = (int)(it - l.pts.begin());
    l.pts.insert(it, np);
    if (l.loopStart >= idx && idx > 0 && l.loopStart > 0) ++l.loopStart;
    hoverPt = idx; commit();
}

// ============================================================ wave view
WaveView::WaveView(TailformProcessor& p) : proc(p)
{
    att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, ids::table, tableBox);
    tableBox.addItemList(tableNames(), 1);
    tableBox.setSelectedItemIndex((int)proc.apvts.getRawParameterValue(ids::table)->load(), dontSendNotification);
    addAndMakeVisible(tableBox);
    importBtn.setTooltip("Load a wavetable, single cycle or any sample (or drag a file onto this panel)");
    importBtn.onClick = [this] { browse(); };
    addAndMakeVisible(importBtn);
    resampleBtn.setTooltip("Turn the current sound (grit, filter, texture...) into the custom wavetable, then keep processing it");
    resampleBtn.onClick = [this] {
        status = proc.resampleToWavetable(); statusError = status.startsWith("Nothing") || status.startsWith("Resample failed");
        statusUntil = Time::getMillisecondCounter() + 4000; setView(0); repaint();
    };
    addAndMakeVisible(resampleBtn);
    const char* names[] = { "WAVE", "FILTER", "SCOPE" };
    for (int i = 0; i < 3; ++i) {
        viewBtn[i].setButtonText(names[i]); viewBtn[i].setRadioGroupId(99); viewBtn[i].setClickingTogglesState(true);
        viewBtn[i].onClick = [this, i] { if (viewBtn[i].getToggleState()) setView(i); };
        addAndMakeVisible(viewBtn[i]);
    }
    viewBtn[0].setToggleState(true, dontSendNotification);
}

void WaveView::setView(int v)
{
    view = v;
    viewBtn[v].setToggleState(true, dontSendNotification);
    repaint();
}

// drag a rendered note out of the plugin into the DAW
void WaveView::mouseDown(const MouseEvent&) { dragStarted = false; }
void WaveView::mouseDrag(const MouseEvent& e)
{
    if (dragStarted || !dragArea.contains(e.mouseDownPosition) || e.getDistanceFromDragStart() < 5) return;
    dragStarted = true;
    const auto f = proc.renderNoteToWav(36, 2.0);
    if (f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this);
}

static bool isAudioFile(const File& f) { return f.hasFileExtension("wav;aif;aiff;flac;ogg;mp3"); }

bool WaveView::isInterestedInFileDrag(const StringArray& files)
{
    for (auto& f : files) if (isAudioFile(File(f))) return true;
    return false;
}

void WaveView::filesDropped(const StringArray& files, int, int)
{
    dragOver = false;
    for (auto& f : files) if (isAudioFile(File(f))) { importFile(File(f)); break; }
    repaint();
}

void WaveView::browse()
{
    chooser = std::make_unique<FileChooser>("Import a wavetable or sample", File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                         [safe = Component::SafePointer<WaveView>(this)](const FileChooser& fc) {
        const auto f = fc.getResult();
        if (safe != nullptr && f.existsAsFile()) safe->importFile(f);
    });
}

void WaveView::importFile(const File& f)
{
    String msg;
    statusError = !proc.importWavetableFile(f, msg);
    status = msg;
    statusUntil = Time::getMillisecondCounter() + 6000;
    shownTable = -1; // force redraw
    repaint();
}

float WaveView::currentMorph() const
{
    if (proc.engine().uiNoteTime.load() >= 0) return proc.engine().uiMorph.load();
    const auto ls = proc.getLanes();
    const float base = ls[tf::LaneMorph].pts.empty() ? 0.3f : ls[tf::LaneMorph].pts.front().v;
    return jlimit(0.0f, 1.0f, base + proc.apvts.getRawParameterValue(ids::morphOffset)->load());
}

// the motion filter's response right now (follows the curve, scenes, macros), drawn from its transfer function
void WaveView::paintFilter(Graphics& g)
{
    auto& e = proc.engine();
    const int mode = e.uiFilterMode.load(); const float fc = e.uiFilterHz.load(), q = jmax(0.5f, e.uiFilterQ.load());
    const float gain = e.uiFilterGain.load(), fb = e.uiCombFb.load();
    const float sr = proc.getSampleRate() > 0 ? (float)proc.getSampleRate() : 48000.0f;
    const auto a = area;
    g.setColour(pal::border.withAlpha(0.6f));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f }) {
        const float x = a.getX() + a.getWidth() * std::log(f / 20.0f) / std::log(1000.0f);
        g.drawVerticalLine((int)x, a.getY(), a.getBottom());
        g.setColour(pal::dim); g.setFont(pal::font(10.5f));
        g.drawText(f >= 1000 ? String(f / 1000.0f, 0) + "k" : String((int)f), (int)x - 15, (int)a.getBottom() + 1, 30, 12, Justification::centred);
        g.setColour(pal::border.withAlpha(0.6f));
    }
    auto yOf = [&](float db) { return a.getY() + a.getHeight() * (1.0f - (jlimit(-36.0f, 24.0f, db) + 36.0f) / 60.0f); };
    g.setColour(pal::border); g.drawHorizontalLine((int)yOf(0), a.getX(), a.getRight());
    using C = std::complex<double>;
    const double wc = std::tan(MathConstants<double>::pi * fc / sr);
    Path p;
    for (int i = 0; i <= 240; ++i) {
        const double f = 20.0 * std::pow(1000.0, i / 240.0);
        const C s(0.0, std::tan(MathConstants<double>::pi * std::min(f, 0.49 * sr) / sr) / wc);
        const C den = s * s + s / (double)q + 1.0;
        C h = 1.0;
        switch ((tf::FilterMode)mode) {
            case tf::FilterMode::Peak: case tf::FilterMode::PeakComb: h = (1.0 + (double)gain * (s / den)) / (1.0 + 0.3 * gain); break;
            case tf::FilterMode::LowPass12: h = 1.0 / den; break;
            case tf::FilterMode::LowPass24: h = (1.0 / (s * s + s / 0.5412 + 1.0)) * (1.0 / den); break;
            case tf::FilterMode::HighPass: h = s * s / den; break;
            case tf::FilterMode::BandPass: h = (s / (double)q) / den; break;
            case tf::FilterMode::Notch: h = (s * s + 1.0) / den; break;
            case tf::FilterMode::Acid: { const double k = jlimit(0.0, 1.0, (q - 0.5) / 12.0) * 3.95; const C one = 1.0 + s;
                                         h = (1.0 + 0.3 * k) / (one * one * one * one + k); break; }
            case tf::FilterMode::Ladder: { const double k = jlimit(0.0, 1.0, (q - 0.5) / 12.0) * 3.8; const C one = 1.0 + s;
                                           h = (1.0 + 0.2 * k) / (one * one * one * one + k); break; }
            default: break;
        }
        if (mode == (int)tf::FilterMode::Comb || mode == (int)tf::FilterMode::PeakComb) {
            const double d = sr / std::max(fc, 20.0f);
            const C z = std::polar(1.0, -2.0 * MathConstants<double>::pi * f / sr * d);
            h *= (1.0 - 0.5 * std::abs(fb)) / (1.0 - (double)fb * z);
        }
        const float db = (float)(20.0 * std::log10(std::max(std::abs(h), 1e-6)));
        const float x = a.getX() + a.getWidth() * (float)i / 240.0f;
        if (i == 0) p.startNewSubPath(x, yOf(db)); else p.lineTo(x, yOf(db));
    }
    g.setColour(pal::lane(tf::LaneFilter).withAlpha(0.25f)); g.strokePath(p, PathStrokeType(6.0f));
    g.setColour(pal::lane(tf::LaneFilter)); g.strokePath(p, PathStrokeType(2.0f));
    g.setColour(pal::dim); g.setFont(pal::font(12.0f));
    g.drawText(String(roundToInt(fc)) + " Hz", area.toNearestInt().withTop((int)area.getBottom()).withHeight(14), Justification::centredRight);
    if (mode == (int)tf::FilterMode::Off) g.drawText("filter off", area.toNearestInt().withTop((int)area.getBottom()).withHeight(14), Justification::centredLeft);
}

// the output: a few cycles locked to the note, plus a level meter
void WaveView::paintScope(Graphics& g)
{
    auto& e = proc.engine();
    const int w = e.scopeWrite.load(std::memory_order_acquire);
    const float sr = proc.getSampleRate() > 0 ? (float)proc.getSampleRate() : 48000.0f;
    const float period = sr / jmax(20.0f, e.uiPitchHz.load());
    const int span = jlimit(256, tf::Engine::ScopeSize / 2, (int)(period * 3.0f));
    // trigger: the last rising zero crossing that leaves a full span after it
    int start = (w - span - 1 + tf::Engine::ScopeSize) & (tf::Engine::ScopeSize - 1);
    for (int k = 0; k < (int)period * 2 && k < tf::Engine::ScopeSize / 2; ++k) {
        const int i = (w - span - 2 - k + 2 * tf::Engine::ScopeSize) & (tf::Engine::ScopeSize - 1), j = (i + 1) & (tf::Engine::ScopeSize - 1);
        if (e.scope[(size_t)i] < 0.0f && e.scope[(size_t)j] >= 0.0f) { start = j; break; }
    }
    auto a = area.withTrimmedRight(26);
    g.setColour(pal::border); g.drawHorizontalLine((int)a.getCentreY(), a.getX(), a.getRight());
    Path p;
    for (int i = 0; i < span; ++i) {
        const float v = jlimit(-1.0f, 1.0f, e.scope[(size_t)((start + i) & (tf::Engine::ScopeSize - 1))]);
        const float x = a.getX() + a.getWidth() * (float)i / (float)(span - 1), y = a.getCentreY() - v * a.getHeight() * 0.48f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    g.setColour(pal::accent.withAlpha(0.25f)); g.strokePath(p, PathStrokeType(5.0f));
    g.setColour(pal::accent); g.strokePath(p, PathStrokeType(1.8f));
    // meter
    auto m = area.withLeft(area.getRight() - 18);
    for (int c = 0; c < 2; ++c) {
        auto bar = m.withWidth(7.0f).withX(m.getX() + 9.0f * (float)c);
        const float pk = c == 0 ? e.uiPeakL.load() : e.uiPeakR.load();
        const float db = 20.0f * std::log10(jmax(pk, 1e-5f)), h = jlimit(0.0f, 1.0f, (db + 48.0f) / 48.0f);
        g.setColour(pal::track); g.fillRect(bar);
        g.setColour(db > -1.0f ? Colour(0xffff5a5a) : pal::lane(4)); g.fillRect(bar.withTop(bar.getBottom() - bar.getHeight() * h));
    }
}

void WaveView::tick()
{
    if (view != 0) repaint(); // filter + scope are live
    const float m = currentMorph();
    const int t = (int)proc.apvts.getRawParameterValue(ids::table)->load();
    if (std::abs(m - shownMorph) > 0.002f || t != shownTable) { shownMorph = m; shownTable = t; repaint(); }
    if (status.isNotEmpty() && Time::getMillisecondCounter() > statusUntil) { status = {}; repaint(); }
}

void WaveView::resized()
{
    auto r = getLocalBounds().reduced(12, 0);
    r.removeFromTop(6);
    auto row = r.removeFromTop(30).withTrimmedLeft(110);
    importBtn.setBounds(row.removeFromRight(78));
    row.removeFromRight(6);
    tableBox.setBounds(row);
    auto bottom = r.removeFromBottom(34).reduced(0, 4);
    for (int i = 0; i < 3; ++i) viewBtn[i].setBounds(bottom.removeFromLeft(66).reduced(1, 0));
    dragArea = bottom.removeFromRight(84).toFloat();
    bottom.removeFromRight(6);
    resampleBtn.setBounds(bottom.removeFromRight(92));
    area = r.toFloat().reduced(4, 14);
}

void WaveView::paint(Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(pal::panel); g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(pal::border); g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
    g.setColour(pal::accent); g.setFont(pal::font(13.0f, true));
    g.drawText("WAVETABLE", 14, 12, 100, 18, Justification::left);
    // drag-out handle
    g.setColour(pal::panelHi); g.fillRoundedRectangle(dragArea, 5.0f);
    g.setColour(pal::border); g.drawRoundedRectangle(dragArea, 5.0f, 1.0f);
    g.setColour(pal::text); g.setFont(pal::font(12.0f, true));
    g.drawText("DRAG WAV", dragArea, Justification::centred);
    if (view == 1) { paintFilter(g); return; }
    if (view == 2) { paintScope(g); return; }
    paintWave(g);
}

void WaveView::paintWave(Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(0.5f);

    const bool isCustom = tf::TableBank::isCustom(shownTable);
    const tf::WaveTable* custom = proc.customTableForUI();
    if (dragOver) {
        g.setColour(pal::accent.withAlpha(0.12f)); g.fillRoundedRectangle(bounds.reduced(3), 7.0f);
        g.setColour(pal::accent); g.drawRoundedRectangle(bounds.reduced(3), 7.0f, 2.0f);
    }
    if (isCustom && custom == nullptr) {
        g.setColour(pal::dim); g.setFont(pal::font(15.0f));
        g.drawFittedText("Drop a wavetable, single cycle\nor any sample here\n(or press IMPORT)", area.toNearestInt(), Justification::centred, 3);
        return;
    }
    const auto& table = isCustom ? *custom : tf::TableBank::get().forMenu(shownTable);
    const int frames = 14, pts = 220;
    const float depthX = area.getWidth() * 0.22f, depthY = area.getHeight() * 0.32f;
    const float w = area.getWidth() - depthX, h = area.getHeight() - depthY;
    auto drawFrame = [&](float morph, float ox, float oy, float amp, Colour c, float thick) {
        Path p;
        for (int i = 0; i <= pts; ++i) {
            const double ph = (double)i / pts * 0.9999;
            const float v = table.read(ph, morph, 0.0f);
            const Point<float> pt(area.getX() + ox + w * (float)i / pts, area.getBottom() - oy - h * 0.5f - v * h * 0.45f * amp);
            if (i == 0) p.startNewSubPath(pt); else p.lineTo(pt);
        }
        g.setColour(c); g.strokePath(p, PathStrokeType(thick));
    };
    for (int k = frames - 1; k >= 0; --k) {
        const float m = (float)k / (frames - 1);
        drawFrame(m, depthX * m, depthY * m, 0.85f, pal::dim.withAlpha(0.12f + 0.1f * (1 - m)), 1.0f);
    }
    const float m = shownMorph;
    drawFrame(m, depthX * m, depthY * m, 0.85f, pal::lane(tf::LaneMorph).withAlpha(0.25f), 6.0f);
    drawFrame(m, depthX * m, depthY * m, 0.85f, pal::lane(tf::LaneMorph), 2.2f);
    g.setColour(pal::dim); g.setFont(pal::font(12.0f));
    g.drawText("morph " + String(m, 2), area.toNearestInt().withTop((int)area.getBottom()).withHeight(14), Justification::centredRight);
    if (isCustom && proc.customName.isNotEmpty())
        g.drawText(proc.customName, area.toNearestInt().withTop((int)area.getBottom()).withHeight(14), Justification::centredLeft);
    if (status.isNotEmpty()) {
        auto box = getLocalBounds().toFloat().reduced(14, 0).withHeight(26).withY(50);
        g.setColour(Colour(0xee101114)); g.fillRoundedRectangle(box, 5);
        g.setColour(statusError ? Colour(0xffff6b6b) : pal::text); g.setFont(pal::font(12.5f));
        g.drawFittedText(status, box.reduced(8, 0).toNearestInt(), Justification::centredLeft, 1);
    }
}

// ============================================================ scene strip
SceneStrip::SceneStrip(TailformProcessor& p, AudioProcessorValueTreeState& s)
    : proc(p), count(s, ids::sceneCount, "Scenes"), mode(s, ids::sceneMode, "Per note"),
      macro(s, ids::sceneMacro, "Scene"), glide(s, ids::sceneGlide, "Glide"), match(s, ids::levelMatch, "LEVEL MATCH")
{
    for (int i = 0; i < tf::MaxScenes; ++i) {
        sceneBtn[i].setButtonText(String::charToString((juce_wchar)('A' + i)));
        sceneBtn[i].onClick = [this, i] { proc.selectEditScene(i); tick(); };
        sceneBtn[i].setTooltip("Edit scene " + sceneBtn[i].getButtonText() + " (the BODY, GRIT and MOTION FILTER knobs)");
        addAndMakeVisible(sceneBtn[i]);
    }
    for (auto* c : std::initializer_list<Component*> { &count, &mode, &macro, &glide, &match, &copyBtn, &pasteBtn, &hint }) addAndMakeVisible(c);
    copyBtn.onClick = [this] { proc.copyScene(); };
    pasteBtn.onClick = [this] { proc.pasteScene(); };
    copyBtn.setTooltip("Copy this scene's sound"); pasteBtn.setTooltip("Paste a copied sound into this scene");
    hint.setText("A scene = body, osc B, grit, filter, texture\nand chain order. Sub, pitch and amp are shared.", dontSendNotification);
    hint.setFont(pal::font(11.5f)); hint.setColour(Label::textColourId, pal::dim);
}

void SceneStrip::tick()
{
    const int edit = proc.getEditScene(), n = proc.getSceneCount();
    const float pos = proc.engine().uiNoteTime.load() >= 0 ? proc.engine().uiScenePos.load() : -1.0f;
    if (edit != shownEdit || n != shownCount) {
        shownEdit = edit; shownCount = n;
        for (int i = 0; i < tf::MaxScenes; ++i) {
            sceneBtn[i].setToggleState(i == edit, dontSendNotification);
            sceneBtn[i].setEnabled(i < n);
            sceneBtn[i].setAlpha(i < n ? 1.0f : 0.3f);
        }
        repaint();
    }
    if (std::abs(pos - shownPos) > 0.005f) { shownPos = pos; repaint(); }
}

void SceneStrip::paint(Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(pal::panel); g.fillRoundedRectangle(r, 8.0f);
    g.setColour(pal::border); g.drawRoundedRectangle(r, 8.0f, 1.0f);
    g.setColour(pal::accent); g.setFont(pal::font(13.0f, true));
    g.drawText("SCENES", 14, 8, 80, 18, Justification::left);
    g.setColour(pal::dim); g.setFont(pal::font(11.5f));
    g.drawText("editing " + String::charToString((juce_wchar)('A' + shownEdit)), 14, 28, 80, 16, Justification::left);
    // live position marker under the scene buttons
    if (shownPos >= 0 && shownCount > 1) {
        const auto a = sceneBtn[0].getBounds().toFloat(), b = sceneBtn[shownCount - 1].getBounds().toFloat();
        const float x = a.getCentreX() + (b.getCentreX() - a.getCentreX()) * shownPos / (float)(shownCount - 1);
        const float y = a.getBottom() + 6;
        g.setColour(pal::lane(tf::LaneScene).withAlpha(0.35f));
        g.fillRoundedRectangle(a.getCentreX(), y + 1, b.getCentreX() - a.getCentreX(), 3, 1.5f);
        g.setColour(pal::lane(tf::LaneScene)); g.fillEllipse(x - 5, y - 2, 10, 10);
    }
}

void SceneStrip::resized()
{
    auto r = getLocalBounds().reduced(10, 6);
    r.removeFromLeft(86);
    auto btns = r.removeFromLeft(8 * 44);
    for (int i = 0; i < tf::MaxScenes; ++i) sceneBtn[i].setBounds(btns.getX() + i * 44 + 2, btns.getY() + 10, 40, 34);
    r.removeFromLeft(14);
    count.setBounds(r.removeFromLeft(76));
    mode.setBounds(r.removeFromLeft(140));
    macro.setBounds(r.removeFromLeft(70));
    glide.setBounds(r.removeFromLeft(70));
    r.removeFromLeft(8);
    auto col = r.removeFromLeft(124);
    match.setBounds(col.removeFromTop(col.getHeight() / 2).reduced(0, 3));
    copyBtn.setBounds(col.removeFromLeft(60).reduced(2, 4));
    pasteBtn.setBounds(col.reduced(2, 4));
    r.removeFromLeft(10);
    hint.setBounds(r);
}

// ============================================================ texture: sample slot + generate
SampleSlot::SampleSlot(TailformProcessor& p, Kind k) : proc(p), kind(k)
{
    if (kind == CabinetIR) loadBtn.setButtonText("LOAD IR");
    if (kind == TransientSample) loadBtn.setButtonText("LOAD HIT");
    loadBtn.setTooltip(kind == CabinetIR ? "Load a speaker cabinet impulse response (or drop a file here)"
                     : kind == TransientSample ? "Load a one-shot for the transient layer (or drop a file here)"
                     : "Load a sample for the texture layer (or drop a file here)");
    loadBtn.onClick = [this] { browse(); };
    addAndMakeVisible(loadBtn);
}

void SampleSlot::browse() // a member function: MSVC mis-reads `this` in a lambda nested inside another lambda
{
    chooser = std::make_unique<FileChooser>(kind == CabinetIR ? "Load a cabinet IR" : kind == TransientSample ? "Load a transient" : "Load a texture sample",
                                            File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                         [safe = Component::SafePointer<SampleSlot>(this)](const FileChooser& fc) {
        const auto f = fc.getResult();
        if (safe != nullptr && f.existsAsFile()) safe->load(f);
    });
}

void SampleSlot::load(const File& f)
{
    String msg;
    statusError = !(kind == CabinetIR ? proc.loadCabIR(f, msg) : kind == TransientSample ? proc.loadTransientSample(f, msg) : proc.loadTextureSample(f, msg));
    status = msg;
    repaint();
}

bool SampleSlot::isInterestedInFileDrag(const StringArray& files)
{
    for (auto& f : files) if (File(f).hasFileExtension("wav;aif;aiff;flac;ogg;mp3")) return true;
    return false;
}

void SampleSlot::filesDropped(const StringArray& files, int, int)
{
    dragOver = false;
    for (auto& f : files) if (File(f).hasFileExtension("wav;aif;aiff;flac;ogg;mp3")) { load(File(f)); break; }
    repaint();
}

void SampleSlot::paint(Graphics& g)
{
    if (dragOver) { g.setColour(pal::accent.withAlpha(0.15f)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 6); }
    g.setFont(pal::font(11.5f));
    g.setColour(statusError ? Colour(0xffff6b6b) : pal::dim);
    const String nm = currentName();
    const String name = nm.isNotEmpty() ? nm : String(kind == CabinetIR ? "no IR (drop one here)" : "no sample (drop one here)");
    g.drawFittedText(status.isNotEmpty() ? status : name, getLocalBounds().withTrimmedTop(54).reduced(2, 0), Justification::centredTop, 3);
}

String SampleSlot::currentName() const
{
    return kind == CabinetIR ? proc.cabIRName : kind == TransientSample ? proc.transientName : proc.textureSampleName;
}

void SampleSlot::resized() { loadBtn.setBounds(getLocalBounds().withTrimmedTop(16).withHeight(32).reduced(2, 0)); }

GeneratePanel::GeneratePanel(TailformProcessor& p) : proc(p)
{
    gen.setTooltip("Build a texture from the loaded sample's character (pitched/noisy, bright/dark)");
    rnd.setTooltip("New random texture (level is matched by ear)");
    nudge.setTooltip("Small random changes");
    undo.setTooltip("Step back");
    gen.onClick = [this] { status = proc.generateTexture(); repaint(); };
    rnd.onClick = [this] { proc.randomizeTexture(); status = "randomized"; repaint(); };
    nudge.onClick = [this] { proc.nudgeTexture(); status = "nudged"; repaint(); };
    undo.onClick = [this] { status = proc.undoTexture() ? "undone" : "nothing to undo"; repaint(); };
    for (auto* b : { &gen, &rnd, &nudge, &undo }) addAndMakeVisible(*b);
}

void GeneratePanel::paint(Graphics& g)
{
    g.setColour(pal::dim); g.setFont(pal::font(11.5f));
    g.drawFittedText(status, getLocalBounds().removeFromBottom(30), Justification::centred, 2);
}

void GeneratePanel::resized()
{
    auto r = getLocalBounds().withTrimmedTop(14).withTrimmedBottom(32);
    auto top = r.removeFromTop(r.getHeight() / 2);
    gen.setBounds(top.removeFromLeft(top.getWidth() / 2).reduced(3));
    rnd.setBounds(top.reduced(3));
    nudge.setBounds(r.removeFromLeft(r.getWidth() / 2).reduced(3));
    undo.setBounds(r.reduced(3));
}

// ============================================================ preset bar
PresetBar::PresetBar(TailformProcessor& p) : proc(p)
{
    prev.onClick = [this] { step(-1); };
    next.onClick = [this] { step(1); };
    nameBtn.onClick = [this] { if (onBrowse) onBrowse(); else showMenu(); };
    saveBtn.onClick = [this] { saveAs(); };
    initBtn.onClick = [this] { proc.initPreset(); };
    varyBtn.onClick = [this] { proc.varySound(ModifierKeys::currentModifiers.isShiftDown() ? 2.0f : 1.0f); tick(); };
    helpBtn.setClickingTogglesState(true);
    helpBtn.setTooltip("Help: hover over any control to see what it does. Click again to turn the tips off");
    helpBtn.onClick = [this] { TailformSettings::set("helpTips", helpBtn.getToggleState()); setHelp(helpBtn.getToggleState()); };
    varyBtn.setTooltip("A close variation of this sound: same notes, same loudness. Shift-click for a bigger step, undo to go back");
    undoBtn.onClick = [this] { proc.undo(); tick(); };
    redoBtn.onClick = [this] { proc.redo(); tick(); };
    undoBtn.setTooltip("Undo (Ctrl+Z)"); redoBtn.setTooltip("Redo (Ctrl+Shift+Z)");
    for (auto* b : { (Button*)&prev, (Button*)&next, (Button*)&nameBtn, (Button*)&saveBtn, (Button*)&initBtn, (Button*)&varyBtn, (Button*)&helpBtn, (Button*)&undoBtn, (Button*)&redoBtn })
        addAndMakeVisible(*b);
    refresh();
    tick();
}

void PresetBar::tick()
{
    undoBtn.setEnabled(proc.canUndo());
    redoBtn.setEnabled(proc.canRedo());
}

void UndoArrowButton::paintButton(Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(pal::panel.brighter(down ? 0.25f : over ? 0.12f : 0.05f));
    g.fillRoundedRectangle(r, 5.0f);
    const auto col = isEnabled() ? (over ? pal::accent : pal::text) : pal::text.withAlpha(0.25f);
    // a U-turn arrow: head on the left (undo) or right (redo), drawn for undo and mirrored for redo
    const float cx = r.getCentreX(), cy = r.getCentreY(), u = r.getHeight() * 0.07f;
    Path p;
    p.startNewSubPath(cx - 3.2f * u, cy - 1.6f * u);
    p.lineTo(cx + 1.2f * u, cy - 1.6f * u);
    p.addCentredArc(cx + 1.2f * u, cy + 0.4f * u, 2.0f * u, 2.0f * u, 0.0f, 0.0f, MathConstants<float>::pi, false);
    p.lineTo(cx - 1.0f * u, cy + 2.4f * u);
    Path head;
    head.addTriangle(cx - 4.6f * u, cy - 1.6f * u, cx - 2.6f * u, cy - 3.3f * u, cx - 2.6f * u, cy + 0.1f * u);
    if (isRedo) {
        const auto flip = AffineTransform::scale(-1.0f, 1.0f, cx, cy);
        p.applyTransform(flip); head.applyTransform(flip);
    }
    g.setColour(col);
    g.strokePath(p, PathStrokeType(1.6f, PathStrokeType::curved, PathStrokeType::rounded));
    g.fillPath(head);
}

void PresetBar::refresh()
{
    String t = proc.presetName;
    if (proc.factoryIndex >= 0) t = String(proc.factory()[(size_t)proc.factoryIndex].category) + "   /   " + t;
    nameBtn.setButtonText(t);
}

void PresetBar::step(int d)
{
    const int n = (int)proc.factory().size();
    const int idx = proc.factoryIndex < 0 ? (d > 0 ? 0 : n - 1) : (proc.factoryIndex + d + n) % n;
    proc.loadFactoryPreset(idx);
}

void PresetBar::showMenu()
{
    PopupMenu root;
    StringArray cats;
    for (auto& fp : proc.factory()) cats.addIfNotAlreadyThere(fp.category);
    for (auto& c : cats) {
        PopupMenu sub;
        for (int i = 0; i < (int)proc.factory().size(); ++i)
            if (proc.factory()[(size_t)i].category == c)
                sub.addItem(1000 + i, proc.factory()[(size_t)i].name, true, i == proc.factoryIndex);
        root.addSubMenu(c, sub);
    }
    auto files = TailformProcessor::userPresetFolder().findChildFiles(File::findFiles, false, "*.tfpreset");
    files.sort();
    PopupMenu user;
    for (int k = 0; k < files.size(); ++k) user.addItem(5000 + k, files[k].getFileNameWithoutExtension());
    if (files.isEmpty()) user.addItem(-1, "(no saved presets yet)", false);
    root.addSeparator();
    root.addSubMenu("USER", user);
    root.addSeparator();
    root.addItem(1, "Save preset as...");
    root.addItem(2, "Init");
    root.addItem(3, "Open preset folder");
    root.showMenuAsync(PopupMenu::Options().withTargetComponent(&nameBtn).withMinimumWidth(nameBtn.getWidth()),
        [safe = Component::SafePointer<PresetBar>(this), files](int r) {
            if (safe == nullptr || r == 0) return;
            auto* self = safe.getComponent();
            auto& proc = self->proc;
            if (r >= 5000) { if (r - 5000 < files.size()) proc.loadUserPreset(files[r - 5000]); }
            else if (r >= 1000) proc.loadFactoryPreset(r - 1000);
            else if (r == 1) self->saveAs();
            else if (r == 2) proc.initPreset();
            else if (r == 3) TailformProcessor::userPresetFolder().startAsProcess();
        });
}

void PresetBar::saveAs()
{
    chooser = std::make_unique<FileChooser>("Save Tailform preset",
        TailformProcessor::userPresetFolder().getChildFile(proc.presetName + ".tfpreset"), "*.tfpreset");
    chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
        [safe = Component::SafePointer<PresetBar>(this)](const FileChooser& fc) {
            auto f = fc.getResult();
            if (safe == nullptr || f == File()) return;
            safe->proc.saveUserPreset(f.withFileExtension("tfpreset"));
            ++safe->proc.stateVersion;
        });
}

void PresetBar::paint(Graphics& g)
{
    g.setColour(pal::accent); g.setFont(pal::font(26.0f, true));
    g.drawText("TAILFORM", 18, 0, 200, getHeight(), Justification::centredLeft);
    // a small cog after the name: the logo opens the options
    const float cx = 166.0f, cy = getHeight() * 0.5f;
    g.setColour(pal::accent.withAlpha(0.6f));
    Path cog;
    for (int i = 0; i < 8; ++i) { cog.addRectangle(-1.6f, -7.0f, 3.2f, 3.0f); cog.applyTransform(AffineTransform::rotation(MathConstants<float>::twoPi / 8)); }
    cog.addEllipse(-4.6f, -4.6f, 9.2f, 9.2f);
    g.fillPath(cog, AffineTransform::translation(cx, cy));
    g.setColour(findColour(ResizableWindow::backgroundColourId).darker(0.3f)); g.fillEllipse(cx - 1.8f, cy - 1.8f, 3.6f, 3.6f);

}

void PresetBar::mouseUp(const MouseEvent& e)
{
    if (e.x < 180 && ! e.mouseWasDraggedSinceMouseDown()) showOptions();
}

void PresetBar::showOptions()
{
    PopupMenu m;
    m.addSectionHeader("Options (every Tailform)");
    PopupMenu sub;
    const int so = TailformSettings::initSubOct();
    for (int o = -2; o <= 0; ++o) sub.addItem(100 + o + 2, String(o), true, so == o);
    m.addSubMenu("Starting sub octave", sub);
    PopupMenu bend; const int br = TailformSettings::initBendRange();
    for (int v : { 1, 2, 5, 7, 12, 24 }) bend.addItem(200 + v, String(v) + " st", true, br == v);
    m.addSubMenu("Starting pitch bend range", bend);
    PopupMenu sc; const float ds = TailformSettings::defaultScale();
    for (int pct : { 70, 85, 100, 115, 130, 150 }) sc.addItem(300 + pct, String(pct) + "%", true, std::abs(ds * 100 - (float)pct) < 1);
    m.addSubMenu("Window size for new instances", sc);
    PopupMenu an; const float as = TailformSettings::analogScale();
    for (int pct : { 100, 75, 50, 25, 0 }) an.addItem(600 + pct, pct == 0 ? String("Off") : String(pct) + "%", true, std::abs(as * 100 - (float)pct) < 1);
    m.addSubMenu("Analog saturation, every preset", an);
    PopupMenu gr; const float gs = TailformSettings::gritScale();
    for (int pct : { 100, 85, 70, 50, 30 }) gr.addItem(800 + pct, String(pct) + "%", true, std::abs(gs * 100 - (float)pct) < 1);
    m.addSubMenu("Grit drive, every preset", gr);
    m.addItem(400, "Picking a preset returns to MAIN", true, TailformSettings::presetToMain());
    m.addSeparator();
    m.addItem(500, "These apply to INIT and new instances; saved projects keep their own settings", false, false);
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(this).withMousePosition(), [](int r) {
        if (r >= 100 && r < 103) TailformSettings::set("initSubOct", r - 102);
        else if (r >= 200 && r < 300) TailformSettings::set("initBendRange", r - 200);
        else if (r >= 300 && r < 400) TailformSettings::set("defaultScale", (r - 300) / 100.0);
        else if (r == 400) TailformSettings::set("presetToMain", ! TailformSettings::presetToMain());
        else if (r >= 800 && r <= 900) { TailformSettings::set("gritScale", (r - 800) / 100.0); TailformSettings::gritScaleLive().store((r - 800) / 100.0f); }
        else if (r >= 600 && r <= 700) { TailformSettings::set("analogScale", (r - 600) / 100.0); TailformSettings::analogScaleLive().store((r - 600) / 100.0f); }
    });
}

void PresetBar::resized()
{
    auto r = getLocalBounds().reduced(0, 10);
    auto mid = r.withLeft(628).withRight(1036); // right of the page tabs (room for six), left of SAVE / INIT
    undoBtn.setBounds(mid.removeFromLeft(32).reduced(0, 4));
    redoBtn.setBounds(mid.removeFromLeft(32).reduced(0, 4));
    mid.removeFromLeft(8);
    prev.setBounds(mid.removeFromLeft(36));
    varyBtn.setBounds(mid.removeFromRight(64));
    mid.removeFromRight(6);
    next.setBounds(mid.removeFromRight(36));
    nameBtn.setBounds(mid.reduced(6, 0));
    auto right = r.removeFromRight(204).reduced(10, 0);
    initBtn.setBounds(right.removeFromRight(66));
    right.removeFromRight(6);
    saveBtn.setBounds(right.removeFromRight(66));
    right.removeFromRight(6);
    helpBtn.setBounds(right.removeFromRight(40));
}

void PresetBar::setHelp(bool on)
{
    helpBtn.setToggleState(on, dontSendNotification);
    if (on && tips == nullptr) tips = std::make_unique<TooltipWindow>(getTopLevelComponent(), 450);
    if (! on) tips.reset();
}

// ============================================================ preset browser
PresetBrowser::PresetBrowser(TailformProcessor& p) : proc(p)
{
    search.setTextToShowWhenEmpty("search presets...", pal::dim);
    search.setFont(pal::font(15.0f));
    search.setColour(TextEditor::backgroundColourId, pal::bg);
    search.setColour(TextEditor::outlineColourId, pal::border);
    search.setColour(TextEditor::textColourId, pal::text);
    search.onTextChange = [this] { refresh(); };
    search.onEscapeKey = [this] { if (onClose) onClose(); };
    search.onReturnKey = [this] { if (!items.empty()) { loadRow(jmax(0, list.getSelectedRow())); if (onClose) onClose(); } };
    addAndMakeVisible(search);
    list.setRowHeight(26);
    list.setColour(ListBox::backgroundColourId, pal::bg);
    list.setColour(ListBox::outlineColourId, pal::border);
    addAndMakeVisible(list);
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    folderBtn.onClick = [] { TailformProcessor::userPresetFolder().startAsProcess(); };
    addAndMakeVisible(closeBtn); addAndMakeVisible(folderBtn);
    categories.add("ALL"); categories.add("FAVOURITES"); categories.add("USER");
    for (auto& fp : proc.factory()) categories.addIfNotAlreadyThere(fp.category);
    for (auto& c : categories) {
        catOwned.push_back(std::make_unique<TextButton>(c));
        auto* b = catOwned.back().get();
        b->setRadioGroupId(55); b->setClickingTogglesState(true);
        b->onClick = [this, b, c] { if (b->getToggleState()) { category = c; refresh(); } };
        catButtons.push_back(b); addAndMakeVisible(*b);
    }
    catButtons[0]->setToggleState(true, dontSendNotification);
    loadFavourites();
    refresh();
}

File PresetBrowser::favouritesFile() { return TailformProcessor::userPresetFolder().getParentDirectory().getChildFile("favourites.txt"); }
void PresetBrowser::loadFavourites() { favourites.clear(); favouritesFile().readLines(favourites); favourites.removeEmptyStrings(); }
void PresetBrowser::saveFavourites() { favouritesFile().replaceWithText(favourites.joinIntoString("\n")); }

void PresetBrowser::refresh()
{
    items.clear();
    const auto q = search.getText().trim().toLowerCase();
    auto want = [&](const Item& it) {
        if (category == "FAVOURITES" && !favourites.contains(it.key)) return false;
        if (category == "USER" && it.factory >= 0) return false;
        if (category != "ALL" && category != "FAVOURITES" && category != "USER" && it.category != category) return false;
        return q.isEmpty() || it.name.toLowerCase().contains(q) || it.category.toLowerCase().contains(q);
    };
    for (int i = 0; i < (int)proc.factory().size(); ++i) {
        Item it; it.name = proc.factory()[(size_t)i].name; it.category = proc.factory()[(size_t)i].category;
        it.factory = i; it.key = "factory:" + it.name;
        if (want(it)) items.push_back(it);
    }
    auto files = TailformProcessor::userPresetFolder().findChildFiles(File::findFiles, false, "*.tfpreset");
    files.sort();
    for (auto& f : files) {
        Item it; it.name = f.getFileNameWithoutExtension(); it.category = "USER"; it.file = f; it.key = "user:" + it.name;
        if (want(it)) items.push_back(it);
    }
    list.updateContent(); list.repaint();
}

void PresetBrowser::loadRow(int row)
{
    if (row < 0 || row >= (int)items.size()) return;
    const auto& it = items[(size_t)row];
    if (it.factory >= 0) proc.loadFactoryPreset(it.factory); else proc.loadUserPreset(it.file);
    list.repaint();
}

void PresetBrowser::toggleFavourite(int row)
{
    if (row < 0 || row >= (int)items.size()) return;
    const auto key = items[(size_t)row].key;
    if (favourites.contains(key)) favourites.removeString(key); else favourites.add(key);
    saveFavourites();
    if (category == "FAVOURITES") refresh(); else list.repaint();
}

void PresetBrowser::paintListBoxItem(int row, Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= (int)items.size()) return;
    const auto& it = items[(size_t)row];
    const bool current = (it.factory >= 0 && it.factory == proc.factoryIndex) || (it.factory < 0 && proc.factoryIndex < 0 && it.name == proc.presetName);
    if (selected || current) { g.setColour(pal::accent.withAlpha(current ? 0.22f : 0.1f)); g.fillRect(0, 0, w, h); }
    const bool fav = favourites.contains(it.key);
    g.setColour(fav ? pal::accent : pal::track); g.setFont(pal::font(17.0f));
    g.drawText(fav ? juce::String(juce::CharPointer_UTF8("\xe2\x98\x85")) : juce::String(juce::CharPointer_UTF8("\xe2\x98\x86")), 6, 0, 24, h, Justification::centred);
    g.setColour(pal::text); g.setFont(pal::font(14.5f, current));
    g.drawText(it.name, 36, 0, w - 220, h, Justification::centredLeft);
    g.setColour(pal::dim); g.setFont(pal::font(12.5f));
    g.drawText(it.category, w - 190, 0, 180, h, Justification::centredRight);
}

void PresetBrowser::listBoxItemClicked(int row, const MouseEvent& e)
{
    if (e.x < 34) { toggleFavourite(row); return; }
    loadRow(row); // audition: click loads, double-click loads and closes
}

void PresetBrowser::listBoxItemDoubleClicked(int row, const MouseEvent&) { loadRow(row); if (onClose) onClose(); }

bool PresetBrowser::keyPressed(const KeyPress& k)
{
    if (k == KeyPress::escapeKey) { if (onClose) onClose(); return true; }
    return false;
}

void PresetBrowser::paint(Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(pal::panel); g.fillRoundedRectangle(r, 8.0f);
    g.setColour(pal::accent.withAlpha(0.6f)); g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.2f);
    g.setColour(pal::dim); g.setFont(pal::font(12.0f));
    g.drawText(String((int)items.size()) + " presets  -  click to try, double-click to keep, star to favourite",
               getLocalBounds().reduced(14, 8), Justification::bottomLeft);
}

void PresetBrowser::resized()
{
    auto r = getLocalBounds().reduced(12);
    r.removeFromBottom(20);
    auto top = r.removeFromTop(34);
    closeBtn.setBounds(top.removeFromRight(80));
    top.removeFromRight(6);
    folderBtn.setBounds(top.removeFromRight(80));
    top.removeFromRight(10);
    search.setBounds(top);
    r.removeFromTop(8);
    auto cats = r.removeFromLeft(190);
    const int ch = jmin(28, cats.getHeight() / jmax(1, (int)catButtons.size()));
    for (auto* b : catButtons) b->setBounds(cats.removeFromTop(ch).reduced(0, 1));
    r.removeFromLeft(10);
    list.setBounds(r);
}

// ============================================================ macros
MacroUnit::MacroUnit(TailformProcessor& p, int index) : proc(p), idx(index)
{
    auto& s = p.apvts;
    const String base = "macro" + String(index + 1);
    knob = std::make_unique<Knob>(s, base, "Macro " + String(index + 1));
    addAndMakeVisible(*knob);
    knob->addMouseListener(this, true);
    setTooltip("Right-click to link a MIDI controller knob (MIDI learn)");
    startTimerHz(8);
    for (int k = 0; k < tf::MacroSlots; ++k) {
        auto& d = dest[(size_t)k]; auto& a = amount[(size_t)k];
        const String did = base + "Dest" + String(k + 1), aid = base + "Amt" + String(k + 1);
        destAtt.push_back(std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(s, did, d));
        if (auto* p = dynamic_cast<AudioParameterChoice*>(s.getParameter(did))) { d.addItemList(p->choices, 1); d.setSelectedItemIndex(p->getIndex(), dontSendNotification); }
        a.setSliderStyle(Slider::LinearBarVertical);
        a.setSliderStyle(Slider::LinearBar);
        a.setTextBoxStyle(Slider::TextBoxBelow, false, 0, 0);
        a.setColour(Slider::trackColourId, pal::accent.withAlpha(0.55f));
        a.setColour(Slider::textBoxTextColourId, pal::text);
        a.setColour(Slider::textBoxOutlineColourId, pal::border);
        amtAtt.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(s, aid, a));
        a.textFromValueFunction = [](double v) { return (v > 0.0005 ? "+" : "") + String(roundToInt(v * 100.0)) + "%"; };
        a.updateText();
        a.setDoubleClickReturnValue(true, 1.0);
        addAndMakeVisible(d); addAndMakeVisible(a);
    }
}

void MacroUnit::paint(Graphics& g)
{
    g.setColour(pal::border); g.drawVerticalLine(getWidth() - 1, 6.0f, (float)getHeight() - 6.0f);
    const bool learning = proc.learningMacro() == idx; const int cc = proc.macroCCFor(idx);
    if (learning || cc >= 0) { // a small tag under the knob: which controller drives it
        g.setColour(learning ? pal::accent : pal::dim); g.setFont(pal::font(11.0f));
        g.drawText(learning ? "MOVE A KNOB" : "CC " + String(cc), Rectangle<int>(4, getHeight() - 14, 74, 13), Justification::centred);
    }
}

void MacroUnit::timerCallback()
{
    const bool l = proc.learningMacro() == idx; const int cc = proc.macroCCFor(idx);
    if (l != shownLearning || cc != shownCC) { shownLearning = l; shownCC = cc; repaint(); }
}

void MacroUnit::mouseDown(const MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) return;
    PopupMenu m;
    const int cc = proc.macroCCFor(idx);
    m.addSectionHeader("Macro " + String(idx + 1) + (cc >= 0 ? "  (CC " + String(cc) + ")" : ""));
    m.addItem(1, proc.learningMacro() == idx ? "Stop learning" : "MIDI learn: move a controller knob next");
    m.addItem(2, "Forget controller", cc >= 0);
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(this), [this](int r) {
        if (r == 1) proc.learnMacro(proc.learningMacro() == idx ? -1 : idx);
        if (r == 2) proc.forgetMacro(idx);
        repaint();
    });
}

void MacroUnit::resized()
{
    auto r = getLocalBounds().reduced(4, 0);
    knob->setBounds(r.removeFromLeft(74));
    r.removeFromLeft(4); r.removeFromRight(6);
    const int rowH = jmin(30, r.getHeight() / tf::MacroSlots);
    r = r.withSizeKeepingCentre(r.getWidth(), rowH * tf::MacroSlots);
    for (int k = 0; k < tf::MacroSlots; ++k) {
        auto row = r.removeFromTop(rowH).reduced(0, 3);
        amount[(size_t)k].setBounds(row.removeFromRight(52));
        row.removeFromRight(4);
        dest[(size_t)k].setBounds(row);
    }
}

// ============================================================ flow strip
FlowStrip::FlowStrip(TailformProcessor& p) : proc(p) {}

tf::ChainOrder FlowStrip::order() const
{
    return tf::decodeChain((int)std::lround(proc.apvts.getRawParameterValue("chainOrder")->load()));
}

// fixed chips (SUB, SPLIT, EQ) plus the nine movable blocks, laid out left to right
std::vector<FlowStrip::Item> FlowStrip::layoutItems() const
{
    std::vector<Item> v;
    const float h = (float)getHeight() - 6.0f, y = 3.0f;
    float x = 4.0f;
    auto add = [&](int id, float w) { v.push_back({ id, { x, y, w, h } }); x += w + 6.0f; };
    add(-1, 58); add(-2, 66);
    x += 16.0f; // room for the arrow into the chain
    const auto o = order();
    const float fixedRight = 70.0f + 10.0f;
    const float avail = (float)getWidth() - x - fixedRight - 16.0f;
    const float envW = 52.0f, w = (avail - envW - 6.0f * (tf::NumBlocks - 1)) / (float)(tf::NumBlocks - 1);
    for (auto b : o) add(b, b == tf::BlkEnv ? envW : w);
    x += 10.0f;
    add(-3, 62);
    return v;
}

int FlowStrip::hitItem(Point<float> pt, bool& onDot) const
{
    onDot = false;
    for (auto& it : layoutItems())
        if (it.r.contains(pt)) {
            onDot = it.id >= 0 && it.id != tf::BlkEnv && pt.x < it.r.getX() + 20.0f;
            return it.id;
        }
    return -99;
}

int FlowStrip::insertPosFor(float x) const
{
    int pos = 0;
    for (auto& it : layoutItems()) {
        if (it.id < 0) continue;
        if (x > it.r.getCentreX()) ++pos;
    }
    return pos;
}

void FlowStrip::tick()
{
    bool changed = false;
    for (int b = 0; b < tf::NumBlocks; ++b) {
        const float lvl = proc.engine().uiBlockLevel[(size_t)b].load(std::memory_order_relaxed);
        const float target = jlimit(0.0f, 1.0f, std::sqrt(lvl) * 1.2f);
        const float nv = glow[(size_t)b] + (target - glow[(size_t)b]) * 0.35f;
        if (std::abs(nv - glow[(size_t)b]) > 0.004f) { glow[(size_t)b] = nv; changed = true; }
    }
    if (changed) repaint();
}

void FlowStrip::paint(Graphics& g)
{
    const auto items = layoutItems();
    auto on = [&](int b) { const auto id = blockOnId(b); return id.isEmpty() || proc.apvts.getRawParameterValue(id)->load() > 0.5f; };
    g.setFont(pal::font(12.5f, true));
    // connecting line
    g.setColour(pal::border.brighter(0.2f));
    g.fillRect(4.0f, (float)getHeight() * 0.5f - 1.0f, (float)getWidth() - 8.0f, 2.0f);
    for (auto& it : items) {
        if (dragging && it.id == pressed) continue; // drawn under the mouse instead
        auto r = it.r;
        if (it.id < 0) { // fixed chips
            g.setColour(pal::bg); g.fillRoundedRectangle(r, 5.0f);
            g.setColour(pal::border); g.drawRoundedRectangle(r, 5.0f, 1.0f);
            g.setColour(hover == it.id ? pal::text : pal::dim);
            g.drawText(it.id == -1 ? "SUB" : it.id == -2 ? "SPLIT" : "EQ", r, Justification::centred);
            continue;
        }
        if (it.id == tf::BlkEnv) { // the note envelope: a diamond-ish marker, movable
            Path d; const auto c = r.getCentre(); const float hw = r.getWidth() * 0.5f, hh = r.getHeight() * 0.5f;
            d.startNewSubPath(c.x - hw, c.y); d.lineTo(c.x - hw + 8, c.y - hh); d.lineTo(c.x + hw - 8, c.y - hh);
            d.lineTo(c.x + hw, c.y); d.lineTo(c.x + hw - 8, c.y + hh); d.lineTo(c.x - hw + 8, c.y + hh); d.closeSubPath();
            g.setColour(pal::panelHi); g.fillPath(d);
            g.setColour(hover == it.id ? pal::accent : pal::lane(0).withAlpha(0.8f)); g.strokePath(d, PathStrokeType(1.2f));
            g.setColour(pal::text); g.drawText("ENV", r, Justification::centred);
            continue;
        }
        const bool isOn = on(it.id);
        const float gl = isOn ? glow[(size_t)it.id] : 0.0f;
        g.setColour(pal::panelHi.interpolatedWith(pal::accent, 0.28f * gl)); g.fillRoundedRectangle(r, 5.0f);
        g.setColour(hover == it.id ? pal::accent : pal::border.interpolatedWith(pal::accent, 0.6f * gl));
        g.drawRoundedRectangle(r, 5.0f, 1.0f);
        const auto dot = Rectangle<float>(r.getX() + 7.0f, r.getCentreY() - 4.5f, 9.0f, 9.0f);
        g.setColour(isOn ? pal::accent : pal::track); g.fillEllipse(dot);
        g.setColour(isOn ? pal::text : pal::dim.withAlpha(0.6f));
        g.drawText(tf::blockName(it.id), r.withTrimmedLeft(18.0f), Justification::centred);
    }
    if (dragging && pressed >= 0) {
        // insertion marker + the block following the mouse
        float mx = -1;
        int pos = 0;
        for (auto& it : items) {
            if (it.id < 0 || it.id == pressed) continue;
            if (pos == dropPos) { mx = it.r.getX() - 3.0f; break; }
            ++pos;
        }
        if (mx < 0) for (auto& it : items) if (it.id >= 0 && it.id != pressed) mx = it.r.getRight() + 3.0f;
        g.setColour(pal::accent); g.fillRect(mx - 1.5f, 1.0f, 3.0f, (float)getHeight() - 2.0f);
        for (auto& it : items)
            if (it.id == pressed) {
                auto r = it.r.withCentre({ dragX, it.r.getCentreY() });
                g.setColour(pal::accent.withAlpha(0.35f)); g.fillRoundedRectangle(r, 5.0f);
                g.setColour(pal::accent); g.drawRoundedRectangle(r, 5.0f, 1.5f);
                g.setColour(pal::text); g.drawText(tf::blockName(it.id), r, Justification::centred);
            }
    }
}

void FlowStrip::mouseMove(const MouseEvent& e)
{
    bool dot; const int h = hitItem(e.position, dot);
    if (h != hover) { hover = h; repaint(); }
    setMouseCursor(h >= 0 && !dot ? MouseCursor::DraggingHandCursor : h != -99 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
}

void FlowStrip::mouseDown(const MouseEvent& e)
{
    pressed = hitItem(e.position, pressOnDot);
    dragging = false;
}

void FlowStrip::mouseDrag(const MouseEvent& e)
{
    if (pressed < 0 || pressOnDot) return;
    if (!dragging && e.getDistanceFromDragStart() < 6) return; // ordinary clicks never move anything
    dragging = true;
    dragX = e.position.x;
    // position among the other blocks
    int pos = 0;
    for (auto& it : layoutItems()) if (it.id >= 0 && it.id != pressed && e.position.x > it.r.getCentreX()) ++pos;
    dropPos = pos;
    repaint();
}

void FlowStrip::mouseUp(const MouseEvent& e)
{
    if (dragging && pressed >= 0) {
        const auto o = tf::moveBlock(order(), pressed, dropPos);
        if (auto* prm = proc.apvts.getParameter("chainOrder")) {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost(prm->convertTo0to1((float)tf::encodeChain(o)));
            prm->endChangeGesture();
        }
    } else if (pressed != -99 && e.getDistanceFromDragStart() < 6) {
        if (pressOnDot) {
            if (auto* prm = proc.apvts.getParameter(blockOnId(pressed))) {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost(prm->getValue() > 0.5f ? 0.0f : 1.0f);
                prm->endChangeGesture();
            }
        } else if (onJump) onJump(pressed);
    }
    dragging = false; pressed = -99; dropPos = -1;
    repaint();
}

// ============================================================ editor
Knob& TailformEditor::knob(const String& id, const String& label, bool bipolar)
{
    knobs.push_back(std::make_unique<Knob>(proc.apvts, id, label, bipolar));
    return *knobs.back();
}

TailformEditor::TailformEditor(TailformProcessor& p)
    : AudioProcessorEditor(&p), proc(p), presetBar(p), flowStrip(p), laneEditor(p), browser(p), waveView(p), sceneStrip(p, p.apvts)
{
    const float savedScale = jlimit(0.6f, 1.6f, proc.editorScale.load()); // read before setResizable() can resize us
    content.setLookAndFeel(&look);
    addAndMakeVisible(content);
    content.addAndMakeVisible(presetBar);
    content.addAndMakeVisible(flowStrip);
    content.addAndMakeVisible(laneEditor);
    content.addAndMakeVisible(waveView);
    content.addAndMakeVisible(sceneStrip);
    content.addChildComponent(browser);
    presetBar.onBrowse = [this] {
        if (browser.isVisible()) { browser.setVisible(false); return; }
        browser.refresh(); browser.setVisible(true); browser.toFront(true);
    };
    browser.onClose = [this] { browser.setVisible(false); };

    const int K = 66;
    auto mkPanel = [&](const String& t, int page, int row) { panels.push_back(std::make_unique<Panel>(t)); pageRows[(size_t)page][(size_t)row].push_back(panels.back().get()); content.addAndMakeVisible(*panels.back()); return panels.back().get(); };
    auto choice = [&](const String& id, const String& l) -> ChoiceBox& { choices.push_back(std::make_unique<ChoiceBox>(proc.apvts, id, l)); return *choices.back(); };
    auto toggle = [&](const String& id, const String& l) -> Toggle& { toggles.push_back(std::make_unique<Toggle>(proc.apvts, id, l)); return *toggles.back(); };

    auto* pitch = mkPanel("PITCH + MOTION", PageMain, 0);
    pitch->add(knob(ids::punch, "Punch"), K);
    pitch->add(knob(ids::punchTime, "Punch Time"), K);
    pitch->add(knob("punchShape", "Snap"), K);
    pitch->add(knob(ids::glide, "Glide"), K);
    pitch->add(knob(ids::driftAmount, "Drift Amt"), K);
    pitch->add(knob(ids::motionSpeed, "Speed"), K);
    pitch->add(knob("movement", "Movement"), K);
    pitch->addColumn({ &toggle(ids::legato, "LEGATO"), &toggle(ids::punchOnLegato, "PUNCH ON SLIDE") }, 120);

    auto* sub = mkPanel("SUB", PageMain, 0);
    sub->add(knob(ids::subLevel, "Level"), K);
    sub->add(knob(ids::subDrive, "Drive"), K);
    sub->add(choice(ids::subOct, "Octave"), 80);

    auto* tone = mkPanel("BODY", PageMain, 0);
    tone->add(knob(ids::toneLevel, "Level"), K);
    tone->add(knob(ids::morphOffset, "Morph Off", true), K);
    tone->add(knob(ids::toneLowCut, "Low Cut"), K);
    tone->add(knob(ids::unison, "Unison"), K);
    tone->add(knob(ids::detune, "Detune"), K);
    tone->add(knob(ids::width, "Width"), K);

    auto* grit = mkPanel("GRIT", PageMain, 1);
    grit->add(choice("gritType", "Type"), 112);
    grit->add(knob(ids::driveAmount, "Grit Amt"), K);
    grit->add(knob(ids::bite, "Bite"), K);
    grit->add(knob(ids::biteTime, "Bite Time"), K);
    grit->add(knob("gritTone", "Tone"), K);
    grit->add(knob("gritMix", "Mix"), K);
    grit->add(knob(ids::splitHz, "Split"), K);

    auto* filt = mkPanel("MOTION FILTER", PageMain, 1);
    filt->add(choice(ids::filterMode, "Mode"), 104);
    filt->add(knob(ids::filterOffset, "Offset", true), K);
    filt->add(knob(ids::filterQ, "Q"), K);
    filt->add(knob(ids::filterGain, "Gain"), K);
    filt->add(knob(ids::combFb, "Comb FB", true), K);
    filt->add(knob("keyTrack", "Track"), K);

    auto* amp = mkPanel("AMP", PageMain, 1);
    amp->add(knob(ids::attack, "Attack"), K);
    amp->add(knob(ids::decay, "Decay"), K);
    amp->add(knob(ids::sustain, "Sustain"), K);
    amp->add(knob(ids::release, "Release"), K);
    amp->add(knob(ids::click, "Click"), K);
    amp->add(knob(ids::velSens, "Velocity"), K);

    // ---- TEXTURE page
    sampleSlot = std::make_unique<SampleSlot>(proc);
    generatePanel = std::make_unique<GeneratePanel>(proc);
    auto* tsrc = mkPanel("TEXTURE SOURCE", PageTexture, 0);
    tsrc->add(choice(ids::texSource, "Source"), 104);
    tsrc->add(choice(ids::texTable, "Table"), 120);
    tsrc->add(*sampleSlot, 124);
    tsrc->add(knob(ids::texLevel, "Level"), K);
    auto* tpitch = mkPanel("PITCH", PageTexture, 0);
    tpitch->add(choice(ids::texPitch, "Pitch"), 110);
    tpitch->add(knob(ids::texSemi, "Semi", true), K);
    tpitch->add(knob(ids::texRoot, "Root"), K);
    auto* tgrain = mkPanel("GRAINS / POSITION", PageTexture, 0);
    tgrain->add(knob(ids::texGrainSize, "Size"), K);
    tgrain->add(knob(ids::texGrainDensity, "Density"), K);
    tgrain->add(knob(ids::texGrainJitter, "Jitter"), K);
    tgrain->add(knob(ids::texMorph, "Position", true), K);
    auto* tshape = mkPanel("SHAPE", PageTexture, 0);
    tshape->add(choice(ids::texEnv, "Envelope"), 96);
    tshape->add(knob(ids::texDecay, "Hit Decay"), K);
    tshape->add(knob(ids::texWidth, "Width"), K);
    tshape->add(knob(ids::texFxSend, "FX Send"), K);

    auto* tinh = mkPanel("INHARMONIC", PageTexture, 1);
    tinh->add(knob(ids::texShift, "Shift", true), K);
    tinh->add(knob(ids::texRing, "Ring"), K);
    tinh->add(knob(ids::texRingRatio, "Ratio"), K);
    auto* treso = mkPanel("RESONATORS", PageTexture, 1);
    treso->add(choice(ids::texReso, "Tuning"), 104);
    treso->add(knob(ids::texResoMix, "Mix"), K);
    treso->add(knob(ids::texResoDecay, "Ring Time"), K);
    auto* tdest = mkPanel("DESTROY", PageTexture, 1);
    tdest->add(knob(ids::texFold, "Fold"), K);
    tdest->add(knob(ids::texCrush, "Crush"), K);
    auto* tchop = mkPanel("CHOP (SOFT)", PageTexture, 1);
    tchop->add(knob(ids::texChop, "Depth"), K);
    tchop->add(choice(ids::texChopRate, "Rate"), 80);
    tchop->add(knob(ids::texChopSmooth, "Smooth"), K);
    auto* tgen = mkPanel("GENERATE", PageTexture, 1);
    tgen->add(*generatePanel, 236);

    // ---- FX page
    // ---- LAYERS page
    hitSlot = std::make_unique<SampleSlot>(proc, SampleSlot::TransientSample);
    auto* lnoise = mkPanel("NOISE (IN THE BODY)", PageLayers, 1);
    lnoise->add(choice("noiseColor", "Colour"), 104);
    lnoise->add(knob("noiseLevel", "Level"), K);
    lnoise->add(knob("noiseMorph", "Follow"), K);
    lnoise->add(knob("noiseBurst", "Burst"), K);
    lnoise->add(knob("noiseBurstTime", "Burst Time"), K);
    lnoise->add(knob("noiseLowCut", "Low Cut"), K);
    lnoise->add(knob("noiseHighCut", "High Cut"), K);
    auto* ltr = mkPanel("TRANSIENT", PageLayers, 1);
    ltr->addColumn({ &toggle("transOn", "ON"), &toggle("transRoute", "THROUGH FX") }, 110);
    ltr->add(choice("transType", "Hit"), 112);
    ltr->add(*hitSlot, 104);
    ltr->add(knob("transLevel", "Level"), K);
    ltr->add(knob("transPitch", "Pitch", true), K);
    ltr->add(knob("transLength", "Length"), K);

    auto* lwarp = mkPanel("WARP (RESHAPES ANY TABLE)", PageLayers, 1);
    lwarp->add(choice("warpAMode", "Osc A"), 96);
    lwarp->add(knob("warpA", "Amount A"), K);
    lwarp->add(choice("warpBMode", "Osc B"), 96);
    lwarp->add(knob("warpB", "Amount B"), K);
    auto* losc = mkPanel("OSCILLATOR B", PageLayers, 0);
    losc->addColumn({ &toggle("oscBOn", "ON"), &toggle("oscBFollow", "FOLLOW MORPH") }, 120);
    losc->add(choice("oscBTable", "Wavetable"), 124);
    losc->add(knob("oscBLevel", "Level"), K);
    losc->add(knob("oscBMorph", "Morph"), K);
    losc->add(knob("oscBSemi", "Semi", true), K);
    losc->add(knob("oscBFine", "Fine", true), K);
    losc->add(knob("oscBUnison", "Unison"), K);
    losc->add(knob("oscBDetune", "Detune"), K);
    losc->add(choice("oscBMode", "With A"), 120);
    losc->add(knob("oscBMod", "Mod Depth"), K);

    // ---- PLAY page
    auto* pacid = mkPanel("QUICK FILTER + ACCENT", PagePlay, 0);
    pacid->add(choice("filterSource", "Filter From"), 96);
    pacid->add(knob("qeCutoff", "Cutoff"), K);
    pacid->add(knob("qeEnvMod", "Env Mod"), K);
    pacid->add(knob("qeDecay", "Decay"), K);
    pacid->add(knob("acidPing", "Ping"), K);
    pacid->add(knob("accent", "Accent"), K);
    pacid->add(knob("accentVel", "Accent At"), K);
    auto* pmac = mkPanel("MACROS  (each moves up to three things; the bar sets how far and which way)", PagePlay, 1);
    for (int i = 0; i < tf::NumMacros; ++i) {
        macroUnits.push_back(std::make_unique<MacroUnit>(proc, i));
        pmac->add(*macroUnits.back(), 280);
    }
    auto* pbend = mkPanel("PITCH BEND + MOD WHEEL", PagePlay, 0);
    pbend->add(knob("bendRange", "Bend Range"), K);
    pbend->add(choice("wheelDest", "Wheel"), 110);
    auto* pmot = mkPanel("SCENE MOTION (EACH SCENE ITS OWN)", PagePlay, 0);
    pmot->add(choice("motionRate", "Rate"), 80);
    pmot->add(knob("motionChop", "Chop"), K);
    pmot->add(knob("motionWobble", "Wobble"), K);

    // ---- DRIVE page
    auto* fg2 = mkPanel("GRIT 2", PageDrive, 0);
    fg2->add(choice("grit2Type", "Type"), 112);
    fg2->add(knob("grit2Drive", "Drive"), K);
    fg2->add(knob("grit2Tone", "Tone"), K);
    fg2->add(knob("grit2Mix", "Mix"), K);
    cabSlot = std::make_unique<SampleSlot>(proc, SampleSlot::CabinetIR);
    auto* fgb = mkPanel("GRIT BANDS", PageDrive, 1);
    fgb->addColumn({ &toggle("gritBands", "SPLIT ON") }, 76);
    fgb->add(knob("gritXover", "Split"), K);
    fgb->add(knob("gritMidDrive", "Mids"), K);
    fgb->add(knob("gritHighDrive", "Highs"), K);
    fgb->add(knob("gritHighMix", "Hi Mix"), K);
    auto* famp = mkPanel("AMP + CABINET", PageDrive, 1);
    famp->add(choice("ampType", "Amp"), 120);
    famp->add(knob("ampGain", "Gain"), K);
    famp->add(knob("ampBass", "Bass", true), K);
    famp->add(knob("ampMid", "Mid", true), K);
    famp->add(knob("ampTreble", "Treble", true), K);
    famp->add(knob("ampSag", "Sag"), K);
    famp->add(choice("cabType", "Cabinet"), 120);
    famp->add(*cabSlot, 110);
    famp->add(knob("cabMix", "Cab Mix"), K);
    auto* fgate = mkPanel("GATE", PageDrive, 0);
    fgate->add(knob("gateThresh", "Threshold"), K);
    fgate->add(knob("gateRelease", "Release"), K);
    auto* fq = mkPanel("QUALITY", PageDrive, 0);
    fq->add(choice("quality", "Grit"), 112);
    auto* fan = mkPanel("ANALOG", PageDrive, 0);
    fan->add(knob(ids::analogDrift, "Drift"), K);
    fan->add(choice(ids::analogSat, "Saturation"), 110);
    fan->add(knob(ids::analogAmount, "Amount"), K);
    auto* fph = mkPanel("PHASER", PageFx, 0);
    fph->add(choice(ids::phaserMode, "Mode"), 104);
    fph->add(choice(ids::phaserStages, "Stages"), 66);
    fph->add(knob(ids::phaserRate, "Rate"), K);
    fph->add(choice(ids::phaserSync, "Sync"), 80);
    fph->add(knob(ids::phaserCenter, "Centre"), K);
    fph->add(knob(ids::phaserDepth, "Depth"), K);
    fph->add(knob(ids::phaserFeedback, "Feedback", true), K);
    fph->add(knob(ids::phaserMix, "Mix"), K);
    auto* fch = mkPanel("CHORUS", PageFx, 0);
    fch->add(knob(ids::chorusMix, "Mix"), K);
    fch->add(knob(ids::chorusRate, "Rate"), K);
    fch->add(knob(ids::chorusDepth, "Depth"), K);
    auto* fdl = mkPanel("DELAY", PageFx, 1);
    fdl->add(knob("delayMix", "Mix"), K);
    fdl->addColumn({ &toggle("delaySync", "TEMPO SYNC"), &toggle("delayPingPong", "PING-PONG") }, 110);
    fdl->add(choice("delayDiv", "Synced"), 80);
    fdl->add(knob("delayTime", "Free"), K);
    fdl->add(knob("delayFeedback", "Feedback"), K);
    fdl->add(knob("delayLowCut", "Low Cut"), K);
    fdl->add(knob("delayHighCut", "High Cut"), K);
    fdl->add(knob("delayDuck", "Duck"), K);
    auto* fsp = mkPanel("SPACE (SUB STAYS DRY)", PageFx, 1);
    fsp->add(knob(ids::spaceMix, "Mix"), K);
    fsp->add(knob(ids::spaceSize, "Size"), K);
    fsp->add(knob(ids::spaceDecay, "Decay"), K);
    fsp->add(knob(ids::spaceDamp, "Damping"), K);
    fsp->add(knob(ids::spacePreDelay, "Pre-delay"), K);
    fsp->add(knob(ids::spaceDuck, "Duck"), K);
    auto* feq = mkPanel("EQ (EVERYTHING)", PageDrive, 1);
    feq->add(knob(ids::eqLowGain, "Low", true), K);
    feq->add(knob(ids::eqLowFreq, "Low Hz"), K);
    feq->add(knob(ids::eqMidGain, "Mid", true), K);
    feq->add(knob(ids::eqMidFreq, "Mid Hz"), K);
    feq->add(knob(ids::eqMidQ, "Mid Q"), K);
    feq->add(knob(ids::eqHighGain, "High", true), K);
    feq->add(knob(ids::eqHighFreq, "High Hz"), K);
    feq->add(knob(ids::eqHighCut, "High Cut"), K);
    auto* fsh = mkPanel("STEREO HARMONICS (OF THE BASS)", PageFx, 0);
    fsh->add(choice("shMode", "Where"), 92);
    fsh->add(choice("shType", "Type"), 100);
    fsh->add(knob("shAmount", "Amount"), K);
    fsh->add(knob("shFreq", "From <"), K);
    fsh->add(knob("shMidSide", "Mid/Side"), K);
    fsh->add(knob("shTone", "Dampen"), K);
    fsh->add(knob("shCompress", "Compress"), K);
    fsh->add(knob("shLevel", "Level", true), K);
    auto* fwt = mkPanel("WEIGHT", PageFx, 1);
    fwt->add(choice("weightMode", "Mode"), 92);
    fwt->add(knob("weightAmount", "Amount"), K);
    fwt->add(choice("weightRate", "Pump"), 84);
    auto* out = mkPanel("MASTER", PageFx, 1);
    out->add(knob(ids::glue, "Glue"), K);
    out->add(knob(ids::monoBelow, "Mono <"), K);
    out->add(knob(ids::outGain, "Output"), K);

    blockPanels = { { tf::BlkGritA, grit }, { -2, grit }, { tf::BlkFilter, filt }, { tf::BlkEnv, amp }, { -1, sub },
                    { tf::BlkGritB, fg2 }, { tf::BlkAmp, famp }, { tf::BlkDelay, fdl }, { tf::BlkPhaser, fph }, { tf::BlkChorus, fch }, { tf::BlkSpace, fsp }, { -3, feq } };
    flowStrip.onJump = [this](int b) { jumpTo(b); };

    // page tabs
    const char* pageNames[] = { "MAIN", "OSC B", "TEXTURE", "DRIVE", "FX", "PLAY" };
    int tabX = 176;
    for (int i = 0; i < NumPages; ++i) {
        pageBtn[i].setButtonText(pageNames[i]);
        pageBtn[i].setRadioGroupId(88);
        pageBtn[i].setClickingTogglesState(true);
        pageBtn[i].onClick = [this, i] { if (pageBtn[i].getToggleState()) showPage(i); };
        const bool used = !pageRows[(size_t)i][0].empty() || !pageRows[(size_t)i][1].empty();
        content.addChildComponent(pageBtn[i]);
        pageBtn[i].setVisible(used); // a page appears once it has something on it
        if (used) { pageBtn[i].setBounds(tabX, 12, 70, 34); tabX += 74; }
    }

    // layout in design coordinates (the whole content is scaled as a unit)
    content.setBounds(0, 0, W, H);
    presetBar.setBounds(0, 0, W, 58);
    flowStrip.setBounds(14, 58, W - 28, 32);
    laneEditor.setBounds(14, 96, 800, 328);
    waveView.setBounds(824, 96, W - 838, 328);
    sceneStrip.setBounds(14, 432, W - 28, 82);
    browser.setBounds(14, 96, W - 28, 418);
    auto layoutRow = [&](std::vector<Panel*>& row, int y, int h) {
        if (row.empty()) return;
        int pref = 0; for (auto* pn : row) pref += pn->preferredWidth();
        const int gap = 10, avail = W - 28 - gap * ((int)row.size() - 1);
        const float fit = (float)avail / (float)pref, scale = std::min(fit, 1.3f); // sparse rows don't stretch forever
        int x = 14;
        for (size_t i = 0; i < row.size(); ++i) {
            const int w = i + 1 == row.size() && fit <= 1.3f ? W - 14 - x : (int)std::round(row[i]->preferredWidth() * scale);
            row[i]->setBounds(x, y, w, h); x += w + gap;
        }
    };
    for (auto& pg : pageRows) { layoutRow(pg[0], 522, 182); layoutRow(pg[1], 712, 182); }
    pageBtn[0].setToggleState(true, dontSendNotification);
    showPage(0);

    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double)W / H);
    setResizeLimits(W * 6 / 10, H * 6 / 10, W * 16 / 10, H * 16 / 10);
    setSize(roundToInt(W * savedScale), roundToInt(H * savedScale));
    sizeReady = true;
    activitySpy.onDown = [this] {
        proc.noteUserActivity();
        if (!hasKeyboardFocus(true) && isShowing()) grabKeyboardFocus(); // so Ctrl+Z reaches us
    };
    content.addMouseListener(&activitySpy, true);
    seenPresetLoads = proc.presetLoads.load();
    setWantsKeyboardFocus(true);
    presetBar.setHelp(TailformSettings::helpTips()); // hover tips, on until the ? button turns them off
    startTimerHz(30);
}

bool TailformEditor::keyPressed(const KeyPress& k)
{
    const auto mods = k.getModifiers();
    if (!mods.isCommandDown()) return false;
    const int c = k.getKeyCode();
    if ((c == 'Z' || c == 'z') && mods.isShiftDown()) { proc.redo(); return true; }
    if (c == 'Z' || c == 'z') { proc.undo(); return true; }
    if (c == 'Y' || c == 'y') { proc.redo(); return true; }
    return false;
}

void TailformEditor::jumpTo(int block)
{
    auto it = blockPanels.find(block);
    if (it == blockPanels.end()) return;
    auto* pn = it->second;
    int page = 0;
    for (int i = 0; i < NumPages; ++i)
        for (auto& row : pageRows[(size_t)i]) if (std::find(row.begin(), row.end(), pn) != row.end()) page = i;
    if (page != currentPage) { pageBtn[page].setToggleState(true, sendNotificationSync); showPage(page); }
    pn->flash();
}

void TailformEditor::showPage(int page)
{
    currentPage = page;
    for (int i = 0; i < NumPages; ++i)
        for (auto& row : pageRows[(size_t)i]) for (auto* pn : row) pn->setVisible(page == i);
}

TailformEditor::~TailformEditor()
{
    stopTimer();
    content.removeMouseListener(&activitySpy);
    content.setLookAndFeel(nullptr);
}

void TailformEditor::paint(Graphics& g) { g.fillAll(pal::bg); }

void TailformEditor::resized()
{
    const float scale = (float)getWidth() / (float)W;
    content.setTransform(AffineTransform::scale(scale));
    if (sizeReady) proc.editorScale = scale;
}

void TailformEditor::timerCallback()
{
    const int v = proc.stateVersion.load();
    if (v != seenVersion) { seenVersion = v; laneEditor.syncFromProcessor(); presetBar.refresh(); }
    if (const int pl = proc.presetLoads.load(); pl != seenPresetLoads) { // a new preset: back to MAIN so it's clear what you're hearing
        seenPresetLoads = pl;
        if (TailformSettings::presetToMain() && currentPage != PageMain) { pageBtn[PageMain].setToggleState(true, dontSendNotification); showPage(PageMain); }
    }
    laneEditor.tick();
    presetBar.tick();
    flowStrip.tick();
    for (auto& pn : panels) pn->tickFlash();
    waveView.tick();
    sceneStrip.tick();
}

AudioProcessorEditor* TailformProcessor::createEditor() { return new TailformEditor(*this); }
