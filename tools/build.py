"""Builds game/ from the original installer and our DLL (run build.bat first).

usage: python tools/build.py [output folder]
Settings and scores already in the folder are kept.
"""
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIGINAL = {'Pie Tubbies.exe': 473523, 'cncs232.dll': 281088, 'Tubbies.html': 6364}   # not the uninstaller


def main():
    game = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(ROOT, 'game')
    extracted = os.path.join(ROOT, 'extracted')
    subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'extract.py')], check=True, stdout=subprocess.DEVNULL)
    os.makedirs(game, exist_ok=True)
    for name, size in ORIGINAL.items():
        source = os.path.join(extracted, name)
        if os.path.getsize(source) != size:
            sys.exit(f'{name}: unexpected size')
        shutil.copyfile(source, os.path.join(game, name))
    shutil.copyfile(os.path.join(ROOT, 'wrapper', 'bin', 'winmm.dll'), os.path.join(game, 'winmm.dll'))
    ini = os.path.join(game, 'PieTubbies.ini')
    if not os.path.exists(ini):
        shutil.copyfile(os.path.join(ROOT, 'wrapper', 'PieTubbies.ini'), ini)
    print('ready:', ', '.join(sorted(os.listdir(game))))


if __name__ == '__main__':
    main()
