#include "PluginEditor.h"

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
    slider.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour(Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    if (auto* p = s.getParameter(id)) {
        slider.setDoubleClickReturnValue(true, p->convertFrom0to1(p->getDefaultValue()));
        const auto unit = p->getLabel();
        const bool isInt = dynamic_cast<AudioParameterInt*>(p) != nullptr;
        slider.textFromValueFunction = [unit, isInt, bipolar](double v) {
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
    addAndMakeVisible(button);
}

void Panel::paint(Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(pal::panel); g.fillRoundedRectangle(r, 8.0f);
    g.setColour(pal::border); g.drawRoundedRectangle(r, 8.0f, 1.0f);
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

    clearBtn.onClick = [this] {
        auto& l = lane();
        const float v = l.pts.empty() ? laneInfo(cur).def : l.pts.front().v;
        l.pts = { { 0.0f, v } }; l.loop = false; l.loopStart = 0;
        updateLoopButton(); commit();
    };
    addAndMakeVisible(clearBtn);

    viewBox.addItemList({ "1 s", "2 s", "4 s", "8 s" }, 1);
    viewBox.setSelectedId(3, dontSendNotification);
    viewBox.onChange = [this] { const float lens[] = { 1, 2, 4, 8 }; viewLen = lens[jlimit(0, 3, viewBox.getSelectedItemIndex())]; repaint(); };
    addAndMakeVisible(viewBox);

    hint.setText("double-click: add / remove point    drag diamond: bend    right-click point: loop start", dontSendNotification);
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
void LaneEditor::updateLoopButton() { loopBtn.setToggleState(lane().loop, dontSendNotification); }
void LaneEditor::commit() { proc.setLanes(lanes); repaint(); }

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
    for (int i = 0; i < tf::NumLanes; ++i) tabs[i].setBounds(top.removeFromLeft(118).reduced(2, 0));
    top.removeFromLeft(10);
    loopBtn.setBounds(top.removeFromLeft(70).reduced(2, 1));
    clearBtn.setBounds(top.removeFromLeft(64).reduced(4, 0));
    viewBox.setBounds(top.removeFromRight(76));
    auto bottom = r.removeFromBottom(22);
    hint.setBounds(bottom.reduced(10, 0));
    graph = r.toFloat().reduced(10, 6).withTrimmedLeft(42).withTrimmedBottom(16);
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
    if (cur == tf::LaneFilter) gridV = { 50, 100, 200, 500, 1000, 2000, 5000 };
    else if (cur == tf::LaneDrift) gridV = { -12, -6, 0, 6, 12 };
    else gridV = { 0, 0.25f, 0.5f, 0.75f, 1.0f };
    for (float v : gridV) {
        const float y = toY(cur, v);
        g.setColour(pal::border.withAlpha(v == 0 && cur == tf::LaneDrift ? 0.9f : 0.5f));
        g.drawHorizontalLine((int)y, graph.getX(), graph.getRight());
        String s = cur == tf::LaneFilter ? (v >= 1000 ? String(v / 1000, 0) + "k" : String((int)v))
                 : cur == tf::LaneDrift ? (v > 0 ? "+" : "") + String((int)v) : String(v, 2);
        g.setColour(pal::dim);
        g.drawText(s, (int)graph.getX() - 44, (int)y - 7, 38, 14, Justification::right);
    }
    // time grid
    const float step = viewLen <= 1 ? 0.125f : viewLen <= 2 ? 0.25f : viewLen <= 4 ? 0.5f : 1.0f;
    for (float t = 0; t <= viewLen + 1e-4f; t += step) {
        const float x = toX(t);
        g.setColour(pal::border.withAlpha(0.45f));
        g.drawVerticalLine((int)x, graph.getY(), graph.getBottom());
        g.setColour(pal::dim);
        g.drawText(String(t, t < 1 && step < 0.25f ? 3 : 2) + "s", (int)x - 24, (int)graph.getBottom() + 2, 48, 14, Justification::centred);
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
        for (int k = 0; k <= N; ++k) {
            const float t = viewLen * (float)k / (float)N;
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
        const float t = viewLen * (float)k / (float)N;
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
    if (lastPlay >= 0 && lastPlay <= viewLen) {
        const float x = toX(lastPlay);
        g.setColour(pal::text.withAlpha(0.55f)); g.drawVerticalLine((int)x, graph.getY(), graph.getBottom());
        g.setColour(pal::text); g.fillEllipse(Rectangle<float>(7, 7).withCentre({ x, toY(cur, l.eval(lastPlay)) }));
    }
    g.restoreState();

    // value readout for hovered / dragged point
    const int show = drag == Drag::Point ? dragIdx : hoverPt;
    if (show >= 0 && show < (int)l.pts.size()) {
        const auto& p = l.pts[(size_t)show];
        String txt = String(p.t, 3) + " s   " + (cur == tf::LaneFilter ? String((int)p.v) : String(p.v, 2)) + (String(in.unit).isNotEmpty() ? " " + String(in.unit) : "");
        g.setColour(pal::text); g.setFont(pal::font(12.5f, true));
        g.drawText(txt, graph.reduced(8, 6).toNearestInt(), Justification::topRight);
    }
}

void LaneEditor::tick()
{
    const float t = proc.engine().uiNoteTime.load();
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
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(this).withMousePosition(), [this, hp](int r) {
            auto& l = lane();
            if (hp >= (int)l.pts.size()) return;
            if (r == 1) { l.loopStart = hp; l.loop = true; updateLoopButton(); }
            if (r == 2) l.pts[(size_t)hp].curve = 0;
            if (r == 3) { l.pts.erase(l.pts.begin() + hp); if (l.loopStart >= hp && l.loopStart > 0) --l.loopStart; }
            if (r > 0) commit();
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
            const float hi = dragIdx + 1 < (int)l.pts.size() ? l.pts[(size_t)dragIdx + 1].t - 0.005f : viewLen;
            p.t = jlimit(lo, jmax(lo, hi), fromX(e.position.x));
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
    const tf::LanePoint np { jlimit(0.001f, viewLen, fromX(e.position.x)), fromY(cur, e.position.y), 0.0f };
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
}

float WaveView::currentMorph() const
{
    if (proc.engine().uiNoteTime.load() >= 0) return proc.engine().uiMorph.load();
    const auto ls = proc.getLanes();
    const float base = ls[tf::LaneMorph].pts.empty() ? 0.3f : ls[tf::LaneMorph].pts.front().v;
    return jlimit(0.0f, 1.0f, base + proc.apvts.getRawParameterValue(ids::morphOffset)->load());
}

void WaveView::tick()
{
    const float m = currentMorph();
    const int t = (int)proc.apvts.getRawParameterValue(ids::table)->load();
    if (std::abs(m - shownMorph) > 0.002f || t != shownTable) { shownMorph = m; shownTable = t; repaint(); }
}

void WaveView::resized()
{
    auto r = getLocalBounds().reduced(12, 0);
    r.removeFromTop(6);
    tableBox.setBounds(r.removeFromTop(30).withTrimmedLeft(110));
    area = r.toFloat().reduced(4, 14);
}

void WaveView::paint(Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(pal::panel); g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(pal::border); g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
    g.setColour(pal::accent); g.setFont(pal::font(13.0f, true));
    g.drawText("WAVETABLE", 14, 12, 100, 18, Justification::left);

    const auto& table = tf::TableBank::get().table(shownTable);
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
    g.drawText("morph " + String(m, 2), getLocalBounds().reduced(14, 8), Justification::bottomRight);
}

// ============================================================ preset bar
PresetBar::PresetBar(TailformProcessor& p) : proc(p)
{
    prev.onClick = [this] { step(-1); };
    next.onClick = [this] { step(1); };
    nameBtn.onClick = [this] { showMenu(); };
    saveBtn.onClick = [this] { saveAs(); };
    initBtn.onClick = [this] { proc.initPreset(); };
    for (auto* b : { &prev, &next, &nameBtn, &saveBtn, &initBtn }) addAndMakeVisible(*b);
    refresh();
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
        [this, files](int r) {
            if (r >= 5000) { if (r - 5000 < files.size()) proc.loadUserPreset(files[r - 5000]); }
            else if (r >= 1000) proc.loadFactoryPreset(r - 1000);
            else if (r == 1) saveAs();
            else if (r == 2) proc.initPreset();
            else if (r == 3) TailformProcessor::userPresetFolder().startAsProcess();
        });
}

void PresetBar::saveAs()
{
    chooser = std::make_unique<FileChooser>("Save Tailform preset",
        TailformProcessor::userPresetFolder().getChildFile(proc.presetName + ".tfpreset"), "*.tfpreset");
    chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
        [this](const FileChooser& fc) {
            auto f = fc.getResult();
            if (f == File()) return;
            proc.saveUserPreset(f.withFileExtension("tfpreset"));
            ++proc.stateVersion;
        });
}

void PresetBar::paint(Graphics& g)
{
    g.setColour(pal::accent); g.setFont(pal::font(26.0f, true));
    g.drawText("TAILFORM", 18, 0, 200, getHeight(), Justification::centredLeft);
    g.setColour(pal::dim); g.setFont(pal::font(12.0f));
    g.drawText("808 motion bass", 160, 2, 140, getHeight(), Justification::centredLeft);
}

void PresetBar::resized()
{
    auto r = getLocalBounds().reduced(0, 10);
    auto mid = r.withSizeKeepingCentre(560, r.getHeight());
    prev.setBounds(mid.removeFromLeft(36));
    next.setBounds(mid.removeFromRight(36));
    nameBtn.setBounds(mid.reduced(6, 0));
    auto right = r.removeFromRight(190).reduced(12, 0);
    initBtn.setBounds(right.removeFromRight(76));
    right.removeFromRight(8);
    saveBtn.setBounds(right.removeFromRight(76));
}

// ============================================================ editor
Knob& TailformEditor::knob(const String& id, const String& label, bool bipolar)
{
    knobs.push_back(std::make_unique<Knob>(proc.apvts, id, label, bipolar));
    return *knobs.back();
}

TailformEditor::TailformEditor(TailformProcessor& p)
    : AudioProcessorEditor(&p), proc(p), presetBar(p), laneEditor(p), waveView(p)
{
    content.setLookAndFeel(&look);
    addAndMakeVisible(content);
    content.addAndMakeVisible(presetBar);
    content.addAndMakeVisible(laneEditor);
    content.addAndMakeVisible(waveView);

    const int K = 66;
    auto mkPanel = [&](const String& t, std::vector<Panel*>& row) { panels.push_back(std::make_unique<Panel>(t)); row.push_back(panels.back().get()); content.addAndMakeVisible(*panels.back()); return panels.back().get(); };
    auto choice = [&](const String& id, const String& l) -> ChoiceBox& { choices.push_back(std::make_unique<ChoiceBox>(proc.apvts, id, l)); return *choices.back(); };
    auto toggle = [&](const String& id, const String& l) -> Toggle& { toggles.push_back(std::make_unique<Toggle>(proc.apvts, id, l)); return *toggles.back(); };

    auto* pitch = mkPanel("PITCH + MOTION", row1);
    pitch->add(knob(ids::punch, "Punch"), K);
    pitch->add(knob(ids::punchTime, "Punch Time"), K);
    pitch->add(knob(ids::glide, "Glide"), K);
    pitch->add(knob(ids::driftAmount, "Drift Amt"), K);
    pitch->add(knob(ids::motionSpeed, "Speed"), K);
    pitch->addColumn({ &toggle(ids::legato, "LEGATO"), &toggle(ids::punchOnLegato, "PUNCH ON SLIDE") }, 120);

    auto* sub = mkPanel("SUB", row1);
    sub->add(knob(ids::subLevel, "Level"), K);
    sub->add(knob(ids::subDrive, "Drive"), K);
    sub->add(choice(ids::subOct, "Octave"), 80);

    auto* tone = mkPanel("TONE LAYER", row1);
    tone->add(knob(ids::toneLevel, "Level"), K);
    tone->add(knob(ids::morphOffset, "Morph Off", true), K);
    tone->add(knob(ids::toneLowCut, "Low Cut"), K);
    tone->add(knob(ids::unison, "Unison"), K);
    tone->add(knob(ids::detune, "Detune"), K);
    tone->add(knob(ids::width, "Width"), K);

    auto* grit = mkPanel("GRIT", row2);
    grit->add(knob(ids::bite, "Bite"), K);
    grit->add(knob(ids::biteTime, "Bite Time"), K);
    grit->add(knob(ids::driveAmount, "Grit Amt"), K);

    auto* filt = mkPanel("MOTION FILTER", row2);
    filt->add(choice(ids::filterMode, "Mode"), 104);
    filt->add(knob(ids::filterOffset, "Offset", true), K);
    filt->add(knob(ids::filterQ, "Q"), K);
    filt->add(knob(ids::filterGain, "Gain"), K);
    filt->add(knob(ids::combFb, "Comb FB", true), K);

    auto* amp = mkPanel("AMP", row2);
    amp->add(knob(ids::attack, "Attack"), K);
    amp->add(knob(ids::decay, "Decay"), K);
    amp->add(knob(ids::sustain, "Sustain"), K);
    amp->add(knob(ids::release, "Release"), K);
    amp->add(knob(ids::click, "Click"), K);

    auto* out = mkPanel("OUTPUT", row2);
    out->add(knob(ids::velSens, "Velocity"), K);
    out->add(knob(ids::glue, "Glue"), K);
    out->add(knob(ids::monoBelow, "Mono <"), K);
    out->add(knob(ids::outGain, "Output"), K);

    // layout in design coordinates (the whole content is scaled as a unit)
    content.setBounds(0, 0, W, H);
    presetBar.setBounds(0, 0, W, 58);
    laneEditor.setBounds(14, 64, 800, 360);
    waveView.setBounds(824, 64, W - 838, 360);
    auto layoutRow = [&](std::vector<Panel*>& row, int y, int h) {
        int pref = 0; for (auto* pn : row) pref += pn->preferredWidth();
        const int gap = 10, avail = W - 28 - gap * ((int)row.size() - 1);
        const float scale = (float)avail / (float)pref;
        int x = 14;
        for (size_t i = 0; i < row.size(); ++i) {
            const int w = i + 1 == row.size() ? W - 14 - x : (int)std::round(row[i]->preferredWidth() * scale);
            row[i]->setBounds(x, y, w, h); x += w + gap;
        }
    };
    layoutRow(row1, 434, 182);
    layoutRow(row2, 624, 182);

    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double)W / H);
    setResizeLimits(W * 6 / 10, H * 6 / 10, W * 16 / 10, H * 16 / 10);
    setSize(W, H);
    startTimerHz(30);
}

TailformEditor::~TailformEditor()
{
    stopTimer();
    content.setLookAndFeel(nullptr);
}

void TailformEditor::paint(Graphics& g) { g.fillAll(pal::bg); }

void TailformEditor::resized()
{
    content.setTransform(AffineTransform::scale((float)getWidth() / (float)W));
}

void TailformEditor::timerCallback()
{
    const int v = proc.stateVersion.load();
    if (v != seenVersion) { seenVersion = v; laneEditor.syncFromProcessor(); presetBar.refresh(); }
    laneEditor.tick();
    waveView.tick();
}

AudioProcessorEditor* TailformProcessor::createEditor() { return new TailformEditor(*this); }
