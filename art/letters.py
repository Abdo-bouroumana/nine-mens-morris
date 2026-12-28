"""Draws every word of the game with the Almendra font, using Microsoft Edge, and
turns it into shapes that scene.c can carve into the wood. Needs numpy, Pillow,
scipy and an internet connection for the font. Writes the txt folder."""
import subprocess, pathlib, struct, numpy as np
from PIL import Image
from scipy import ndimage as nd

HERE = pathlib.Path(__file__).resolve().parent
EDGE = r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
WORDS = {'title': "Nine Men's Morris", 'play': 'Play', 'rules': 'Rules', 'quit': 'Quit', 'morris': 'Morris',
         'two': 'Two Players', 'computer': 'Computer', 'back': 'Back', 'easy': 'Easy', 'medium': 'Medium', 'hard': 'Hard',
         'p1': 'Player 1', 'p2': 'Player 2', 'menu': 'Menu', 'rules2': 'Rules',
         'win1': 'Player 1 wins', 'win2': 'Player 2 wins', 'winc': 'Computer wins', 'draw': 'A draw'}
FONT = '<!doctype html><meta charset=utf-8><link rel=stylesheet href="https://fonts.googleapis.com/css2?family=Almendra:wght@400;700&display=block">'

def shot(html, name, w, h):
    (HERE / f'txt/{name}.html').write_text(html, encoding='utf-8')
    subprocess.run([EDGE, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run', f'--user-data-dir={HERE / "txt/edge"}',
                    f'--window-size={w},{h}', '--virtual-time-budget=9000', f'--screenshot={HERE}/txt/{name}.png',
                    (HERE / f'txt/{name}.html').as_uri()], capture_output=True, timeout=90)
    return np.asarray(Image.open(HERE / f'txt/{name}.png').convert('RGB')).astype(np.float32) / 255

def save(a, name, smooth=.8):
    d = nd.gaussian_filter(nd.distance_transform_edt(a > .5) - nd.distance_transform_edt(a <= .5), smooth).astype(np.float32)
    (HERE / f'txt/b_{name}.sdf').write_bytes(struct.pack('ii', d.shape[1], d.shape[0]) + d.tobytes())

(HERE / 'txt').mkdir(exist_ok=True)
im = shot(FONT + '<style>body{margin:0;background:#000;color:#fff}div{height:420px;font:700 260px/420px Almendra;white-space:nowrap;padding-left:60px}</style>'
          + ''.join(f'<div>{t}</div>' for t in WORDS.values()), 'words', 2600, 420 * len(WORDS))[..., 0]
for i, name in enumerate(WORDS):
    a = im[i * 420:(i + 1) * 420]
    ys, xs = np.where(a > .5)
    save(np.pad(a[ys.min():ys.max() + 1, xs.min():xs.max() + 1], 24), name)

rules='''<style>body{margin:0;background:#000;width:2160px;height:1400px;color:#0f0;font:400 64px/78px Almendra}h1{color:#f00;font:700 128px/140px Almendra;text-align:center;margin:0;padding-top:58px}
.c{display:flex;gap:90px;padding:20px 120px 0}.c>div{flex:1}h2{color:#f00;font:700 78px/92px Almendra;margin:26px 0 2px}p{margin:0 0 10px}.f{text-align:center;color:#f00;font:700 50px/60px Almendra;position:absolute;left:0;right:0;top:1296px}</style>
<h1>The Rules</h1><div class=c><div><h2>Mills</h2><p>Three of your pieces in a row on a line make a mill. Each mill you close lets you take one enemy piece.</p><h2>Placing</h2><p>Take turns putting your nine pieces on any empty point.</p><h2>Moving</h2><p>Then slide one piece along a line to an empty point next to it.</p></div>
<div><h2>Flying</h2><p>With only three pieces left, you can move to any empty point.</p><h2>Captures</h2><p>A piece in a mill is safe, unless all enemy pieces are in mills.</p><h2>Winning</h2><p>Leave your enemy with two pieces, or with no move. After 50 moves without a capture, it is a draw.</p></div></div><div class=f>Click to close</div>'''

im = shot(FONT + rules, 'page', 2160, 1400)
save(im[..., 1], 'ink', .6)
save(im[..., 0], 'red', .6)
