import sys,re
fn,t=sys.argv[1],sys.argv[2]
s=open(fn).read()
if "KnobGrab" in s: sys.exit()
i=s.index(f"juce_add_console_app({t} "); 
j=s.index("juce::juce_recommended_config_flags)",i)+len("juce::juce_recommended_config_flags)")
blk=s[i:j].replace(t,"KnobGrab").replace("render.cpp","/home/claude/kg/knobgrab.cpp",1).replace("JUCE_MODAL_LOOPS_PERMITTED=0","JUCE_MODAL_LOOPS_PERMITTED=1")
open(fn,"w").write(s+"\n"+blk+"\n")
