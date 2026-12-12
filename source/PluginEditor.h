#pragma once
#include "PluginProcessor.h"

namespace pal {
const juce::Colour bg { 0xff0f1013 }, panel { 0xff17191e }, panelHi { 0xff1d2026 }, border { 0xff2a2e36 },
    text { 0xffe9e6e1 }, dim { 0xff8b909a }, accent { 0xffff7a2f }, track { 0xff2b2f37 };
inline juce::Colour lane(int i)
{
    static const juce::Colour c[] = { juce::Colour(0xffffb03a), juce::Colour(0xff3fd5c5), juce::Colour(0xffff5a5a), juce::Colour(0xff9b86ff), juce::Colour(0xff7ad66b), juce::Colour(0xffe9e6e1) };
    return c[i];
}
inline juce::Font font(float h, bool bold = false) { return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain)); }
}

class TFLook : public juce::LookAndFeel_V4
{
public:
    TFLook();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return pal::font(14.0f); }
    juce::Font getPopupMenuFont() override { return pal::font(15.0f); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return pal::font(13.5f, true); }
    juce::Font getLabelFont(juce::Label& l) override { return l.getFont(); }
};

class Knob : public juce::Component
{
public:
    Knob(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& label, bool bipolar = false);
    void resized() override;
    juce::Slider slider;
    juce::Label name;
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class ChoiceBox : public juce::Component
{
public:
    ChoiceBox(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& label);
    void resized() override;
    juce::ComboBox box;
    juce::Label name;
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

class Toggle : public juce::Component
{
public:
    Toggle(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& label);
    void resized() override { button.setBounds(getLocalBounds().reduced(2, 4)); }
    juce::ToggleButton button;
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

// A titled group of controls laid out left-to-right.
class Panel : public juce::Component
{
public:
    explicit Panel(juce::String t) : title(std::move(t)) {}
    void add(juce::Component& c, int width) { items.push_back({ &c, width }); addAndMakeVisible(c); }
    void addColumn(std::vector<juce::Component*> stack, int width) { columns.push_back({ (int)items.size(), stack, width }); for (auto* c : stack) addAndMakeVisible(c); items.push_back({ nullptr, width }); }
    int preferredWidth() const { int w = 24; for (auto& i : items) w += i.second; return w; }
    void paint(juce::Graphics&) override;
    void resized() override;
    void flash() { flashAmt = 1.0f; repaint(); }
    void tickFlash() { if (flashAmt > 0) { flashAmt = std::max(0.0f, flashAmt - 0.06f); repaint(); } }
private:
    struct Column { int slot; std::vector<juce::Component*> stack; int width; };
    float flashAmt = 0;
    juce::String title;
    std::vector<std::pair<juce::Component*, int>> items;
    std::vector<Column> columns;
};

class LaneEditor : public juce::Component
{
public:
    explicit LaneEditor(TailformProcessor& p);
    void syncFromProcessor();
    void tick();
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override { hoverPt = hoverHandle = -1; repaint(); }

private:
    float norm(int laneIdx, float v) const;
    float denorm(int laneIdx, float n) const;
    float viewLen() const { return lane().sync ? viewBeats : viewSecs; }
    float toX(float t) const { return graph.getX() + t / viewLen() * graph.getWidth(); }
    float fromX(float x) const { return (x - graph.getX()) / graph.getWidth() * viewLen(); }
    float snap(float t, const juce::MouseEvent& e) const
    {
        if (!lane().sync || e.mods.isShiftDown()) return t;
        const float step = viewBeats <= 1.0f ? viewBeats / 8.0f : 0.25f; // finer grid in the short views
        return std::round(t / step) * step;
    }
    float toY(int li, float v) const { return graph.getBottom() - norm(li, v) * graph.getHeight(); }
    float fromY(int li, float y) const { return denorm(li, (graph.getBottom() - y) / graph.getHeight()); }
    juce::Point<float> handlePos(int i) const;
    int hitPoint(juce::Point<float> p) const;
    int hitHandle(juce::Point<float> p) const;
    tf::Lane& lane() { return lanes[(size_t)cur]; }
    const tf::Lane& lane() const { return lanes[(size_t)cur]; }
    void refreshViewBox();
    void updateModeButtons();
public:
    void applyShape(int shape);
    void showShapeMenu(); // 1 flat, 2 rise, 3 fall, 4 reverse swell, 5 decay, 6 gate, 7 wobble
private:
    void commit();
    void selectLane(int i);
    void updateLoopButton();

    TailformProcessor& proc;
    LaneSet lanes;
    int cur = tf::LaneMorph;
    float viewSecs = 4.0f, viewBeats = 4.0f;
    juce::TextButton tabs[tf::NumLanes];
    juce::ToggleButton loopBtn { "LOOP" }, syncBtn { "SYNC" }, freeBtn { "FREE" };
    juce::TextButton clearBtn { "FLAT" };
    juce::ComboBox viewBox;
    juce::Label hint;
    juce::Rectangle<float> graph;

    enum class Drag { None, Point, Curve } drag = Drag::None;
    int dragIdx = -1; float dragStartY = 0, dragStartCurve = 0;
    int hoverPt = -1, hoverHandle = -1;
    float lastPlay = -2.0f;
};

class WaveView : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit WaveView(TailformProcessor& p);
    void tick();
    void paint(juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped(const juce::StringArray& files, int, int) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void setView(int v);
private:
    float currentMorph() const;
    void importFile(const juce::File& f);
    void browse();
    void paintWave(juce::Graphics&);
    void paintFilter(juce::Graphics&);
    void paintScope(juce::Graphics&);
    TailformProcessor& proc;
    juce::TextButton importBtn { "IMPORT" }, resampleBtn { "RESAMPLE" };
    juce::TextButton viewBtn[3];
    juce::Rectangle<float> dragArea; bool dragStarted = false;
    int view = 0; // 0 wavetable, 1 filter response, 2 scope + meter
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String status; juce::uint32 statusUntil = 0; bool statusError = false, dragOver = false;
    juce::ComboBox tableBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
    juce::Rectangle<float> area;
    float shownMorph = -1; int shownTable = -1;
};

// Scene buttons A-H (which scene the knobs edit) + how scenes are chosen and morphed
class SceneStrip : public juce::Component
{
public:
    SceneStrip(TailformProcessor& p, juce::AudioProcessorValueTreeState& s);
    void tick();
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    TailformProcessor& proc;
    juce::TextButton sceneBtn[tf::MaxScenes];
    ChoiceBox count, mode;
    Knob macro, glide;
    Toggle match;
    juce::TextButton copyBtn { "COPY" }, pasteBtn { "PASTE" };
    juce::Label hint;
    float shownPos = -1; int shownEdit = -1, shownCount = -1;
};

// drop zone + button for the texture layer's sample
class SampleSlot : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    enum Kind { TextureSample, CabinetIR, TransientSample };
    SampleSlot(TailformProcessor& p, Kind k = TextureSample);
    void paint(juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped(const juce::StringArray& files, int, int) override;
    void load(const juce::File& f);
    void browse();
    juce::String status; bool statusError = false;
private:
    TailformProcessor& proc;
    Kind kind;
    juce::TextButton loadBtn { "LOAD SAMPLE" };
    juce::String currentName() const;
    std::unique_ptr<juce::FileChooser> chooser;
    bool dragOver = false;
};

// Generate / Randomize / Nudge / Undo for the texture layer
class GeneratePanel : public juce::Component
{
public:
    explicit GeneratePanel(TailformProcessor& p);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    TailformProcessor& proc;
    juce::TextButton gen { "GENERATE" }, rnd { "RANDOMIZE" }, nudge { "NUDGE" }, undo { "UNDO" };
    juce::String status;
};

// one macro: its knob plus three target rows (where it goes, how far, either direction)
class MacroUnit : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    MacroUnit(TailformProcessor& p, int index);
    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override; // right-click: MIDI learn / forget
private:
    void timerCallback() override;
    TailformProcessor& proc; int idx; int shownCC = -2; bool shownLearning = false;
    std::unique_ptr<Knob> knob;
    std::array<juce::ComboBox, tf::MacroSlots> dest;
    std::array<juce::Slider, tf::MacroSlots> amount;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> destAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> amtAtt;
};

// The signal-flow strip: click a block to jump to it, drag to reorder, dot = on/off, glow = signal through it
class FlowStrip : public juce::Component
{
public:
    FlowStrip(TailformProcessor& p);
    void tick();
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override { hover = -99; repaint(); }
    std::function<void(int)> onJump; // block id, or -1 sub, -2 split, -3 eq
    juce::Rectangle<float> itemBounds(int id) const { for (auto& it : layoutItems()) if (it.id == id) return it.r; return {}; }
private:
    struct Item { int id; juce::Rectangle<float> r; };
    std::vector<Item> layoutItems() const;
    int hitItem(juce::Point<float> pt, bool& onDot) const;
    int insertPosFor(float x) const;
    tf::ChainOrder order() const;
    TailformProcessor& proc;
    std::array<float, tf::NumBlocks> glow {};
    int pressed = -99, hover = -99, dropPos = -1; bool dragging = false, pressOnDot = false;
    float dragX = 0;
};

// small icon button: curved undo / redo arrow
class UndoArrowButton : public juce::Button
{
public:
    explicit UndoArrowButton(bool redoArrow) : juce::Button(redoArrow ? "Redo" : "Undo"), isRedo(redoArrow) {}
    void paintButton(juce::Graphics&, bool over, bool down) override;
private:
    bool isRedo;
};

// searchable preset browser with favourites and the user folder (opens over the curve editor)
class PresetBrowser : public juce::Component, private juce::ListBoxModel
{
public:
    explicit PresetBrowser(TailformProcessor& p);
    void refresh();                 // rebuild the list (presets, favourites, search)
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& k) override;
    std::function<void()> onClose;
    struct Item { juce::String name, category, key; int factory = -1; juce::File file; };
    const std::vector<Item>& shown() const { return items; }
    void loadRow(int row);
    void toggleFavourite(int row);
private:
    int getNumRows() override { return (int)items.size(); }
    void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    static juce::File favouritesFile();
    void loadFavourites(); void saveFavourites();
    TailformProcessor& proc;
    juce::TextEditor search;
    juce::ListBox list { "presets", this };
    juce::TextButton closeBtn { "CLOSE" }, folderBtn { "FOLDER" };
    std::vector<juce::TextButton*> catButtons; std::vector<std::unique_ptr<juce::TextButton>> catOwned;
    juce::StringArray categories; juce::String category { "ALL" };
    juce::StringArray favourites;
    std::vector<Item> items;
};

class PresetBar : public juce::Component
{
public:
    explicit PresetBar(TailformProcessor& p);
    std::function<void()> onBrowse;
    void refresh();
    void tick(); // enable / disable undo + redo
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent&) override;
    void setHelp(bool on); // the ? button: hover tips on every control
private:
    void step(int d);
    void showMenu();
    void showOptions();
    void saveAs();
    TailformProcessor& proc;
    juce::TextButton prev { "<" }, next { ">" }, nameBtn, saveBtn { "SAVE" }, initBtn { "INIT" }, varyBtn { "VARY" }, helpBtn { "?" };
    std::unique_ptr<juce::TooltipWindow> tips;
    UndoArrowButton undoBtn { false }, redoBtn { true };
    std::unique_ptr<juce::FileChooser> chooser;
};

class TailformEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TailformEditor(TailformProcessor&);
    ~TailformEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& k) override; // Ctrl+Z / Ctrl+Shift+Z / Ctrl+Y

    static constexpr int W = 1240, H = 900;

private:
    void timerCallback() override;
    Knob& knob(const juce::String& id, const juce::String& label, bool bipolar = false);

    TailformProcessor& proc;
    TFLook look;
    juce::Component content;
    PresetBar presetBar;
    FlowStrip flowStrip;
    LaneEditor laneEditor;
    PresetBrowser browser;
    WaveView waveView;
    SceneStrip sceneStrip;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<ChoiceBox>> choices;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::vector<std::unique_ptr<Panel>> panels;
public:
    enum Page { PageMain = 0, PageLayers, PageTexture, PageDrive, PageFx, PagePlay, NumPages };
private:
    std::array<std::array<std::vector<Panel*>, 2>, NumPages> pageRows; // two rows of panels per page
    juce::TextButton pageBtn[NumPages];
    std::unique_ptr<SampleSlot> sampleSlot, cabSlot, hitSlot;
    std::vector<std::unique_ptr<MacroUnit>> macroUnits;
    std::unique_ptr<GeneratePanel> generatePanel;
    void showPage(int page);
    void jumpTo(int block);
    std::map<int, Panel*> blockPanels; // block id (or -1 sub, -2 split, -3 eq) -> its panel
    int currentPage = 0, seenPresetLoads = 0;
    struct ActivitySpy : juce::MouseListener {
        std::function<void()> onDown;
        void mouseDown(const juce::MouseEvent&) override { if (onDown) onDown(); }
    } activitySpy;
    int seenVersion = -1;
    bool sizeReady = false; // don't record the window size until construction is done
};
