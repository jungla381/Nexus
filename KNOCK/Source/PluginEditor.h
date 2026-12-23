#pragma once
#include "PluginProcessor.h"
class KnockEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit KnockEditor(KnockProcessor&);
    ~KnockEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    class DialLook final : public juce::LookAndFeel_V4 {
    public:
        void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
    } look;
    class Graph final : public juce::Component {
    public:
        explicit Graph(KnockProcessor& x): p(x) {history.fill(0);}
        void update();
        void paint(juce::Graphics&) override;
    private:
        KnockProcessor& p;std::array<float,160> history{};
        size_t write=0;float in=-60,out=-60,gr=0;
    } graph;
    using SA=juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA=juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    KnockProcessor& p;
    std::array<juce::Slider,13> knobs;
    std::array<juce::Label,13> labels;
    std::array<std::unique_ptr<SA>,13> knobAttachments;
    std::array<juce::ToggleButton,6> toggles;
    std::array<std::unique_ptr<BA>,6> buttonAttachments;
    juce::ComboBox mode,preset;
    juce::TextButton compare{"A / B"},store{"Copy A → B"};
    std::unique_ptr<CA> modeAttachment;
    juce::ValueTree abA,abB;
    bool bActive=false;
    void timerCallback() override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KnockEditor)
};
