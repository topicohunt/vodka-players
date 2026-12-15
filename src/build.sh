set -eu
Z=${ZIG:-zig}
"$Z" rc /fo picker.res picker.rc
"$Z" rc /fo plugin.res plugin.rc
"$Z" cc -target x86_64-windows-gnu -Os -Wall -Wextra -Werror -s -Wl,--subsystem,windows players.c diagnostics.c title.c icon_watch.c picker.res -o ../VodkaPlayers.exe -luser32 -lgdi32 -lshell32 -lgdiplus -lxinput9_1_0 -ladvapi32
"$Z" cc -target x86_64-windows-gnu -Os -Wall -Wextra -Werror -s -shared pause.c plugin.res -o ../VodkaPlayers.asi -luser32 -lgdi32 -lxinput9_1_0
