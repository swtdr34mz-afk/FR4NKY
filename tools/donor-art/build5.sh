export CXXFLAGS="-DJUCE_USE_XRANDR=0 -DJUCE_USE_XINERAMA=0 -DJUCE_USE_XCURSOR=0 -DJUCE_USE_XRENDER=0 -DJUCE_ALSA=0 -DJUCE_JACK=0 -DJUCE_USE_CURL=0 -DJUCE_WEB_BROWSER=0"
for spec in "$@"; do src=${spec%%:*}; rest=${spec#*:}; pre=${rest%%:*}; n=${rest##*:}; L=/home/claude/kgb/$n.log
 cmake -S $src -B /home/claude/kgb/$n -DCMAKE_BUILD_TYPE=Release -D${pre}_JUCE_DIR=/home/claude/JUCE -D${pre}_SNAPSHOT=ON -DDROHNE_SNAPSHOT=ON -DFKST_SNAPSHOT=ON > $L 2>&1 && cmake --build /home/claude/kgb/$n --target KnobGrab -j2 >> $L 2>&1; echo "$n done $?" >> /home/claude/kgb/status
 S=3 bash /home/claude/kg/grab.sh $n $n; done
