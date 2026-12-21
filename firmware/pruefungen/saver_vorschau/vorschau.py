"""Baut die PC-Vorschau des Bildschirmschoners: uv run --with pillow python vorschau.py [Zielordner]
Schreibt saver.gif (laeuft), saver_stop.gif (Stopp) und saver_bogen.png (Einzelbilder) in den Zielordner."""
import glob, os, subprocess, sys
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__)); out = sys.argv[1] if len(sys.argv) > 1 else here
os.chdir(here)
with open('music_studio_icons.h', 'w', newline='\n') as f:  # Ersatz fuer die von ufbt erzeugte Datei
    f.write('#pragma once\n#include <gui/canvas.h>\n')
    for p in sorted(glob.glob('../../flipper_music_app_v2_1/images/*.png')):
        im = Image.open(p).convert('1'); w, h = im.size
        px = ''.join('.' if im.getpixel((x, y)) else '#' for y in range(h) for x in range(w))
        f.write(f'static const Icon I_{os.path.basename(p)[:-4]} = {{{w}, {h}, "{px}"}};\n')
exe = os.path.join(out, 'vorschau.exe')
subprocess.run(['uvx', '--from', 'ziglang', 'python', '-m', 'ziglang', 'cc', '-O2', '-Wall', '-I.', 'vorschau.c', '-o', exe], check=True)
def frames(play, ms):
    d = subprocess.run([exe, str(play), str(ms)], stdout=subprocess.PIPE, check=True).stdout
    for i in range(0, len(d), 8192):
        im = Image.new('P', (128, 64)); im.putpalette([255, 140, 0, 0, 0, 0]); im.putdata(d[i:i + 8192])
        yield im
def gif(fr, name):
    big = [f.resize((512, 256), Image.NEAREST) for f in fr]
    big[0].save(os.path.join(out, name), save_all=True, append_images=big[1:], duration=80, loop=0)
run = list(frames(1, 32000)); stop = list(frames(0, 5400))
gif(run, 'saver.gif'); gif(stop, 'saver_stop.gif')
pick = [int(a) for a in sys.argv[2].split(',')] if len(sys.argv) > 2 else [1000, 2500, 4100, 5000, 7000, 9000, 10500, 11300, 12000, 15000, 17500]
sheet = [run[ms // 80] for ms in pick] + [stop[40]]
b = Image.new('RGB', (3 * 520, (len(sheet) + 2) // 3 * 264), 'white')
for i, f in enumerate(sheet): b.paste(f.convert('RGB').resize((512, 256), Image.NEAREST), (i % 3 * 520, i // 3 * 264))
b.save(os.path.join(out, 'saver_bogen.png'))
