"""Buat sprite bola transparan tanpa mengubah radius permainan."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import math

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'assets/balls'
OUT.mkdir(exist_ok=True)
SIZE, SCALE = 128, 4
CENTER, RADIUS = 64, 56
COLORS = [(244,243,233),(236,181,20),(28,88,178),(193,35,42),
          (102,49,145),(228,94,22),(24,116,66),(123,35,42),(25,29,34)]
FONT = ROOT / 'assets/fonts/SourceSans3-Bold.ttf'
for number in range(16):
    image = Image.new('RGBA', (SIZE*SCALE, SIZE*SCALE))
    px = image.load()
    base = COLORS[number if number <= 8 else number-8]
    for y in range(SIZE*SCALE):
        for x in range(SIZE*SCALE):
            dx = ((x+.5)/SCALE-CENTER)/RADIUS
            dy = ((y+.5)/SCALE-CENTER)/RADIUS
            rr = dx*dx+dy*dy
            if rr > 1: continue
            color = (250,249,241) if number >= 9 and abs(dy) > .48 else base
            # Outline berada di dalam siluet; tidak ada shadow luar.
            shade = .98-.025*dy
            if rr > .94**2:
                color = (42,46,44)
                shade = 1.0
            rgb = tuple(round(min(255,c*shade)) for c in color)
            px[x,y] = (*rgb,255)
    draw = ImageDraw.Draw(image)
    if number:
        # Label kontras tinggi; highlight tidak melintasi angka.
        cx,cy=CENTER*SCALE,CENTER*SCALE
        patch=35*SCALE
        draw.ellipse((cx-patch,cy-patch,cx+patch,cy+patch),fill=(255,254,247,255))
        font=ImageFont.truetype(str(FONT),(70 if number<10 else 64)*SCALE)
        label=str(number);box=draw.textbbox((0,0),label,font=font)
        draw.text((cx-(box[2]-box[0])/2-box[0],cy-(box[3]-box[1])/2-box[1]),label,font=font,fill=(15,20,24,255))
    image = image.resize((SIZE,SIZE),Image.Resampling.LANCZOS)
    # Hilangkan ringing Lanczos di luar tepi antialias satu piksel sumber.
    for y in range(SIZE):
        for x in range(SIZE):
            if math.hypot(x+.5-CENTER,y+.5-CENTER) > RADIUS+1:
                image.putpixel((x,y),(0,0,0,0))
    image.save(OUT/f'ball_{number:02}.png',optimize=True)
print('16 sprites generated: 128x128 RGBA; sphere diameter112 source pixels')
