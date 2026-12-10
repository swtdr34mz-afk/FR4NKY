# grab.sh BUILD_NAME OUT_NAME
B=/home/claude/kgb/$1; O=/home/claude/kgo/$2; mkdir -p $O; cd $B && cmake --build . --target KnobGrab -j1 >/dev/null 2>&1
exe=$(find $B -name KnobGrab -type f -perm -u+x | head -1)
cd $O && rm -f f_* && timeout 1500 $exe f ${S:-2} 33 >/dev/null 2>&1; echo "$2 grabbed $(ls $O | wc -l)" >> /home/claude/kgb/grabstatus
