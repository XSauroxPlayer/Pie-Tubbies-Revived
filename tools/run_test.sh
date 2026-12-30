#!/bin/bash
# tools/run_test.sh <name> <seconds> <shot every> <debug 0|1> "<actions>"   (Git Bash)
# Runs a copy of game/ on a hidden desktop, contained, muted and below normal priority, so several runs can go in parallel.
# Actions and verbs: see tools/deskrun.c. Screenshots and log in scratch/shots/<name>, game log in scratch/run/<name>.
# GAME=<folder>: another game folder. NOSOUND=2: real sound devices, nothing heard. KEEP=1: keep settings and scores of the last run.
# INI="[Window]\nZoom=200\n": other settings.
cd "$(dirname "$0")/.." || exit 1
if [ ! -f scratch/bin/deskrun.exe ]; then
    mkdir -p scratch/bin
    printf '@call "%%~1" >nul\r\n@cd /d "%%~dp0"\r\n@cl /nologo /O2 /D_CRT_SECURE_NO_WARNINGS ..\\..\\tools\\deskrun.c /link user32.lib gdi32.lib advapi32.lib shlwapi.lib\r\n' > scratch/bin/build.bat
    echo "build it first: scratch\\bin\\build.bat \"<path of vcvars32.bat>\""; exit 1
fi
root="$(pwd -W)"; root="${root//\//\\}"; run="scratch/run/$1"
[ "$KEEP" = 1 ] || rm -rf "$run"
mkdir -p "$run/ext_temp" "scratch/shots/$1"; rm -f "scratch/shots/$1"/*
for f in "Pie Tubbies.exe" cncs232.dll Tubbies.html winmm.dll; do cp "${GAME:-game}/$f" "$run/"; done
[ "$KEEP" = 1 ] || cp wrapper/PieTubbies.ini "$run/"
[ -n "$INI" ] && printf "$INI" > "$run/PieTubbies.ini"
icacls "${run//\//\\}" //setintegritylevel "(OI)(CI)L" //T >/dev/null
export TEMP="$root\\scratch\\run\\$1\\ext_temp" DESKRUN_DEBUG=$4 DESKRUN_ACTIONS="$5"; export TMP="$TEMP"
export PIETUB_LOG_LEVEL=2 PIETUB_NOSOUND=${NOSOUND:-1} PIETUB_NOHELP=1 PIETUB_TESTMOUSE=1
powershell -NoProfile -Command '(Get-Process -Id $PID).PriorityClass="BelowNormal"; & "scratch\bin\deskrun.exe" '"$2 $3 '$root\\scratch\\shots\\$1' '$root\\scratch\\run\\$1\\Pie Tubbies.exe'" > "scratch/shots/$1/log.txt" 2>&1
grep 'exited\|still running' "scratch/shots/$1/log.txt"
