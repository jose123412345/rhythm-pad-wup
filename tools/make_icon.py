# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
from PIL import Image, ImageDraw

root = Path(__file__).resolve().parents[1]
im = Image.new("RGB", (256, 256), "#101A2D")
d = ImageDraw.Draw(im)
d.rounded_rectangle((12, 12, 244, 244), radius=42, fill="#192D45")
d.line((128, 40, 128, 216), fill="#33485D", width=5)
# Timer symbol
d.ellipse((26, 82, 119, 175), outline="#30DDB7", width=12)
d.line((72, 128, 72, 102), fill="#30DDB7", width=10)
d.line((72, 128, 91, 128), fill="#30DDB7", width=10)
d.rounded_rectangle((56, 61, 88, 73), radius=4, fill="#30DDB7")
# Metronome symbol
d.polygon([(174, 64), (148, 181), (222, 181), (197, 64)], fill="#FFB24B")
d.line((184, 155, 208, 85), fill="#101A2D", width=9)
d.rounded_rectangle((196, 91, 214, 116), radius=5, fill="#101A2D")
im.resize((64,64), Image.Resampling.LANCZOS).save(root / "icon.png")
