import sys, struct
from PIL import Image, ImageDraw
src, dst = sys.argv[1], sys.argv[2]
raw = open(src, 'rb').read()
img = Image.new('RGB', (466, 466))
px = img.load()
for i in range(466 * 466):
    v = raw[2 * i] | raw[2 * i + 1] << 8
    px[i % 466, i // 466] = ((v >> 11) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31)
# 圓形玻璃以外塗成灰色，超出去的東西一眼看得到
mask = Image.new('L', (466, 466), 0); ImageDraw.Draw(mask).ellipse((0, 0, 465, 465), fill=255)
bg = Image.new('RGB', (466, 466), (70, 70, 78)); bg.paste(img, (0, 0), mask)
# 有沒有畫到圓外
out = sum(1 for y in range(466) for x in range(466) if mask.getpixel((x, y)) == 0 and px[x, y] != (0, 0, 0))
bg.save(dst); print(dst.split('/')[-1], 'pixels outside the glass:', out)
