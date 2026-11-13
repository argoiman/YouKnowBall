"""Build YouKnowBall dengan GCC UCRT64 dan SDK SFML 2.4.2 yang kompatibel."""
import os
from pathlib import Path
import re
import shutil
import subprocess

ROOT = Path(__file__).resolve().parent
COMPILER = Path(os.environ.get('CXX', 'C:/msys64/ucrt64/bin/g++.exe'))
if not os.environ.get('SFML_ROOT'):
    raise SystemExit('Tetapkan SFML_ROOT ke folder SDK SFML 2.4.2 untuk GCC UCRT64.')
SFML = Path(os.environ['SFML_ROOT']).resolve()
config = (SFML / 'include/SFML/Config.hpp').read_text()
for name, value in [('MAJOR', 2), ('MINOR', 4), ('PATCH', 2)]:
    if not re.search(r'#define\s+SFML_VERSION_' + name + r'\s+' + str(value) + r'\b', config):
        raise SystemExit('SDK harus SFML 2.4.2.')
OUT = ROOT / 'build'
OUT.mkdir(exist_ok=True)
env = os.environ.copy()
env['PATH'] = str(COMPILER.parent) + os.pathsep + env.get('PATH', '')
sources = ['Ball.cpp', 'Table.cpp', 'Cue.cpp', 'ScreenManager.cpp', 'GameApp.cpp', 'main.cpp']
command = [str(COMPILER), '-std=c++14', '-Wall', '-Wextra', '-Wpedantic', '-I' + str(ROOT / 'include'), '-I' + str(SFML / 'include'), '-L' + str(SFML / 'lib')]
command += [str(ROOT / 'src' / name) for name in sources]
command += ['-o', str(OUT / 'YouKnowBall.exe'), '-lsfml-graphics', '-lsfml-window', '-lsfml-system']
subprocess.run(command, cwd=ROOT, env=env, check=True)
# Salin hanya dependency non-sistem yang diimpor executable dan DLL-nya.
objdump = COMPILER.parent / 'objdump.exe'
pending = [OUT / 'YouKnowBall.exe']
seen = set()
while pending:
    binary = pending.pop()
    result = subprocess.run([str(objdump), '-p', str(binary)], capture_output=True, text=True, env=env, check=True)
    for name in re.findall(r'DLL Name:\s*(\S+)', result.stdout):
        key = name.lower()
        if key in seen:
            continue
        seen.add(key)
        match = next((folder / name for folder in [SFML / 'bin', COMPILER.parent] if (folder / name).is_file()), None)
        if match:
            target = OUT / name
            shutil.copy2(match, target)
            pending.append(target)
        elif not (key.startswith(('api-ms-', 'ext-ms-')) or (Path(os.environ['WINDIR']) / 'System32' / name).exists()):
            raise SystemExit('DLL tidak ditemukan: ' + name)
for folder in ['balls', 'fonts']:
    shutil.copytree(ROOT / 'assets' / folder, OUT / 'assets' / folder, dirs_exist_ok=True)
if (ROOT / 'licenses').exists():
    shutil.copytree(ROOT / 'licenses', OUT / 'licenses', dirs_exist_ok=True)
print('Build selesai: ' + str(OUT / 'YouKnowBall.exe'))
