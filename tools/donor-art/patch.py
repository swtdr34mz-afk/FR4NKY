import re,sys
fn,shot=sys.argv[1],sys.argv[2]
s=open(fn).read()
i=s.index(f"juce_add_console_app({shot} ")
j=s.index("endif()",i)
blk=s[i:j]
nb=blk.replace(shot,"KnobGrab").replace("tools/snapshot.cpp","/home/claude/kg/knobgrab.cpp")
nb=nb.replace("JUCE_STANDALONE_APPLICATION=1","JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1")
if "KnobGrab" not in s: s=s[:j]+nb+s[j:]
open(fn,"w").write(s)
print(nb)
