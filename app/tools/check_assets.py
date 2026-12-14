#!/usr/bin/env python3
"""Verify that every sprite the native frontend loads ships with the game.

The Arclands teaser pack is kept in its original folder layout under
``app/assets/arclands``. Artists used to keep second copies of individual
sprites next to ``menu/``; those copies silently drifted apart, so this check
also rejects loose PNGs outside the canonical asset folders.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

APP_DIR = Path(__file__).resolve().parents[1]
ASSETS_DIR = APP_DIR / "assets"
FRONTEND = APP_DIR / "src" / "frontend.cpp"

CANONICAL_SPRITE_DIRS = ("arclands", "menu")


def loaded_sprites() -> set[str]:
    source = FRONTEND.read_text(encoding="utf-8")
    return set(re.findall(r'loadArt\("([^"]+)"', source))


def main() -> int:
    sprites = loaded_sprites()
    missing = sorted(path for path in sprites if not (ASSETS_DIR / path).is_file())
    loose = sorted(
        path.relative_to(ASSETS_DIR).as_posix()
        for path in ASSETS_DIR.rglob("*.png")
        if path.relative_to(ASSETS_DIR).parts[0] not in CANONICAL_SPRITE_DIRS
    )

    if not sprites:
        print("check_assets: no loadArt() calls found in frontend.cpp", file=sys.stderr)
        return 1
    if missing:
        print("check_assets: sprites referenced by frontend.cpp are missing:", file=sys.stderr)
        for path in missing:
            print(f"  {path}", file=sys.stderr)
    if loose:
        print("check_assets: sprites must live under arclands/ or menu/:", file=sys.stderr)
        for path in loose:
            print(f"  {path}", file=sys.stderr)
    if missing or loose:
        return 1

    print(f"check_assets: {len(sprites)} referenced sprites found")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
