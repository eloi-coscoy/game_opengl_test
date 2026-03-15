#!/usr/bin/bash

timestamp=$(date +%s)

libs="-luser32 -lopengl32 -lgdi32 -lole32"
warnings="-Wno-writable-strings -Wno-format-security -Wno-deprecated-declarations -Wno-switch"
includes=$(find . -name '*.h' -exec dirname {} \; | uniq | sed 's/^\.\///' | awk '{print "-I"$0}')
src=$(find . -not -path './src/engine/win32/*' -not -path './src/engine/linux/*' -not -name 'game.cpp' -name '*.cpp'| sed 's/^\.\///')
src2=$(find . -not -path './src/engine/win32/*' -not -path './src/engine/linux/*' -not -name 'main.cpp' -name '*.cpp'| sed 's/^\.\///')

if [[ $(uname) =~ MINGW64   ]]; then 
    platform='src/engine/win32/win32_platform.cpp'
    plat="windows"
else
    platform='src/engine/linux/linux_platform.cpp'
    plat="linux"
fi

ps -W | grep elowaaah.exe | grep -v grep > /dev/null
if [ $? -eq 0 ]; then
    echo "elowaah.exe is running!!"
else
    clang++ -g $includes $platform $src -o elowaaah.exe $libs $warnings
fi

rm -f game_* #remove old game_* files

clang++ -g $includes $platform $src2 -shared -o game_$timestamp.dll $libs $warnings
mv game_$timestamp.dll game.dll