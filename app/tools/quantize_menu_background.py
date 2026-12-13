#!/usr/bin/env python3
"""Fit the main-menu painting to the native canvas and the Ekko-64 palette."""

from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / "assets" / "menu" / "valley.png"

# https://lospec.com/palette-list/ekko-64
EKKO_64 = """
fffffa e5e3e3 bab2b6 948690 6b606e 504254 322b3b 1e1b27
0d0d0f 4f4540 695e57 9a8d7a d5c9ab fbf2d0 b5ae91 83816c
5a5c58 383849 94a285 738369 546851 374c46 2a3941 242832
c0d9d9 789aac 567183 3e515e f5db93 d9b56f bb9256 9c7444
795636 553b2c 362a29 262026 38222d 542434 752b39 96413d
b56246 d88e4f efc15f c2b752 a0a34b 7e8940 5e7745 3d654d
517f4e 719d50 97bd56 2d416e 3b6992 518da3 83c5cf befbfb
242849 372b54 4d3454 67455f 866170 ad827f e7b19e f2d3b5
""".split()


def main() -> None:
    colors = [tuple(bytes.fromhex(color)) for color in EKKO_64]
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
        print(f"Wrote {TARGET} at 960x540 using {len(used)} Ekko-64 colors")


if __name__ == "__main__":
    main()
