"""Asset-only checks: python3 -m unittest discover -s app/tests -p 'test_*.py'."""

import hashlib
import importlib.util
import json
import unittest
from pathlib import Path

from PIL import Image

APP = Path(__file__).resolve().parents[1]
ASSETS = APP / "assets/terrain"
spec = importlib.util.spec_from_file_location("terrain_generator", APP / "tools/generate_terrain_atlas.py")
generator = importlib.util.module_from_spec(spec)
spec.loader.exec_module(generator)


class TerrainAtlasTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads((ASSETS / "terrain_grayscale.json").read_text())
        cls.image = Image.open(ASSETS / cls.data["image"])

    def test_format_and_neutral_palette(self):
        self.assertEqual(self.image.mode, "RGBA")
        self.assertEqual(self.image.size, (512, 704))
        for r, g, b, a in zip(*(channel.tobytes() for channel in self.image.split())):
            self.assertEqual(r, g)
            self.assertEqual(g, b)
            self.assertIn(a, (0, 255))
            if a:
                self.assertIn(r, self.data["grays"])

    def test_every_cell_is_indexed_and_nonempty(self):
        tiles = self.data["tiles"]
        self.assertEqual(len(tiles), 1408)
        self.assertEqual(len({t["id"] for t in tiles}), len(tiles))
        self.assertEqual(len({(t["x"], t["y"]) for t in tiles}), len(tiles))
        for index, tile in enumerate(tiles):
            self.assertEqual(tile["index"], index)
            self.assertEqual((tile["x"], tile["y"]), (index % 32 * 16, index // 32 * 16))
            crop = self.image.crop((tile["x"], tile["y"], tile["x"] + 16, tile["y"] + 16))
            self.assertIsNotNone(crop.getchannel("A").getbbox(), tile["id"])

    def test_all_256_neighbors_have_a_blob_tile(self):
        masks = set(self.data["blobMasks"])
        self.assertEqual(len(masks), 47)
        for mask in range(256):
            self.assertIn(generator.normalized_mask(mask), masks)
        for group in self.data["groups"][:18]:
            tiles = self.data["tiles"][group["start"]:group["start"] + 47]
            self.assertEqual({t["mask"] for t in tiles}, masks)

    def test_blob_edges_stitch_in_both_axes(self):
        # Enumerate actual 4x3 and 3x4 neighborhoods, not incompatible mask pairs.
        for width, height in ((4, 3), (3, 4)):
            for bits in range(1 << (width * height)):
                def occupied(x, y):
                    return bool(bits & (1 << (y * width + x)))
                def mask_at(cx, cy):
                    offsets = ((0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1))
                    return generator.normalized_mask(sum(1 << i for i, (dx, dy) in enumerate(offsets) if occupied(cx + dx, cy + dy)))
                a, b = (1, 1), ((2, 1) if width == 4 else (1, 2))
                if not occupied(*a) or not occupied(*b):
                    continue
                left, right = generator.blob_alpha(mask_at(*a)), generator.blob_alpha(mask_at(*b))
                if width == 4:
                    self.assertEqual(left.crop((15, 0, 16, 16)).tobytes(), right.crop((0, 0, 1, 16)).tobytes())
                else:
                    self.assertEqual(left.crop((0, 15, 16, 16)).tobytes(), right.crop((0, 0, 16, 1)).tobytes())

    def test_connections_ramps_and_animation_coverage(self):
        tiles = self.data["tiles"]
        for material in ("path", "road", "bridge", "ford"):
            self.assertEqual({t["mask"] for t in tiles if t.get("material") == material}, set(range(16)))
        ramps = [t for t in tiles if t["role"] == "ramp"]
        self.assertEqual(len(ramps), 64)
        for name in {t["animation"] for t in tiles if "animation" in t}:
            self.assertEqual({t["frame"] for t in tiles if t.get("animation") == name}, set(range(8)))

    def test_source_art_is_unchanged(self):
        self.assertEqual(hashlib.sha256(generator.SOURCE.read_bytes()).hexdigest(), self.data["source"]["sha256"])

    def test_deterministic_outputs(self):
        image, data = generator.build()
        self.assertEqual(data, self.data)
        self.assertEqual(image.tobytes(), self.image.tobytes())


if __name__ == "__main__":
    unittest.main()