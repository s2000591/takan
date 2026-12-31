#include <juce_audio_utils/juce_audio_utils.h>
#include "Loom.h"

namespace {
using namespace juce;
using State = AudioProcessorValueTreeState;
const StringArray cloths {"Toimikas", "Salmiakki", "Aallot", "Solut", "Matto", "Medaljonki"};
const StringArray rules {"30","90","110","150"};

const StringArray sources{
    "Kielipilli","Kello","Saha","Kantti","Jousisto","Hengitys","Urut","Vaski",
    String::fromUTF8("Säröbasso"),"Puu","Vokaali","Kuiskaus","Ontto","Prisma","Oma WAV"
};
const char* lanes[]={"warp","weft"};
String binID(int side,int i){return String(lanes[side])+"H"+String(i+1);}

State::ParameterLayout parameters() {
    State::ParameterLayout p;
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{"cloth",1},"Kuvio",cloths,1));
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{"rule",1},String::fromUTF8("Sääntö"),rules,1));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{"speed",1},String::fromUTF8("Rivejä/s"),.1f,16.f,3.f));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{"depth",1},"Kontrasti",0.f,1.f,1.f));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{"tail",1},String::fromUTF8("Häntä (s)"),.03f,5.f,1.3f));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{"level",1},"Taso",0.f,.5f,.2f));
    for(int side=0;side<2;side++){
        p.add(std::make_unique<AudioParameterChoice>(ParameterID{lanes[side],1},
            side?"Kude":"Loimi",sources,side?loom::Breath:loom::Strings));
        for(int i=0;i<loom::columns;i++){
            const auto key=binID(side,i);
            p.add(std::make_unique<AudioParameterFloat>(ParameterID{key,1},key,0.f,1.f,i?0.f:1.f));
        }
    }
    return p;
}

class Instrument final : public AudioProcessor {
public:
    Instrument() : AudioProcessor(BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true)) {
        for(int side=0;side<2;side++)for(int x=0;x<loom::columns;x++)
            bins[side][x]=state.getRawParameterValue(binID(side,x));
    }
    State state{*this,nullptr,"Takanta",parameters()};
    std::atomic<int> row {0};
    loom::Engine synth;
    std::atomic<float>* bins[2][loom::columns]{};
    void setPlain(const String& id,float value){
        auto* p=state.getParameter(id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(value));
        p->endChangeGesture();
    }
    void install(int side,const loom::Spectrum& s){
        for(int i=0;i<loom::columns;i++)setPlain(binID(side,i),s[i]);
        setPlain(lanes[side],loom::Custom);
    }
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
        for(int side=0;side<2;side++){
            auto& p=synth.patches[side];
            p.type=int(get(lanes[side]));
            if(p.type==loom::Custom)for(int x=0;x<loom::columns;x++)
                p.gains[x]=bins[side][x]->load();
        }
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

using Rug=loom::Rug;
Image textile(const Rug& r){
    Image bitmap(Image::RGB,Rug::width,Rug::height,false);
    Image::BitmapData map(bitmap,Image::BitmapData::writeOnly);
    for(int y=0;y<Rug::height;y++)for(int x=0;x<Rug::width;x++)
        map.setPixelColour(x,y,Colour(0xff000000u|Rug::palette[r.pixels[y*Rug::width+x]]));
    return bitmap;
}
bool writeRug(const Rug& r,const File& path,bool csv){
    TemporaryFile tmp(path);
    {
        FileOutputStream out(tmp.getFile());
        if(!out.openedOk())return false;
        if(csv){
            StringArray colours;
            for(auto rgb:Rug::palette)colours.add("#"+String::toHexString(int(rgb)).paddedLeft('0',6).toUpperCase());
            for(int y=0;y<Rug::height;y++){
                String line;
                for(int x=0;x<Rug::width;x++){
                    if(x)line<<",";
                    line<<colours[r.pixels[y*Rug::width+x]];
                }
                out<<line<<"\n";
            }
        }else if(!PNGImageFormat().writeImageToStream(textile(r),out))return false;
        out.flush();
        if(out.getStatus().failed())return false;
    }
    return tmp.overwriteTargetFileWithTemporary();
}

class Panel final:public AudioProcessorEditor,private Timer {
    Instrument& inst;
    loom::Pattern image;
    ComboBox cloth,rule,source[2];
    TextButton load[2],png{"PNG"},csv{"CSV"};
    Slider knob[4];
    Label feedback;
    std::unique_ptr<State::ComboBoxAttachment> clothLink,ruleLink,sourceLink[2];
    std::unique_ptr<State::SliderAttachment> links[4];
    std::unique_ptr<FileChooser> dialog;
    Image carpet;
    const Rug* rendered=nullptr;
    const Colour ochre{0xffefb66e},turq{0xff71c8bf};
    void refresh(){
        inst.readPattern(image);
        rule.setEnabled(image.type>=3);
        png.setEnabled(image.designMap!=nullptr);csv.setEnabled(image.designMap!=nullptr);
        if(rendered!=image.designMap){
            rendered=image.designMap;
            if(rendered)carpet=textile(*rendered);
            repaint();
        }
    }
    void timerCallback()override{refresh();repaint(16,44,398,620);}
    void importWave(int side,const File& file){
        AudioFormatManager formats;formats.registerBasicFormats();
        std::unique_ptr<AudioFormatReader> reader(formats.createReaderFor(file));
        if(!reader||reader->lengthInSamples<34||reader->lengthInSamples>65536){
            feedback.setText(String::fromUTF8("WAV: yksi jakso, 34–65536 näytettä."),dontSendNotification);return;
        }
        int n=int(reader->lengthInSamples);
        AudioBuffer<float> data(1,n);loom::Spectrum s;
        if(!reader->read(&data,0,n,0,true,false)||!loom::analyse(data.getReadPointer(0),n,s)){
            feedback.setText(String::fromUTF8("Ei luettavia osasäveliä."),dontSendNotification);return;
        }
        inst.install(side,s);
        feedback.setText(String(side?"Kude  /  ":"Loimi  /  ")+file.getFileName(),dontSendNotification);
    }
    void choose(int side){
        dialog=std::make_unique<FileChooser>("Tuo yksi aaltojakso",File{},"*.wav");
        dialog->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
          [safe=Component::SafePointer<Panel>(this),side](const FileChooser& fc){
            if(safe!=nullptr&&fc.getResult().existsAsFile())safe->importWave(side,fc.getResult());
          });
    }
    void exportMap(bool asCSV){
        const auto* r=image.designMap;if(!r)return;
        String suffix=asCSV?".csv":".png";
        auto name=File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("Takanta-"+String(r->version+1)+suffix);
        dialog=std::make_unique<FileChooser>("Vie solmukartta",name,"*"+suffix);
        dialog->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles|
                             FileBrowserComponent::warnAboutOverwriting,
          [safe=Component::SafePointer<Panel>(this),asCSV,r](const FileChooser& fc){
            auto f=fc.getResult();
            if(safe==nullptr||f==File{})return;
            bool ok=writeRug(*r,f,asCSV);
            safe->feedback.setText(ok?"Tallennettu  /  "+f.getFileName():String("Tallennus ei onnistunut"),dontSendNotification);
          });
    }
public:
    explicit Panel(Instrument& processor):AudioProcessorEditor(processor),inst(processor){
        setSize(844,680);
        addAndMakeVisible(cloth);addAndMakeVisible(rule);
        cloth.addItemList(cloths,1);rule.addItemList(rules,1);
        cloth.setBounds(438,299,224,35);
        rule.setBounds(677,299,137,35);
        clothLink=std::make_unique<State::ComboBoxAttachment>(inst.state,"cloth",cloth);
        ruleLink=std::make_unique<State::ComboBoxAttachment>(inst.state,"rule",rule);
        for(int i=0;i<2;i++){
            addAndMakeVisible(source[i]);addAndMakeVisible(load[i]);
            source[i].addItemList(sources,1);source[i].setBounds(438,115+81*i,260,36);
            source[i].setColour(ComboBox::textColourId,i?turq:ochre);
            sourceLink[i]=std::make_unique<State::ComboBoxAttachment>(inst.state,lanes[i],source[i]);
            load[i].setButtonText("Tuo WAV");load[i].setBounds(712,115+81*i,102,36);
            load[i].onClick=[this,i]{choose(i);};
        }
        const char* ids[]{"speed","depth","tail","level"};
        for(int i=0;i<4;i++){
            addAndMakeVisible(knob[i]);knob[i].setBounds(431,377+i*59,387,28);
            knob[i].setSliderStyle(Slider::LinearHorizontal);
            knob[i].setTextBoxStyle(Slider::TextBoxRight,false,64,26);
            knob[i].setColour(Slider::trackColourId,ochre);
            knob[i].setColour(Slider::thumbColourId,turq);
            links[i]=std::make_unique<State::SliderAttachment>(inst.state,ids[i],knob[i]);
            knob[i].setNumDecimalPlacesToDisplay(2);
        }
        addAndMakeVisible(feedback);feedback.setBounds(433,237,390,23);
        feedback.setColour(Label::textColourId,Colour(0xffb7bcc5));
        feedback.setText(String::fromUTF8("Oma WAV käyttää yhden jakson 16 osasäveltä."),dontSendNotification);
        addAndMakeVisible(png);addAndMakeVisible(csv);
        png.setBounds(679,616,62,32);csv.setBounds(752,616,62,32);
        png.onClick=[this]{exportMap(false);};csv.onClick=[this]{exportMap(true);};
        refresh();startTimerHz(30);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff161922));
        const int row=std::clamp(inst.row.load(),0,31);
        g.setColour(ochre);g.setFont(26.f);
        g.drawText(String::fromUTF8("T Ä K Ä N T Ä"),438,24,235,38,Justification::centredLeft);
        g.setFont(14.f);g.setColour(Colour(0xffb7bcc5));
        g.drawText("0.2.0",733,30,81,27,Justification::centredRight);
        g.drawText(rendered?String::fromUTF8("384 x 608   /   9 väriä"):String::fromUTF8("Osasävelet   1 – 16"),22,15,236,25,Justification::centredLeft);
        g.drawText("Rivi "+String(row+1)+" / 32",262,15,144,25,Justification::centredRight);
        if(rendered)g.drawImageAt(carpet,22,50);
        else for(int y=0;y<32;y++)for(int x=0;x<16;x++){
            bool a=image.warp(y,x);
            g.setColour((a?ochre:turq).withAlpha(y==row?1.f:.74f));
            g.fillRoundedRectangle(float(22+x*24+(a?3:0)),float(50+y*19+(a?1:4)),a?18.f:23.f,a?17.f:11.f,2.f);
        }
        g.setColour(Colours::white);g.drawRect(20,50+19*row,388,19,1);
        g.setColour(ochre);g.drawText("LOIMI",438,87,235,22,Justification::centredLeft);
        g.setColour(turq);g.drawText("KUDE",438,168,235,22,Justification::centredLeft);
        g.setColour(Colours::white);
        g.drawText("Kuvio",438,271,176,22,Justification::centredLeft);
        g.drawText(rendered?String("Muunnelma"):String::fromUTF8("Sääntö"),677,271,137,22,Justification::centredLeft);
        const char* titles[]{"Nopeus (riviä/s)","Kontrasti","Häntä (s)","Taso"};
        for(int i=0;i<4;i++)g.drawText(String::fromUTF8(titles[i]),438,353+i*59,235,22,Justification::centredLeft);
        g.setColour(rendered?ochre:Colour(0xffb7bcc5));
        g.drawText(rendered?"Vie solmukartta":"Vienti  /  Medaljonki",438,616,235,32,Justification::centredLeft);
    }
};
AudioProcessorEditor* Instrument::createEditor(){return new Panel(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Instrument;}
