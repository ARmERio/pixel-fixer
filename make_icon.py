from PIL import Image, ImageDraw, ImageFont
import random

W, H = 256, 256
img = Image.new("RGB", (W, H), (10, 10, 10))
draw = ImageDraw.Draw(img)

# Цветная сетка 32x32
block = 32
random.seed(42)  # фиксированный seed для стабильной картинки
for y in range(0, H, block):
    for x in range(0, W, block):
        r = random.randint(80, 255)
        g = random.randint(80, 255)
        b = random.randint(80, 255)
        draw.rectangle([x, y, x + block - 1, y + block - 1], fill=(r, g, b))

# Шрифт
try:
    font_big = ImageFont.truetype("arialbd.ttf", 44)  # жирный Arial
except:
    try:
        font_big = ImageFont.truetype("arial.ttf", 44)
    except:
        font_big = ImageFont.load_default()

# Текст
line1 = "PIXEL"
line2 = "FIXER"

# Получаем размеры текста
bbox1 = draw.textbbox((0, 0), line1, font=font_big)
bbox2 = draw.textbbox((0, 0), line2, font=font_big)
w1, h1 = bbox1[2] - bbox1[0], bbox1[3] - bbox1[1]
w2, h2 = bbox2[2] - bbox2[0], bbox2[3] - bbox2[1]
total_h = h1 + h2 + 8
max_w = max(w1, w2)

# Центрируем блок
cx, cy = W // 2, H // 2
pad_x, pad_y = 24, 18
box = [
    cx - max_w // 2 - pad_x,
    cy - total_h // 2 - pad_y,
    cx + max_w // 2 + pad_x,
    cy + total_h // 2 + pad_y,
]

# Тёмная плашка (скруглённая)
draw.rounded_rectangle(box, radius=14, fill=(0, 0, 0))

# Рисуем текст по центру
y1 = cy - total_h // 2
x1 = cx - w1 // 2 - bbox1[0]
draw.text((x1, y1 - bbox1[1]), line1, fill=(255, 255, 255), font=font_big)

y2 = y1 + h1 + 8
x2 = cx - w2 // 2 - bbox2[0]
draw.text((x2, y2 - bbox2[1]), line2, fill=(255, 255, 255), font=font_big)

img.save("icon.png")
print("icon.png updated")