#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
using namespace juce;
int main(int argc,char** argv){
 ScopedJuceInitialiser_GUI gui;VST3PluginFormat format;OwnedArray<PluginDescription> found;
 format.findAllTypesForFile(found,argv[1]);if(found.size()!=1)return 1;
 String error;auto plug=format.createInstanceFromDescription(*found[0],48000,512,error);
 if(!plug){std::cerr<<error;return 2;}
 plug->prepareToPlay(48000,512);
 std::unique_ptr<AudioProcessorEditor> ed(plug->createEditorIfNeeded());if(!ed)return 3;
 AudioBuffer<float> audio(2,512);audio.clear();MidiBuffer midi;
 midi.addEvent(MidiMessage::noteOn(1,36,(uint8)100),0);plug->processBlock(audio,midi);
 std::cout<<plug->getName()<<" editor "<<ed->getWidth()<<" x "<<ed->getHeight()<<" MIDI events "<<midi.getNumEvents()<<" peak "<<audio.getMagnitude(0,512)<<std::endl;
 int code=midi.getNumEvents()==5&&audio.getMagnitude(0,512)>0?0:4;
 ed.reset();plug->releaseResources();return code;
}
