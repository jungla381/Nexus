#pragma once
#include "PluginProcessor.h"
#include <juce_dsp/juce_dsp.h>

class SpectraEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit SpectraEditor(SpectraProcessor&);
    ~SpectraEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    struct Skin : juce::LookAndFeel_V4 {
      void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
    };
    class Graph : public juce::Component {
    public:
        Graph(SpectraEditor& e):owner(e){}
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseDoubleClick(const juce::MouseEvent&) override;
        void mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails&) override;
        void update();
    private:
        SpectraEditor& owner;
        juce::dsp::FFT fft{11};
        std::array<float,2048> in{},out{};
        std::array<float,4096> fftData{};
        std::array<float,1024> inDb{},outDb{};
        bool haveFrame=false;
        int draggingBand=-1;
        int findNode(juce::Point<float>) const;
        juce::Rectangle<float> plot() const;
        float xFor(double) const;
        float hzFor(float) const;
        float yFor(double) const;
        float dbFor(float) const;
    };
    void timerCallback() override;
    void selectBand(int);
    SpectraProcessor& processor;
    Skin skin;
    Graph graph{*this};
    int selected=0;
    juce::ComboBox preset, band, type, route, slope;
    juce::ToggleButton enabled{"ACTIVE"}, solo{"SOLO"}, bypass{"BYPASS"}, autoGain{"AUTO GAIN"}, suggest{"RESONANCES"};
    juce::TextButton add{"+ BAND"}, remove{"DELETE"}, ab{"A / B"}, undo{"UNDO"}, redo{"REDO"};
    juce::Slider output;
    std::array<juce::Slider,7> knobs;
    std::array<juce::Label,7> labels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,7> knobAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enabledAttachment,soloAttachment,bypassAttachment,autoGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAttachment,routeAttachment,slopeAttachment;
    juce::ValueTree alternate;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpectraEditor)
};
