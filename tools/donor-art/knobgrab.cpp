/* knob filmstrip grabber: renders the editor at 33 parameter positions, lists knob-like components */
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cxxabi.h>
#include <fstream>
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter();
static std::string dem(const char *n){int s=0;char*r=abi::__cxa_demangle(n,0,0,&s);std::string o=r?r:n;free(r);return o;}
static void walk(juce::Component*c, juce::Component*root, std::ofstream&f){
  for(auto*k:c->getChildren()){ if(!k->isVisible())continue;
    auto b=root->getLocalArea(k,k->getLocalBounds());
    f<<dem(typeid(*k).name())<<"\t"<<b.getX()<<"\t"<<b.getY()<<"\t"<<b.getWidth()<<"\t"<<b.getHeight()<<"\n";
    walk(k,root,f);} }
int main(int argc,char**argv){
  juce::ScopedJuceInitialiser_GUI gui;
  juce::String out=argc>1?argv[1]:"kg"; float sc=argc>2?(float)atof(argv[2]):2.0f; int N=argc>3?atoi(argv[3]):33;
  std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
  p->setPlayConfigDetails(0,2,48000.0,512); p->prepareToPlay(48000.0,512);
  std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
  if(argc>4) ed->setSize(atoi(argv[4]),atoi(argv[5]));
  auto pump=[&]{ for(int i=0;i<6;i++){ juce::MessageManager::getInstance()->runDispatchLoopUntil(40);} };
  pump();
  {std::ofstream f((out+"_list.txt").toStdString()); f<<"EDITOR\t0\t0\t"<<ed->getWidth()<<"\t"<<ed->getHeight()<<"\n"; walk(ed.get(),ed.get(),f);}
  for(int fr=0;fr<N;fr++){ float v=(float)fr/(float)(N-1);
    for(auto*pp:p->getParameters()) if(pp->getNumSteps()>12) pp->setValueNotifyingHost(v);
    pump(); ed->repaint();
    auto img=ed->createComponentSnapshot(ed->getLocalBounds(),true,sc);
    juce::File fl(juce::File::getCurrentWorkingDirectory().getChildFile(out+juce::String::formatted("_%02d.png",fr)));
    fl.deleteFile(); juce::FileOutputStream os(fl); juce::PNGImageFormat().writeImageToStream(img,os);
    printf("%d\n",fr); fflush(stdout);}
  { std::function<void(juce::Component*)> hide=[&](juce::Component*c){ for(auto*k:c->getChildren()){ if(k->getNumChildComponents()==0) k->setVisible(false); else hide(k);} };
    hide(ed.get()); pump();
    auto img=ed->createComponentSnapshot(ed->getLocalBounds(),true,sc);
    juce::File fl(juce::File::getCurrentWorkingDirectory().getChildFile(out+"_bare.png")); fl.deleteFile(); juce::FileOutputStream os(fl); juce::PNGImageFormat().writeImageToStream(img,os); }
  ed.reset(); p.reset(); return 0; }
