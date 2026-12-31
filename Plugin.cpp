#include <juce_audio_utils/juce_audio_utils.h>
#include "Loom.h"

namespace {
using namespace juce;
using State = AudioProcessorValueTreeState;
const StringArray cloths {"Toimikas", "Salmiakki", "Aallot", "Solut", "Solumatto", "Medaljonki",
    String::fromUTF8("Kukkakenttä"),String::fromUTF8("Köynnös"),"Herati","Puutarha",
    String::fromUTF8("Tähtiruutu"),String::fromUTF8("Elämänpuu")};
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
    p.add(std::make_unique<AudioParameterInt>(ParameterID{"seed",1},"Siemen",1,loom::Rug::seeds,1));
    p.add(std::make_unique<AudioParameterInt>(ParameterID{"branches",1},"Haarat",1,3,3));
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{"palette",1},String::fromUTF8("Värit"),
        StringArray{"Matara","Pellava","Indigo","Petrooli","Kanerva"},0));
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
                 codes[std::clamp(int(state.getRawParameterValue("rule")->load()),0,3)],
                 int(state.getRawParameterValue("seed")->load())-1,
                 int(state.getRawParameterValue("branches")->load()));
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
    Image bitmap(Image::RGB,r.width,r.height,false);
    Image::BitmapData map(bitmap,Image::BitmapData::writeOnly);
    for(int y=0;y<r.height;y++)for(int x=0;x<r.width;x++)
        map.setPixelColour(x,y,Colour(0xff000000u|r.palette[r.pixels[y*r.width+x]]));
    return bitmap;
}
Image previewRug(const Rug& r){
    Image bitmap(Image::RGB,384,608,false);
    Image::BitmapData map(bitmap,Image::BitmapData::writeOnly);
    for(int y=0;y<608;y++)for(int x=0;x<384;x++){
        int red=0,green=0,blue=0,n=r.scale*r.scale;
        for(int v=0;v<r.scale;v++)for(int u=0;u<r.scale;u++){
            auto rgb=r.palette[r.pixels[(y*r.scale+v)*r.width+x*r.scale+u]];
            red+=rgb>>16;green+=(rgb>>8)&255;blue+=rgb&255;
        }
        map.setPixelColour(x,y,Colour::fromRGB(uint8_t(red/n),uint8_t(green/n),uint8_t(blue/n)));
    }
    return bitmap;
}
bool writeRug(const Rug& r,const File& path,bool csv){
    TemporaryFile tmp(path);
    {
        FileOutputStream out(tmp.getFile());
        if(!out.openedOk())return false;
        if(csv){
            StringArray colours;
            for(auto rgb:r.palette)colours.add("#"+String::toHexString(int(rgb)).paddedLeft('0',6).toUpperCase());
            std::string line;
            line.reserve(size_t(r.width)*8);
            for(int y=0;y<r.height;y++){
                line.clear();
                for(int x=0;x<r.width;x++){
                    line.append(colours[r.pixels[y*r.width+x]].toRawUTF8(),7);
                    line.push_back(x==r.width-1?'\n':',');
                }
                if(!out.write(line.data(),line.size()))return false;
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
    ComboBox cloth,rule,source[2],palette,scaleBox;
    Slider seed,branches;
    TextButton next{"Uusi kuvio"};
    TextButton load[2],png{"PNG"},csv{"CSV"};
    Slider knob[4];
    Label feedback;
    std::unique_ptr<State::ComboBoxAttachment> clothLink,ruleLink,sourceLink[2],paletteLink;
    std::unique_ptr<State::SliderAttachment> links[4],seedLink,branchLink;
    std::unique_ptr<FileChooser> dialog;
    Image carpet;
    std::shared_ptr<const Rug> rendered;
    const Colour ochre{0xffefb66e},turq{0xff71c8bf};
    void refresh(){
        inst.readPattern(image);
        int tint=std::clamp(int(inst.state.getRawParameterValue("palette")->load()),0,Rug::palettes-1);
        bool show=image.map>=0;
        rule.setEnabled(image.type==3||image.type==4);
        rule.setVisible(!show);palette.setVisible(show);
        for(auto* c:std::array<Component*,6>{&seed,&branches,&next,&png,&csv,&scaleBox})c->setEnabled(show);
        if(show&&(!rendered||Rug::index(rendered->style,rendered->seed,rendered->depth)!=image.map||rendered->colour!=tint)){
            rendered=std::make_shared<Rug>(image.type-5,(image.map/Rug::depths)%Rug::seeds,
                                           image.map%Rug::depths+1,tint);
            carpet=previewRug(*rendered);
            repaint();
        }else if(!show&&rendered){rendered.reset();repaint();}
    }
    void timerCallback()override{refresh();repaint(16,12,398,652);}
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
        auto r=rendered;if(!r)return;
        int scale=scaleBox.getSelectedId()==2?8:4;
        String suffix=asCSV?".csv":".png";
        String stem="Takanta-"+String(r->style+1)+"-"+String(r->seed+1)+"-"+String(r->depth)+"-"+String(r->colour+1)+"-"+String(384*scale);
        auto name=File::getSpecialLocation(File::userDocumentsDirectory).getChildFile(stem+suffix);
        dialog=std::make_unique<FileChooser>("Vie solmukartta",name,"*"+suffix);
        dialog->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles|
                             FileBrowserComponent::warnAboutOverwriting,
          [safe=Component::SafePointer<Panel>(this),asCSV,r,scale](const FileChooser& fc){
            auto f=fc.getResult();
            if(safe==nullptr||f==File{})return;
            bool ok=scale==r->scale?writeRug(*r,f,asCSV):
                writeRug(Rug(r->style,r->seed,r->depth,r->colour,scale),f,asCSV);
            safe->feedback.setText(ok?"Tallennettu  /  "+f.getFileName():String("Tallennus ei onnistunut"),dontSendNotification);
          });
    }
public:
    explicit Panel(Instrument& processor):AudioProcessorEditor(processor),inst(processor){
        setSize(884,684);
        addAndMakeVisible(cloth);addAndMakeVisible(rule);
        cloth.addItemList(cloths,1);rule.addItemList(rules,1);
        cloth.setBounds(438,254,230,34);
        rule.setBounds(684,254,171,34);
        addAndMakeVisible(palette);palette.setBounds(rule.getBounds());
        palette.addItemList(StringArray{"Matara","Pellava","Indigo","Petrooli","Kanerva"},1);
        paletteLink=std::make_unique<State::ComboBoxAttachment>(inst.state,"palette",palette);
        for(auto* k:{&seed,&branches}){
            addAndMakeVisible(*k);
            k->setSliderStyle(Slider::IncDecButtons);
            k->setTextBoxStyle(Slider::TextBoxLeft,false,43,29);
        }
        seed.setBounds(438,318,130,30);branches.setBounds(588,318,130,30);
        seedLink=std::make_unique<State::SliderAttachment>(inst.state,"seed",seed);
        branchLink=std::make_unique<State::SliderAttachment>(inst.state,"branches",branches);
        addAndMakeVisible(next);next.setBounds(738,318,117,30);
        next.onClick=[this]{
            int current=int(seed.getValue());
            inst.setPlain("seed",1+(current+Random::getSystemRandom().nextInt(Rug::seeds-1))%Rug::seeds);
            refresh();
        };
        addAndMakeVisible(scaleBox);
        scaleBox.addItem("1536 x 2432",1);scaleBox.addItem("3072 x 4864",2);
        scaleBox.setSelectedId(2);scaleBox.setBounds(438,621,190,34);
        clothLink=std::make_unique<State::ComboBoxAttachment>(inst.state,"cloth",cloth);
        ruleLink=std::make_unique<State::ComboBoxAttachment>(inst.state,"rule",rule);
        for(int i=0;i<2;i++){
            addAndMakeVisible(source[i]);addAndMakeVisible(load[i]);
            source[i].addItemList(sources,1);source[i].setBounds(438,92+61*i,293,33);
            source[i].setColour(ComboBox::textColourId,i?turq:ochre);
            sourceLink[i]=std::make_unique<State::ComboBoxAttachment>(inst.state,lanes[i],source[i]);
            load[i].setButtonText("Tuo WAV");load[i].setBounds(744,92+61*i,111,33);
            load[i].onClick=[this,i]{choose(i);};
        }
        const char* ids[]{"speed","depth","tail","level"};
        for(int i=0;i<4;i++){
            addAndMakeVisible(knob[i]);knob[i].setBounds(431,382+i*54,429,27);
            knob[i].setSliderStyle(Slider::LinearHorizontal);
            knob[i].setTextBoxStyle(Slider::TextBoxRight,false,64,26);
            knob[i].setColour(Slider::trackColourId,ochre);
            knob[i].setColour(Slider::thumbColourId,turq);
            links[i]=std::make_unique<State::SliderAttachment>(inst.state,ids[i],knob[i]);
            knob[i].setNumDecimalPlacesToDisplay(2);
        }
        addAndMakeVisible(feedback);feedback.setBounds(433,191,431,23);
        feedback.setColour(Label::textColourId,Colour(0xffb7bcc5));
        feedback.setText(String::fromUTF8("Oma WAV käyttää yhden jakson 16 osasäveltä."),dontSendNotification);
        addAndMakeVisible(png);addAndMakeVisible(csv);
        png.setBounds(644,621,98,34);csv.setBounds(757,621,98,34);
        png.onClick=[this]{exportMap(false);};csv.onClick=[this]{exportMap(true);};
        refresh();startTimerHz(30);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff161922));
        const int row=std::clamp(inst.row.load(),0,31);
        g.setColour(ochre);g.setFont(26.f);
        g.drawText(String::fromUTF8("T Ä K Ä N T Ä"),438,13,235,38,Justification::centredLeft);
        g.setFont(14.f);g.setColour(Colour(0xffb7bcc5));
        g.drawText("0.3.0",774,19,81,27,Justification::centredRight);
        g.drawText(rendered?String::fromUTF8("Solmukartta   /   16 väriä"):String::fromUTF8("Osasävelet   1 – 16"),22,15,236,25,Justification::centredLeft);
        g.drawText("Rivi "+String(row+1)+" / 32",262,15,144,25,Justification::centredRight);
        if(rendered)g.drawImageAt(carpet,22,50);
        else for(int y=0;y<32;y++)for(int x=0;x<16;x++){
            bool a=image.warp(y,x);
            g.setColour((a?ochre:turq).withAlpha(y==row?1.f:.74f));
            g.fillRoundedRectangle(float(22+x*24+(a?3:0)),float(50+y*19+(a?1:4)),a?18.f:23.f,a?17.f:11.f,2.f);
        }
        g.setColour(Colours::white);g.drawRect(20,50+19*row,388,19,1);
        g.setColour(ochre);g.drawText("LOIMI",438,65,235,22,Justification::centredLeft);
        g.setColour(turq);g.drawText("KUDE",438,127,235,22,Justification::centredLeft);
        g.setColour(Colours::white);
        g.drawText("Kuvio",438,228,176,22,Justification::centredLeft);
        g.drawText(rendered?String::fromUTF8("Värit"):String::fromUTF8("Sääntö"),684,228,170,22,Justification::centredLeft);
        g.setColour(rendered?ochre:Colour(0xff959ca5));
        g.drawText("Siemen",438,293,130,22,Justification::centredLeft);
        g.drawText("Haarat",588,293,130,22,Justification::centredLeft);
        g.setColour(Colours::white);
        const char* titles[]{"Nopeus (riviä/s)","Kontrasti","Häntä (s)","Taso"};
        for(int i=0;i<4;i++)g.drawText(String::fromUTF8(titles[i]),438,359+i*54,235,22,Justification::centredLeft);
        g.setColour(rendered?ochre:Colour(0xffb7bcc5));
        g.drawText(rendered?"Vie solmukartta":"Valitse mattokuvio vientiin",438,592,372,24,Justification::centredLeft);
    }
};
AudioProcessorEditor* Instrument::createEditor(){return new Panel(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Instrument;}
