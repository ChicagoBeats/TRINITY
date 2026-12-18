#include "PluginEditor.h"
using namespace juce;

static const Colour skinAccents[7] = { Colour(0xffc9d3e6), Colour(0xff7fd8ff), Colour(0xff00ff55), Colour(0xffff2d3b), Colour(0xff00e5ff), Colour(0xffffb300), Colour(0xffb050ff) };

// ============================== Panel ==============================
TrinityPanel::TrinityPanel(TrinityProcessor& p, TrinityLookAndFeel& l)
    : proc(p), lnf(l),
      filterEnv(p.apvts, "fAtk", "fDec", "fSus", "fRel"),
      ampEnv(p.apvts, "aAtk", "aDec", "aSus", "aRel"),
      keyboard(p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setSize(W, H);
    pages.resize(8);
    buildPage(0, { "cutoff", "reso", "aAtk", "aRel", "level", "chorusMix", "delayMix", "reverbMix" });
    buildPage(1, { "osc1Wave", "osc2Wave", "osc1Level", "osc2Level", "osc2Semi", "osc2Detune", "sampleLevel" });
    buildPage(2, { "transpose", "tune", "vibDepth", "vibRate", "velocity" });
    buildPage(3, { "fType", "cutoff", "reso", "fEnvAmt", "fAtk", "fDec", "fSus", "fRel" });
    buildPage(4, { "aAtk", "aDec", "aSus", "aRel", "velocity", "level", "pan" });
    buildPage(5, { "chorusMix", "chorusRate", "delayMix", "delayTime", "delayFb", "reverbMix", "reverbSize", "eqLow", "eqHigh" });
    buildPage(6, { "skin", "shine" });

    const char* names[8] = { "EASY", "OSC", "PITCH", "FILTER", "AMP", "FX", "SKIN", "UNIVERSE" };
    for (int i = 0; i < 8; ++i)
    {
        auto* b = tabs.add(new TextButton(names[i]));
        b->setRadioGroupId(1001); b->setClickingTogglesState(true);
        b->onClick = [this, i] { showPage(i); };
        addAndMakeVisible(b);
    }
    tabs[0]->setToggleState(true, dontSendNotification);

    addChildComponent(trackToggle);
    trackAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, "sampleTrack", trackToggle);

    for (auto* b : { &presetBtn, &presetPrev, &presetNext, &sampleBtn }) addAndMakeVisible(b);
    presetBtn.onClick = [this] { showPresetMenu(); };
    sampleBtn.onClick = [this] { showSampleMenu(); };
    presetPrev.onClick = [this] { auto n = (int) proc.presets.size(); proc.applyPreset((proc.currentPreset - 1 + n) % n); updateLabels(); };
    presetNext.onClick = [this] { auto n = (int) proc.presets.size(); proc.applyPreset((proc.currentPreset + 1) % n); updateLabels(); };

    addAndMakeVisible(filterEnv); addAndMakeVisible(ampEnv);
    keyboard.setAvailableRange(36, 96); keyboard.setKeyWidth(63.f); keyboard.setScrollButtonsVisible(false);
    addAndMakeVisible(keyboard);

    {   // UNIVERSE page: 280 sources x character x motion x space x articulation
        const char* ln[5] = { "SOUND SOURCE", "CHARACTER", "MOTION", "SPACE", "ARTICULATION" };
        ComboBox* cb[5] = { &uSource, &uChar, &uBeh, &uSpace, &uArt };
        int lastDept = -1; auto& src = Universe::sources();
        for (size_t i = 0; i < src.size(); ++i)
        {
            if (src[i].dept != lastDept) { lastDept = src[i].dept; uSource.addSectionHeading(Universe::deptNames[lastDept]); }
            uSource.addItem(src[i].name, (int) i + 1);
        }
        uChar.addItemList(Universe::characters, 1); uBeh.addItemList(Universe::behaviors, 1);
        uSpace.addItemList(Universe::spaces, 1); uArt.addItemList(Universe::articulations, 1);
        uSource.setSelectedId(proc.univSource + 1, dontSendNotification); uChar.setSelectedId(proc.univChar + 1, dontSendNotification);
        uBeh.setSelectedId(proc.univBeh + 1, dontSendNotification); uSpace.setSelectedId(proc.univSpace + 1, dontSendNotification);
        uArt.setSelectedId(proc.univArt + 1, dontSendNotification);
        for (int k = 0; k < 5; ++k)
        {
            uLbl[k].setText(ln[k], dontSendNotification); uLbl[k].setJustificationType(Justification::centred);
            addChildComponent(*cb[k]); addChildComponent(uLbl[k]);
            cb[k]->onChange = [this] { universeChanged(); };
        }
        addChildComponent(uRandom); uRandom.onClick = [this] { randomizeUniverse(); };
        uInfo.setJustificationType(Justification::topLeft); addChildComponent(uInfo);
        updateUniverseInfo();
    }

    showPage(0); updateLabels(); applySkinColours();
}

void TrinityPanel::buildPage(int pi, const std::vector<String>& ids)
{
    for (auto& id : ids)
    {
        auto* par = proc.apvts.getParameter(id);
        if (auto* ch = dynamic_cast<AudioParameterChoice*>(par))
        {
            auto c = std::make_unique<Combo>();
            c->c.addItemList(ch->choices, 1);
            c->l.setText(par->getName(24), dontSendNotification); c->l.setJustificationType(Justification::centred);
            addChildComponent(c->c); addChildComponent(c->l);
            c->att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, id, c->c);
            pages[(size_t) pi].combos.push_back(std::move(c));
        }
        else if (par != nullptr)
        {
            auto k = std::make_unique<Knob>();
            k->s.setName(id);
            k->s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k->s.setTextBoxStyle(Slider::TextBoxBelow, false, 190, 42);
            k->s.setRotaryParameters(MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
            k->l.setText(par->getName(24), dontSendNotification); k->l.setJustificationType(Justification::centred);
            addChildComponent(k->s); addChildComponent(k->l);
            k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, k->s);
            if (auto* rp = dynamic_cast<RangedAudioParameter*>(par))
                k->s.setDoubleClickReturnValue(true, rp->convertFrom0to1(rp->getDefaultValue()));
            pages[(size_t) pi].knobs.push_back(std::move(k));
        }
    }
}

void TrinityPanel::showPage(int index)
{
    page = index;
    for (auto& pg : pages)
    {
        for (auto& k : pg.knobs) { k->s.setVisible(false); k->l.setVisible(false); }
        for (auto& c : pg.combos) { c->c.setVisible(false); c->l.setVisible(false); }
    }
    layoutPage();
}

void TrinityPanel::layoutPage()
{
    if (pages.empty()) return;
    const bool u = page == 7;
    for (auto* c : { &uSource, &uChar, &uBeh, &uSpace, &uArt }) c->setVisible(u);
    for (auto& l : uLbl) l.setVisible(u);
    uRandom.setVisible(u); uInfo.setVisible(u);
    if (u)
    {
        uLbl[0].setBounds(90, 286, 1360, 40);  uSource.setBounds(90, 330, 1360, 64);
        uLbl[1].setBounds(90, 426, 430, 40);   uChar.setBounds(90, 470, 430, 64);
        uLbl[2].setBounds(540, 426, 430, 40);  uBeh.setBounds(540, 470, 430, 64);
        uLbl[3].setBounds(990, 426, 460, 40);  uSpace.setBounds(990, 470, 460, 64);
        uLbl[4].setBounds(90, 566, 430, 40);   uArt.setBounds(90, 610, 430, 64);
        uRandom.setBounds(540, 610, 430, 64);
        uInfo.setBounds(90, 710, 1360, 180);
    }
    auto& pg = pages[(size_t) page];
    int x = 90, y = 330;
    for (auto& c : pg.combos)
    {
        c->l.setBounds(x, y - 44, 340, 40); c->c.setBounds(x, y, 340, 64);
        c->l.setVisible(true); c->c.setVisible(true); x += 390;
    }
    if (!pg.combos.empty()) { x = 90; y += 130; }
    for (auto& k : pg.knobs)
    {
        if (x + 190 > 1520) { x = 90; y += 270; }
        k->l.setBounds(x, y, 190, 40); k->s.setBounds(x, y + 40, 190, 220);
        k->l.setVisible(true); k->s.setVisible(true); x += 215;
    }
    if (page == 1) { trackToggle.setBounds(90, juce::jmin(y + 270, 840), 700, 50); trackToggle.setVisible(true); }
    else trackToggle.setVisible(false);
}

void TrinityPanel::resized()
{
    presetPrev.setBounds(1010, 30, 70, 80); presetBtn.setBounds(1090, 30, 520, 80); presetNext.setBounds(1620, 30, 70, 80);
    sampleBtn.setBounds(1740, 30, 600, 80);
    for (int i = 0; i < tabs.size(); ++i) tabs[i]->setBounds(60 + i * 250, 160, 230, 76);
    filterEnv.setBounds(1570, 320, 770, 270); ampEnv.setBounds(1570, 630, 770, 270);
    keyboard.setBounds(60, 940, 2280, 220);
    layoutPage();
}

void TrinityPanel::applySkinColours()
{
    auto c = skinAccents[jlimit(0, 6, lastSkin < 0 ? 0 : lastSkin)];
    lnf.setAccent(c);
    filterEnv.setAccent(c); ampEnv.setAccent(c);
    keyboard.setColour(MidiKeyboardComponent::keyDownOverlayColourId, c.withAlpha(0.7f));
    keyboard.setColour(MidiKeyboardComponent::mouseOverKeyOverlayColourId, c.withAlpha(0.3f));
    sendLookAndFeelChange();
}

void TrinityPanel::updateLabels()
{
    if (proc.univActive)
        presetBtn.setButtonText("UNIVERSE  |  " + String(Universe::sources()[(size_t) proc.univSource].name));
    else
        presetBtn.setButtonText(proc.currentPreset >= 0 ? proc.presets[(size_t) proc.currentPreset].category + "  |  " + proc.presets[(size_t) proc.currentPreset].name : String("PRESETS"));
    sampleBtn.setButtonText(proc.currentSampleName.isNotEmpty() ? "ONE-SHOT: " + proc.currentSampleName : String("ONE-SHOTS  v"));
}

void TrinityPanel::updateUniverseInfo()
{
    auto& s = Universe::sources()[(size_t) proc.univSource];
    uInfo.setText(String(Universe::deptNames[s.dept]) + "\n" + Universe::fidelityText(s.dept) + "\n"
                  + String(Universe::totalCombinations) + " combinations (each also varied by seed " + String(proc.univSeed) + ")",
                  dontSendNotification);
}

void TrinityPanel::universeChanged()
{
    if (univBusy) return;
    proc.univSource = jmax(0, uSource.getSelectedId() - 1); proc.univChar = jmax(0, uChar.getSelectedId() - 1);
    proc.univBeh = jmax(0, uBeh.getSelectedId() - 1); proc.univSpace = jmax(0, uSpace.getSelectedId() - 1);
    proc.univArt = jmax(0, uArt.getSelectedId() - 1);
    proc.applyUniverse(); updateUniverseInfo(); updateLabels();
}

void TrinityPanel::randomizeUniverse()
{
    auto& r = Random::getSystemRandom();
    univBusy = true;
    uSource.setSelectedId(r.nextInt((int) Universe::sources().size()) + 1, dontSendNotification);
    uChar.setSelectedId(r.nextInt(10) + 1, dontSendNotification); uBeh.setSelectedId(r.nextInt(7) + 1, dontSendNotification);
    uSpace.setSelectedId(r.nextInt(5) + 1, dontSendNotification); uArt.setSelectedId(r.nextInt(4) + 1, dontSendNotification);
    proc.univSeed = r.nextInt(100000);
    univBusy = false;
    universeChanged();
}

void TrinityPanel::tick(double t)
{
    time = t; lnf.time = (float) t;
    const int s = (int) proc.pc.skin->load();
    if (s != lastSkin) { lastSkin = s; applySkinColours(); }
    repaint();
}

void TrinityPanel::paint(Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    skin.paint(g, b, time, jmax(0, lastSkin), proc.pc.shine->load());
    auto accent = lnf.accent;
    g.setColour(Colours::black.withAlpha(0.52f)); g.fillRect(0.f, 0.f, b.getWidth(), 135.f);
    g.setColour(accent.withAlpha(0.5f)); g.drawHorizontalLine(135, 0.f, b.getWidth());
    g.setColour(Colours::black.withAlpha(0.58f)); g.fillRoundedRectangle(40.f, 260.f, 2320.f, 660.f, 24.f);
    g.setColour(accent.withAlpha(0.55f)); g.drawRoundedRectangle(40.f, 260.f, 2320.f, 660.f, 24.f, 3.f);

    ColourGradient tg(Colours::white, 0, 20, Colour(0xff7d8696), 0, 120, false);
    g.setGradientFill(tg); g.setFont(Font("Segoe UI", 98.f, Font::bold));
    g.drawText("TRINITY", 340, 8, 660, 120, Justification::centredLeft);
    g.setColour(accent.withAlpha(0.8f)); g.setFont(Font(24.f));
    g.drawText("PCM  /  ANALOG  /  ONE-SHOT SAMPLER", 345, 102, 640, 30, Justification::centredLeft);
    g.setFont(Font(30.f, Font::bold)); g.setColour(Colours::white.withAlpha(0.85f));
    g.drawText("FILTER EG", 1570, 285, 400, 34, Justification::centredLeft);
    g.drawText("AMP EG", 1570, 595, 400, 34, Justification::centredLeft);
}

void TrinityPanel::updatePopupScale()
{
    lnf.popupFont = 22.f / jmax(0.1f, Component::getApproximateScaleFactorForComponent(this));
}

void TrinityPanel::showPresetMenu()
{
    updatePopupScale();
    PopupMenu m;
    std::map<String, std::map<String, PopupMenu>> groups;
    for (size_t i = 0; i < proc.presets.size(); ++i)
    {
        auto& p = proc.presets[i];
        groups[p.category.upToFirstOccurrenceOf(": ", false, false)][p.category.fromFirstOccurrenceOf(": ", false, false)]
            .addItem(1000 + (int) i, p.name, true, (int) i == proc.currentPreset);
    }
    for (auto& g : groups)
    {
        PopupMenu sub;
        for (auto& c : g.second) sub.addSubMenu(c.first, c.second);
        m.addSubMenu(g.first, sub);
    }
    Component::SafePointer<TrinityPanel> sp(this);
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(&presetBtn), [sp](int r)
    { if (sp != nullptr && r >= 1000) { sp->proc.applyPreset(r - 1000); sp->updateLabels(); } });
}

void TrinityPanel::showSampleMenu()
{
    updatePopupScale();
    PopupMenu m;
    m.addItem(1, "Set one-shots folder...");
    m.addItem(2, "Rescan folder", proc.library.hasRoot());
    m.addItem(3, "Clear sample", proc.currentSampleName.isNotEmpty());
    m.addSeparator();
    menuFiles.clear();
    if (!proc.library.hasRoot()) m.addItem(9, "(no folder set - or drop a folder / .wav here)", false);
    for (auto& kv : proc.library.getCategories())
    {
        const int total = kv.second.size(), chunk = 150;
        PopupMenu cat;
        for (int start = 0; start < total; start += chunk)
        {
            PopupMenu sub; const int end = jmin(total, start + chunk);
            for (int i = start; i < end; ++i)
            {
                sub.addItem(10000 + (int) menuFiles.size(), kv.second[i].getFileNameWithoutExtension());
                menuFiles.push_back(kv.second[i]);
            }
            if (total <= chunk) { cat = sub; break; }
            cat.addSubMenu(String(start + 1) + " - " + String(end), sub);
        }
        m.addSubMenu(kv.first + "  (" + String(total) + ")", cat);
    }
    Component::SafePointer<TrinityPanel> sp(this);
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(&sampleBtn), [sp](int r)
    {
        if (sp == nullptr || r <= 0) return;
        auto& p = sp->proc;
        if (r == 1)
        {
            auto start = p.library.hasRoot() ? p.library.getRoot() : File::getSpecialLocation(File::userMusicDirectory);
            sp->chooser = std::make_unique<FileChooser>("Select your one-shots folder", start);
            sp->chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                [sp](const FileChooser& fc) { if (sp != nullptr && fc.getResult().isDirectory()) { sp->proc.library.setRoot(fc.getResult()); sp->updateLabels(); } });
        }
        else if (r == 2) p.library.rescan();
        else if (r == 3) { p.clearSample(); sp->updateLabels(); }
        else if (r >= 10000 && (size_t) (r - 10000) < sp->menuFiles.size()) { p.loadSampleFile(sp->menuFiles[(size_t) (r - 10000)]); sp->updateLabels(); }
    });
}

void TrinityPanel::handleDrop(const StringArray& files)
{
    if (files.isEmpty()) return;
    File f(files[0]);
    if (f.isDirectory()) proc.library.setRoot(f);
    else if (SampleLibrary::isAudio(f)) proc.loadSampleFile(f);
    updateLabels();
}

// ============================== Editor ==============================
TrinityEditor::TrinityEditor(TrinityProcessor& p) : AudioProcessorEditor(&p), proc(p), panel(p, lnf)
{
    setLookAndFeel(&lnf);
    addAndMakeVisible(panel);
    constrainer.setFixedAspectRatio((double) TrinityPanel::W / TrinityPanel::H);
    constrainer.setSizeLimits(480, 240, TrinityPanel::W, TrinityPanel::H);
    setConstrainer(&constrainer);
    setResizable(true, false);

    zoomOut.onClick = [this] { setZoom(proc.uiZoom - 0.1f); };
    zoomIn.onClick = [this] { setZoom(proc.uiZoom + 0.1f); };
    zoomReset.onClick = [this] { setZoom(0.30f); };
    for (auto* b : { &zoomOut, &zoomIn, &zoomReset }) addAndMakeVisible(b);

    resizer = std::make_unique<ResizableCornerComponent>(this, &constrainer);
    addAndMakeVisible(*resizer);

    const float z = jlimit(0.2f, 1.0f, proc.uiZoom);
    setSize(roundToInt(TrinityPanel::W * z), roundToInt(TrinityPanel::H * z));
    startTimerHz(30);
}

TrinityEditor::~TrinityEditor() { stopTimer(); setLookAndFeel(nullptr); }

void TrinityEditor::setZoom(float z)
{
    z = jlimit(0.2f, 1.0f, z);
    setSize(roundToInt(TrinityPanel::W * z), roundToInt(TrinityPanel::H * z));
}

void TrinityEditor::resized()
{
    const float z = (float) getWidth() / (float) TrinityPanel::W;
    proc.uiZoom = z;
    panel.setBounds(0, 0, TrinityPanel::W, TrinityPanel::H);
    panel.setTransform(AffineTransform::scale(z));
    panel.updatePopupScale();
    zoomOut.setBounds(6, 6, 28, 24); zoomIn.setBounds(38, 6, 28, 24); zoomReset.setBounds(70, 6, 56, 24);
    zoomReset.setButtonText(String(roundToInt(z * 100.f)) + "%");
    resizer->setBounds(getWidth() - 22, getHeight() - 22, 22, 22);
    resizer->toFront(false);
}

void TrinityEditor::timerCallback() { panel.tick((Time::getMillisecondCounterHiRes() - t0) * 0.001); }
