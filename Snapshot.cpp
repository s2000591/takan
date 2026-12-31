#include "Plugin.cpp"
int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    Instrument proc;
    proc.prepareToPlay(48000,480);
    proc.setPlain("cloth",5);proc.setPlain("rule",0);
    loom::Spectrum bins{};bins[3]=.75f;bins[0]=1;
    proc.install(0,bins);proc.setPlain("weft",loom::Whisper);
    juce::MemoryBlock state;proc.getStateInformation(state);
    proc.setPlain("warp",loom::Saw);proc.setPlain("weft",loom::Square);
    proc.setStateInformation(state.getData(),int(state.getSize()));
    juce::AudioBuffer<float> data(2,480);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1,60,0.75f),0);
    proc.processBlock(data,midi);
    if(proc.synth.patches[0].type!=loom::Custom||proc.synth.patches[1].type!=loom::Whisper||
       proc.synth.patches[0].gains[3]!=.75f||!proc.synth.pattern.designMap)return 3;
    proc.setPlain("warp",loom::Strings);proc.setPlain("weft",loom::Breath);
    for(int i=0;i<440;i++)proc.processBlock(data,midi);
    if(data.getMagnitude(0,480)<.00001f)return 4;
    std::unique_ptr<juce::AudioProcessorEditor> panel(proc.createEditor());
    if(!panel)return 1;
    auto image=panel->createComponentSnapshot(panel->getLocalBounds(),true,1.5f);
    auto dir=juce::File::getCurrentWorkingDirectory();
    if(!writeRug(loom::rug(0),dir.getChildFile("Medaljonki.png"),false)||
       !writeRug(loom::rug(0),dir.getChildFile("Medaljonki.csv"),true))return 5;
    auto dest=dir.getChildFile("Takanta.png");
    dest.deleteFile();juce::FileOutputStream stream(dest);
    return stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image,stream)?0:2;
}
