#include "PluginEditor.h"

SonoraXAudioProcessorEditor::SonoraXAudioProcessorEditor(SonoraXAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(980, 600);

    // Header Selectors
    genreBox.addItem("Afro-Urban / Champeta", 1);
    genreBox.addItem("Champeta Criolla", 2);
    genreBox.addItem("Espeluque / Mambo", 3);
    genreBox.addItem("Romantica", 4);
    genreBox.addItem("Reggaeton", 5);
    genreBox.addItem("Afrobeat", 6);
    genreBox.addItem("Popular", 7);
    genreBox.addItem("Ranchera", 8);
    genreBox.setSelectedId(1);
    genreBox.onChange = [this] { audioProcessor.settings.genre = genreBox.getSelectedId() - 1; audioProcessor.regenerateTrack(); };
    addAndMakeVisible(genreBox);

    keyBox.addItem("A minor", 57); keyBox.addItem("B minor", 59); keyBox.addItem("C minor", 60);
    keyBox.addItem("D minor", 62); keyBox.addItem("E minor", 64); keyBox.addItem("F minor", 65); keyBox.addItem("G minor", 67);
    keyBox.setSelectedId(60);
    keyBox.onChange = [this] { audioProcessor.settings.rootNote = keyBox.getSelectedId(); audioProcessor.regenerateTrack(); };
    addAndMakeVisible(keyBox);

    durationBox.addItem("3:00 min (76 bars)", 76);
    durationBox.addItem("4:00 min (104 bars)", 104);
    durationBox.addItem("5:00 min (128 bars)", 128);
    durationBox.addItem("6:00 min (156 bars)", 156);
    durationBox.setSelectedId(104);
    durationBox.onChange = [this] { audioProcessor.settings.totalBars = durationBox.getSelectedId(); audioProcessor.regenerateTrack(); };
    addAndMakeVisible(durationBox);

    auto setupKnob = [&](juce::Slider& s, double min, double max, double val, juce::Colour col, std::function<void()> fn)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 18);
        s.setColour(juce::Slider::rotarySliderFillColourId, col);
        s.setColour(juce::Slider::thumbColourId, juce::Colours::white);
        s.setRange(min, max, 1.0);
        s.setValue(val);
        s.onValueChange = fn;
        addAndMakeVisible(s);
    };

    juce::Colour cyan(0xff00e5ff), gold(0xffffd166);
    setupKnob(bpmSlider, 75, 135, audioProcessor.settings.bpm, cyan, [this] { audioProcessor.settings.bpm = bpmSlider.getValue(); });
    setupKnob(energySlider, 10, 100, audioProcessor.settings.energy * 100.0, cyan, [this] { audioProcessor.settings.energy = (float)(energySlider.getValue() / 100.0); });
    setupKnob(guitarSlider, 10, 100, audioProcessor.settings.guitarGroove * 100.0, gold, [this] { audioProcessor.settings.guitarGroove = (float)(guitarSlider.getValue() / 100.0); });
    setupKnob(guiroSlider, 10, 100, audioProcessor.settings.guiroDensity * 100.0, gold, [this] { audioProcessor.settings.guiroDensity = (float)(guiroSlider.getValue() / 100.0); });
    setupKnob(bassSlider, 10, 100, audioProcessor.settings.bassPunch * 100.0, cyan, [this] { audioProcessor.settings.bassPunch = (float)(bassSlider.getValue() / 100.0); });

    setupKnob(reverbSlider, 0, 100, 20, cyan, [this] { pushFx(); });
    setupKnob(driveSlider, 0, 100, 15, gold, [this] { pushFx(); });
    setupKnob(chorusSlider, 0, 100, 15, cyan, [this] { pushFx(); });
    setupKnob(compSlider, -30, 0, -12, cyan, [this] { pushFx(); });
    setupKnob(eqSlider, -12, 12, 0, gold, [this] { pushFx(); });

    loadLibButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1f2d3d));
    loadLibButton.onClick = [this] {
        auto chooser = std::make_shared<juce::FileChooser>(
            "Select WAV Library Folder",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory));
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
            [this, chooser](const juce::FileChooser& fc) {
                auto dir = fc.getResult();
                if (dir.isDirectory()) {
                    audioProcessor.loadSamplePack(dir);
                    libraryLabel.setText("Library: " + dir.getFileName() + " (" +
                        juce::String(audioProcessor.sampleEngine.getNumLoadedSounds()) + " sounds)",
                        juce::dontSendNotification);
                }
            });
    };
    addAndMakeVisible(loadLibButton);

    libraryLabel.setText("No WAV library loaded", juce::dontSendNotification);
    libraryLabel.setColour(juce::Label::textColourId, juce::Colour(0xff06d6a0));
    addAndMakeVisible(libraryLabel);

    generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffd4a017));
    generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    generateButton.onClick = [this] {
        audioProcessor.regenerateTrack();
        statusLabel.setText("Generated: " + genreBox.getText() + " | " + durationBox.getText() + " | Seed #" + juce::String((int)audioProcessor.settings.seed), juce::dontSendNotification);
    };
    addAndMakeVisible(generateButton);

    dragMidiButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff00b4d8));
    dragMidiButton.onClick = [this] { performMidiDrag(); };
    addAndMakeVisible(dragMidiButton);

    statusLabel.setText("SONORA X ready. Load a WAV library, generate a track, and drag MIDI straight to your DAW.", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xffffd166));
    addAndMakeVisible(statusLabel);
}

void SonoraXAudioProcessorEditor::pushFx()
{
    FxParams fp;
    fp.reverbMix = (float)(reverbSlider.getValue() / 100.0);
    fp.drive = (float)(driveSlider.getValue() / 100.0);
    fp.chorusMix = (float)(chorusSlider.getValue() / 100.0);
    fp.compThreshold = (float)compSlider.getValue();
    fp.eqGainDb = (float)eqSlider.getValue();
    audioProcessor.updateFx(fp);
}

void SonoraXAudioProcessorEditor::performMidiDrag()
{
    auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("SONORA_X_" + juce::String((int)audioProcessor.settings.bpm) + "BPM.mid");
    if (audioProcessor.exportMidiToFile(tempFile))
    {
        juce::StringArray files;
        files.add(tempFile.getFullPathName());
        performExternalDragDropOfFiles(files, false);
        statusLabel.setText("MIDI dragged to DAW: " + tempFile.getFileName(), juce::dontSendNotification);
    }
}

SonoraXAudioProcessorEditor::~SonoraXAudioProcessorEditor() {}

void SonoraXAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff090d14));

    // Top Header
    g.setColour(juce::Colour(0xff111824));
    g.fillRoundedRectangle(14, 12, getWidth() - 28, 56, 10);
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(24.0f, juce::Font::bold));
    g.drawText("SONORA X", 28, 18, 220, 44, juce::Justification::centredLeft);

    // Arrangement Timeline
    const char* secs[8] = { "INTRO", "VERSO", "PRE-CORO", "CORO", "DROP", "PUENTE", "CORO FINAL", "OUTRO" };
    const juce::Colour cols[8] = {
        juce::Colour(0xff145369), juce::Colour(0xff1d4e89), juce::Colour(0xff6b2d8a), juce::Colour(0xffb58300),
        juce::Colour(0xff0077b6), juce::Colour(0xff5a189a), juce::Colour(0xffb58300), juce::Colour(0xff4a2c7c)
    };
    int bw = (getWidth() - 240) / 8;
    for (int i = 0; i < 8; ++i)
    {
        g.setColour(cols[i]);
        g.fillRoundedRectangle((float)(220 + i * bw), 92.0f, (float)(bw - 6), 38.0f, 6.0f);
        g.setColour(juce::Colours::white);
        g.setFont(11.0f);
        g.drawText(secs[i], 220 + i * bw, 92, bw - 6, 38, juce::Justification::centred);
    }

    // Left Library Panel
    g.setColour(juce::Colour(0xff111824));
    g.fillRoundedRectangle(14, 82, 192, 466, 10);
    g.setColour(juce::Colour(0xff8ea0b5));
    g.setFont(12.0f);
    g.drawText("LIBRARY BROWSER", 26, 94, 168, 22, juce::Justification::centredLeft);

    // Groove & FX Panels
    g.setColour(juce::Colour(0xff111824));
    g.fillRoundedRectangle(220, 148, getWidth() - 234, 180, 10);
    g.fillRoundedRectangle(220, 342, getWidth() - 234, 164, 10);

    g.setColour(juce::Colour(0xff00e5ff));
    g.setFont(12.0f);
    g.drawText("ARRANGEMENT & GROOVE", 234, 158, 240, 20, juce::Justification::centredLeft);
    g.drawText("FX RACK (REVERB / DRIVE / CHORUS / COMP / EQ)", 234, 352, 420, 20, juce::Justification::centredLeft);

    const char* gNames[5] = { "BPM", "ENERGY", "GUITAR", "GUIRO", "BASS" };
    const char* fNames[5] = { "REVERB", "DRIVE", "CHORUS", "COMP", "EQ HIGH" };
    for (int i = 0; i < 5; ++i)
    {
        g.setColour(juce::Colours::white);
        g.drawText(gNames[i], 242 + i * 144, 184, 110, 18, juce::Justification::centred);
        g.drawText(fNames[i], 242 + i * 144, 376, 110, 18, juce::Justification::centred);
    }
}

void SonoraXAudioProcessorEditor::resized()
{
    genreBox.setBounds(230, 22, 230, 34);
    keyBox.setBounds(472, 22, 120, 34);
    durationBox.setBounds(604, 22, 180, 34);

    loadLibButton.setBounds(26, 130, 168, 36);
    libraryLabel.setBounds(26, 178, 168, 48);

    for (int i = 0; i < 5; ++i)
    {
        int x = 242 + i * 144;
        if (i == 0) bpmSlider.setBounds(x, 206, 110, 108);
        if (i == 1) energySlider.setBounds(x, 206, 110, 108);
        if (i == 2) guitarSlider.setBounds(x, 206, 110, 108);
        if (i == 3) guiroSlider.setBounds(x, 206, 110, 108);
        if (i == 4) bassSlider.setBounds(x, 206, 110, 108);

        if (i == 0) reverbSlider.setBounds(x, 396, 110, 100);
        if (i == 1) driveSlider.setBounds(x, 396, 110, 100);
        if (i == 2) chorusSlider.setBounds(x, 396, 110, 100);
        if (i == 3) compSlider.setBounds(x, 396, 110, 100);
        if (i == 4) eqSlider.setBounds(x, 396, 110, 100);
    }

    generateButton.setBounds(26, 420, 168, 48);
    dragMidiButton.setBounds(26, 480, 168, 48);
    statusLabel.setBounds(220, 520, getWidth() - 240, 30);
}
