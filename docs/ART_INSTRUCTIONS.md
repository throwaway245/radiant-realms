Use Pixel Lab to generate all the pixel art sprites needed for this game: troops, buildings, nature, props, tiles, UI, ...

Read https://api.pixellab.ai/mcp/docs for complete docs on how to use Pixel Lab.

Use all the art guidelines described in PROJECT.md and attach art and style references as well as attaching example sprite sheets (possibly of Arc Lands) whenever possible.

---

I attempted to call mcp__pixellab__create_image_pro_flash with these arguments:

json

Copy
{
"description": "A compact original medieval villager sprite sheet for a retro pixel-art RPG. Canvas is exactly 128x32 pixels: ONE horizontal row of FOUR equal 32x32 frames, no gaps and no borders. Show a four-frame gentle walking cycle. In EVERY frame the villager is seen from the FRONT, with head and body angled only SLIGHTLY toward the viewer's RIGHT; never a side view, back view, rotation, or different camera angle. Extremely simple charming storybook pixel art: oversized rounded head, short stocky body, tiny arms and legs, chunky readable silhouette, minimal facial features made from a few pixels, flat color shapes, one-pixel dark brown outline, restrained palette of about 12 colors, no realistic anatomy, no intricate texture, no anti-aliasing, no painterly shading. Friendly peasant with plain muted green tunic, beige sleeves, brown belt, dark trousers and simple boots. Keep character design, colors, scale, foot position and centering consistent across all four frames; only arms and legs change subtly for walking. Crisp clean pixels, transparent background, no ground, no shadows outside the sprite, no text, no numbers, no grid lines, no extra objects.",
"width": 128,
"height": 32,
"no_background": true
}
This requests a 128×32 PNG containing four 32×32 walking frames on a transparent background.
