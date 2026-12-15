#!/usr/bin/env python3
"""Fit the main-menu painting to the native canvas and the Arc Lands palette."""

from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / "assets" / "menu" / "valley.png"

# https://lospec.com/palette-list/arc-lands
ARC_LANDS = """
14181e 20212a 3a4758 787c7f 848492 b2c7d1 d7e3cb e8e8e4
faf0d7 8b344e 7c2935 825356 cc3838 e0513e d8897a e19485
f0644b a86756 69432f f8ceaf 9d6532 aa6f37 ca8d4c f1a632
f3c100 f5d95c 909436 b1b642 b1c34f 6fa14a 91cc6a 6ead57
4c9046 31523a 16a56e 477362 518471 528f86 87d8dc 47b7c7
126d80 23b8e2 0091d8 2b74b9 22598f 9daec4 2c7cdd 435267
265ca9 4c5c75 4c6389 2f3d5a 30406c 838cad 67657e 2a2644
443158 76588c b395c8 db95d7 ac52a8 722d6f 933a65 6b4551
""".split()


def main() -> None:
    colors = [tuple(bytes.fromhex(color)) for color in ARC_LANDS]
    assert len(colors) == 64

    palette = Image.new("P", (1, 1))
    # Pillow may select any of the 256 internal slots. Repeat the valid colors
    # instead of leaving unused slots black, which would introduce #000000.
    palette.putpalette([channel for color in colors * 4 for channel in color])

    with Image.open(TARGET) as source:
        # A high-quality resample keeps the original silhouettes readable; the
        # final nearest-palette pass removes every interpolated/off-palette pixel.
        fitted = source.convert("RGB").resize((960, 540), Image.Resampling.LANCZOS)
        quantized = fitted.quantize(palette=palette, dither=Image.Dither.NONE)
        quantized.save(TARGET, format="PNG", optimize=True)

    with Image.open(TARGET) as result:
        assert result.format == "PNG"
        assert result.size == (960, 540)
        rgb = result.convert("RGB")
        data = rgb.tobytes()
        used = set(zip(data[0::3], data[1::3], data[2::3]))
        assert used <= set(colors), sorted(used - set(colors))
        print(f"Wrote {TARGET} at 960x540 using {len(used)} Arc Lands colors")


if __name__ == "__main__":
    main()
