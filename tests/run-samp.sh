#!/bin/bash
# Builds tests/chronotest.pwn against the includes of SA-MP and runs it on an isolated copy of a
# SA-MP 0.3.7 server with the freshly built Chrono.dll as a plugin: SAMP=<folder>
# PAWNCC=<pawncc.exe> run-samp.sh [timeout]. SAMP holds samp-server.exe and the includes in
# include/, and PLUGIN=<path> runs another build. The copy binds 127.0.0.1 on a free port and stops
# by itself or at the timeout. Git Bash.
set -u
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/.." && pwd)
samp="${SAMP:?set SAMP to the folder of a SA-MP server}"
pawncc="${PAWNCC:?set PAWNCC to pawncc.exe}"
limit="${1:-60}"
plugin="${PLUGIN:-$root/build/Release/Chrono.dll}"
run="$TEMP/chrono-samp-test"

case "$run" in
    */chrono-samp-test) ;;
    *) echo "BAD RUN DIR"; exit 1 ;;
esac

rm -rf "$run"
mkdir -p "$run/plugins" "$run/gamemodes" "$run/filterscripts" "$run/scriptfiles/chrono"
cp "$samp/samp-server.exe" "$run/" || exit 1
cp "$plugin" "$run/plugins/Chrono.dll" || { echo "NO PLUGIN"; exit 1; }
printf 'time_zone Europe/London\n' > "$run/scriptfiles/chrono/config.cfg"

"$pawncc" "$(cygpath -w "$here/chronotest.pwn")" SAMP_TEST=1 "-i$(cygpath -w "$root/include")" "-i$(cygpath -w "$samp/include")" "-;+" "-(+" "-d2" "-o$(cygpath -w "$run/gamemodes/chronotest.amx")" > "$run/build.txt" 2>&1
[ -f "$run/gamemodes/chronotest.amx" ] || { echo "COMPILE FAILED"; grep -i "error\|warning" "$run/build.txt" | head -20; exit 1; }
grep -i "warning" "$run/build.txt" | head -20

port=$(powershell -NoProfile -Command '$u=[Net.Sockets.UdpClient]::new(0);$u.Client.LocalEndPoint.Port;$u.Close()' | tr -d '\r')
cat > "$run/server.cfg" <<EOF
echo Executing Server Config...
lanmode 0
rcon_password chrono-samp-test-local-only
maxplayers 2
port $port
bind 127.0.0.1
hostname chrono samp test
gamemode0 chronotest 1
filterscripts
announce 0
query 0
plugins Chrono.dll
EOF

cd "$run" && timeout "$limit" ./samp-server.exe > stdout.txt 2>&1
grep -a "Chrono\|chronotest\|rror" "$run/server_log.txt"
