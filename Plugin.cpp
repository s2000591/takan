#include <juce_audio_utils/juce_audio_utils.h>
#include "Loom.h"

namespace {
using namespace juce;
using State = AudioProcessorValueTreeState;
const StringArray cloths {"Toimikas", "Salmiakki", "Aallot", "Solut", "Matto"};
const StringArray rules {"30","90","110","150"};

State::ParameterLayout parameters() {
    State::ParameterLayout p;
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{"cloth",1},"Kuvio",cloths,1));
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{"rule",1},String::fromUTF8("Sääntö"),rules,1));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{"speed",1},String::fromUTF8("Rivejä/s"),.1f,16.f,3.f));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{"depth",1},"Kontrasti",0.f,1.f,1.f));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{"tail",1},String::fromUTF8("Häntä (s)"),.03f,5.f,1.3f));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{"level",1},"Taso",0.f,.5f,.2f));
    return p;
}

class Instrument final : public AudioProcessor {
public:
    Instrument() : AudioProcessor(BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true)) {}
    State state{*this,nullptr,"Takanta",parameters()};
    std::atomic<int> row {0};
    loom::Engine synth;
    void readPattern(loom::Pattern& p) {
        const int codes[]{30,90,110,150};
        p.select(int(state.getRawParameterValue("cloth")->load()),
                 codes[std::clamp(int(state.getRawParameterValue("rule")->load()),0,3)]);
    }
    const String getName() const override { return "Takanta"; }
    void prepareToPlay(double rate,int) override { synth.prepare(rate); }
    void releaseResources() override {}
    void reset() override { synth.voices={}; }
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        return l.getMainOutputChannelSet()==AudioChannelSet::stereo();
    }
    bool acceptsMidi() const override {return true;}
    bool producesMidi() const override {return false;}
    double getTailLengthSeconds() const override {return 8;}
    bool hasEditor() const override {return true;}
    AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override {return 1;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override {return "Salmiakki";}
    void changeProgramName(int,const String&) override {}
    void getStateInformation(MemoryBlock& block) override {
        if(auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,block);
    }
    void setStateInformation(const void* data,int bytes) override {
        if(auto xml=getXmlFromBinary(data,bytes);xml && xml->hasTagName("Takanta"))
            state.replaceState(ValueTree::fromXml(*xml));
    }
    void processBlock(AudioBuffer<float>& out,MidiBuffer& midi) override {
        ScopedNoDenormals denormals;
        out.clear();
        if(out.getNumChannels()<2) return;
        readPattern(synth.pattern);
        auto get=[this](const char* id){return state.getRawParameterValue(id)->load();};
        const auto speed=get("speed"), depth=get("depth"), gain=get("level");
        synth.setRelease(get("tail"));
        auto* l=out.getWritePointer(0);
        auto* r=out.getWritePointer(1);
        int i=0;
        auto fill=[&](int end) {
            for(;i<end;++i) {
                auto p=synth.tick(speed,depth,gain);
                l[i]=p.l; r[i]=p.r;
            }
        };
        for(auto event:midi) {
            fill(std::min(event.samplePosition,out.getNumSamples()));
            if(event.numBytes>3) continue;
            const auto m=event.getMessage();
            const auto ch=m.getChannel();
            if(m.isNoteOn()) synth.on(ch,m.getNoteNumber(),m.getFloatVelocity());
            else if(m.isNoteOff()) synth.off(ch,m.getNoteNumber());
            else if(m.isAllNotesOff()) synth.off(ch,-1);
            else if(m.isAllSoundOff()) reset();
        }
        fill(out.getNumSamples());
        midi.clear();
        row.store(int(synth.pos),std::memory_order_relaxed);
    }
};

class Panel final : public AudioProcessorEditor, private Timer {
    Instrument& inst;
    loom::Pattern image;
    ComboBox cloth,rule;
    Slider knob[4];
    std::unique_ptr<State::ComboBoxAttachment> clothLink,ruleLink;
    std::unique_ptr<State::SliderAttachment> links[4];
    void timerCallback() override {
        rule.setEnabled(cloth.getSelectedItemIndex()>=3);
        repaint(12,65,338,398);
    }
public:
    explicit Panel(Instrument& processor):AudioProcessorEditor(processor),inst(processor) {
        setSize(620,498);
        addAndMakeVisible(cloth); addAndMakeVisible(rule);
        cloth.addItemList(cloths,1); rule.addItemList(rules,1);
        cloth.setBounds(350,76,151,35); rule.setBounds(513,76,84,35);
        clothLink=std::make_unique<State::ComboBoxAttachment>(inst.state,"cloth",cloth);
        ruleLink=std::make_unique<State::ComboBoxAttachment>(inst.state,"rule",rule);
        const char* ids[]{"speed","depth","tail","level"};
        for(int i=0;i<4;i++) {
            addAndMakeVisible(knob[i]);
            knob[i].setBounds(346,155+i*81,250,32);
            knob[i].setTextBoxStyle(Slider::TextBoxRight,false,68,24);
            knob[i].setNumDecimalPlacesToDisplay(2);
            knob[i].setColour(Slider::trackColourId,Colour(0xffe6ae6b));
            links[i]=std::make_unique<State::SliderAttachment>(inst.state,ids[i],knob[i]);
        }
        startTimerHz(30);
    }
    void paint(Graphics& g) override {
        g.fillAll(Colour(0xff161922));
        const Colour ochre(0xffe9ad67),turq(0xff55b5ae);
        g.setColour(ochre); g.setFont(25.f);
        g.drawText(String::fromUTF8("T Ä K Ä N T Ä"),20,12,270,36,Justification::centredLeft);
        g.setFont(14.f);
        g.drawText("Kuvio",350,49,135,22,Justification::centredLeft);
        g.drawText(String::fromUTF8("Sääntö"),514,49,84,22,Justification::centredLeft);
        inst.readPattern(image);
        const int row=inst.row.load(std::memory_order_relaxed);
        for(int y=0;y<32;y++) for(int x=0;x<16;x++) {
            const bool a=image.warp(y,x);
            g.setColour((a?ochre:turq).withAlpha(y==row?1.f:.74f));
            g.fillRoundedRectangle(float(23+x*19+(a?2:0)),float(71+y*12+(a?0:1)),
                                   a?13.f:18.f,a?11.f:8.f,2.f);
        }
        g.setColour(Colours::white);
        g.drawRect(19,70+12*row,311,13,1);
        g.drawText(String::fromUTF8("Osasävelet    1 – 16"),24,46,300,21,Justification::centredLeft);
        const char* titles[]{"Nopeus (riviä/s)","Kontrasti","Häntä (s)","Taso"};
        for(int i=0;i<4;i++) g.drawText(String::fromUTF8(titles[i]),350,130+i*81,235,20,Justification::centredLeft);
        g.setColour(ochre); g.drawText("LOIMI    Reed",23,462,156,22,Justification::centredLeft);
        g.setColour(turq); g.drawText("KUDE    Bell",185,462,145,22,Justification::centredLeft);
    }
};
AudioProcessorEditor* Instrument::createEditor(){return new Panel(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Instrument;}
