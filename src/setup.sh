set -eu
Z=${ZIG:-zig}
"$Z" rc /fo setup.res setup.rc
"$Z" cc -target x86_64-windows-gnu -Os -Wall -Wextra -Werror -s -Wl,--subsystem,windows setup.c setup.res -o ../VodkaPlayers-Setup-1.1-rc.1.exe -luser32 -lole32 -lshell32 -ladvapi32
