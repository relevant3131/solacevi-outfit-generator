#!/usr/bin/env python3
"""The page's pictures.   pictures.py FRAMES LOGO SORA_FOLDER OUT
FRAMES: the menu with this add-on in it, as the menu's own test draws it, at 3840x2160 (NAME.png). LOGO: SolaceVI's banner. SORA_FOLDER: its lettering."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont
frames, logo, sora, out = (Path(a) for a in sys.argv[1:5])
font = lambda px, bold=True: ImageFont.truetype(str(sora / ("Sora-Bold.ttf" if bold else "Sora-Medium.ttf")), px)
menu = lambda name, tall=2155: Image.open(frames / f"{name}.png").convert("RGB").crop((20, 24, 1222, tall))  # the menu's side of the screen

for name, to in (("m-1-front", "front"), ("m3-fit", "vibe"), ("m5-saved", "saved"), ("m8-paste", "paste"), ("m4-lock", "lock"), ("m10-match-jason", "match")):
    im = menu(name)
    page = Image.new("RGB", (im.width, im.height + 60), (22, 10, 44)); page.paste(im, (0, 0))
    ImageDraw.Draw(page).text((page.width // 2, im.height + 30), "Preview, drawn outside the game", font=font(26, False), fill=(190, 172, 232), anchor="mm")
    page.resize((page.width * 3 // 4, page.height * 3 // 4), Image.LANCZOS).save(out / f"menu-{to}.png", optimize=True)

W, H = 1800, 900
im = Image.open(logo).convert("RGB")
k = max(W / im.width, H / im.height)
im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
back = im.filter(ImageFilter.GaussianBlur(90)).crop(((im.width - W) // 2, (im.height - H) // 2, (im.width + W) // 2, (im.height + H) // 2))
im = Image.blend(back, Image.new("RGB", (W, H), (20, 6, 40)), .35)
name = Image.open(logo).convert("RGB")
lw = 860; lh = round(name.height * lw / name.width)
small = name.resize((lw, lh), Image.LANCZOS)
mask = Image.new("L", (lw, lh), 0)
ImageDraw.Draw(mask).rectangle([60, 40, lw - 60, lh - 40], fill=255)
im.paste(small, (60, 20), mask.filter(ImageFilter.GaussianBlur(26)))
d = ImageDraw.Draw(im)
d.text((112, 465), "Outfit Generator", font=font(84), fill=(255, 255, 255), anchor="lm")
d.text((114, 555), "Type a vibe or paste clothes. Get a fit.", font=font(36, False), fill=(224, 210, 255), anchor="lm")
d.text((114, 610), "Right in your SolaceVI menu, under Add-ons.", font=font(36, False), fill=(224, 210, 255), anchor="lm")
d.text((114, 722), "Requires", font=font(25), fill=(190, 140, 255), anchor="lm")
d.text((114, 762), "SolaceVI : Ped Creator - Create Your OWN Ped and SHARE", font=font(27, False), fill=(240, 232, 255), anchor="lm")
card = Image.open(frames / "m3-fit.png").convert("RGB").crop((80, 80, 1200, 2080)); ch = H - 90; card = card.resize((round(card.width * ch / card.height), ch), Image.LANCZOS)
m = Image.new("L", card.size, 0); ImageDraw.Draw(m).rounded_rectangle([1, 1, card.width - 2, card.height - 2], 12, fill=255)
im.paste(card, (W - card.width - 80, 28), m)
d.text((W - 80 - card.width // 2, H - 32), "Preview, drawn outside the game", font=font(20, False), fill=(170, 150, 215), anchor="mm")
im.save(out / "banner.png", optimize=True)
