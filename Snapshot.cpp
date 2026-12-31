#include "Plugin.cpp"
int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    Instrument proc;
    proc.prepareToPlay(48000,480);
    juce::AudioBuffer<float> data(2,480);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1,60,0.75f),0);
    for(int i=0;i<440;i++)proc.processBlock(data,midi);
    std::unique_ptr<juce::AudioProcessorEditor> panel(proc.createEditor());
    if(!panel)return 1;
    auto image=panel->createComponentSnapshot(panel->getLocalBounds(),true,2.0f);
    auto dest=juce::File::getCurrentWorkingDirectory().getChildFile("Takanta.png");
    dest.deleteFile();
    juce::FileOutputStream stream(dest);
    return stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image,stream)?0:2;
}
