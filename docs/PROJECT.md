# Preliminary project name: Radiant Realms

The game is a combination of these four games:

- Northgard (can be found on Steam)
- Arc Lands (can be found on Steam and the game also has an itch.io page)
- Settlers: Heritage of Kings
- Slotbound (can be found on Steam)

In this game, during each level of the campaign, you build a small kingdom consisting of many buildings, you collect the resources
of the environment, you hire troops, attack the enemy, defend yourself from enemy attacks and unlock new troops and buildings.

# Game modes

Each level consists of a circular map. In each level there are 4 abstract types of actors:

- a player
	- they build their town/village/faction
	- one entity that has 1 resource counter for each resource: e.g. food, stone, iron, copper, ...
	- can either be controlled by a real player or by the AI
	- troops and other units are human

- non human factions and other monsters
	- one abstract "entity"
	- not human but instead a different race, for example dwarves
	- they also hold resources but they do not have the same gameplay mechanics as a player
	- for example they might only have one type of building and only one type of unit (the dwarf or the skeleton)
	- is always played by an AI

- challenges and events
	- mainly to provide something to build the single player campaign levels from, but can also appear in 2v2
	- e.g. zombie waves are summoned around your town or a blood moon appears where something happens, get inspired by Northgard they do this really well

- wild animals and single npcs
	- wild animals likes foxes or bears or a wolf might spawn in the forest. They usually sit tight but might attack e.g. a player or another faction from time to time
	- also includes like single npcs for example a wandering merchant that occasionally visits with his trailer of goods to sell the player
	- or also a dragon as an end boss

In this game, the player always plays the same: they pick a clan/faction in the beginning just like in Northgard and then they build their village/town and advance through the game (within the level).
The game offers two game modes: single player campaign/single player levels and a pvp mode.

Single player campaign: there is exactly one player entity that is actually a real player. There might exist other players, non human factions, interesting challenges and events and npcs.
Each single player campaign is unique in terms of gameplay and in terms of level idea.

PvP levels (later): different players are seeded on the same map. Last remaining player wins. Either free for all or teams of 2 or 3.
There are no AI controlled player factions. But there also exist non human factions, challenges and wild animals and npcs that affect the PvP battle.

# Gameplay

The gameplay is heavily inspired by both Settlers: Heritage of Kings (classic, old game) as well as Northgard (basically the same as Settlers: HoK but more modern and with some additional aspects like the map being divided into regions that you have to attack and claim first before you can settle into them -> this however should NOT be present in Radiant Realms).

Slotbound was listed in the list of four games above mainly for the art style and for inspiration: its a unique game with a charming and addictive gameplay mechanic: spinning the slot machine and merging troops.

However, neither a slot machine nor merging troops into one troop should be present in Radiant Realms.

The world/map has fog of war of two types: terrain that has never been seen before by us is completely black and thus not visible. Terrain that we have seen before but that is currently not in view of any troop or any building of ours is dark/darkened out (reduced brightness or maybe overlaying a semi transparent black layer) (we cannot see troops or buildings or anything dynamic at this part of the world/map though!). The 2D camera is not allowed to move far beyond the visible or previously visible area of the level. This way, you must first explore the level before knowing its true size and bounds.
In previously explored areas of the level, enemy troops and buildings are not visible. Thus the player does not see when the enemy repositions its troops or builds some new buildings.

The world is made up of terrain tiles and there is this inherent notion of things in the world being a roughly some multiple of the tile size in size. E.g. a stone wall might be 1 tile thick.
A troop might be 1 tile wide and 2 tiles high.
However, when it comes to world positions, positions are continuous, there is no grid, or regions. Troops can be at any location, and troops and buildings have hitboxes (troops should therefore navigate around buildings and around other troops).
Buildings can only be placed aligned with the grid tiles, as long as the position is not obstructed by terrain or by other buildings. Smaller props or small nature decorations are not placed grid aligned and can instead be positioned continously onto the world map/level.

Any world/map/level is a very large circle. Large enough to contain many kingdoms. The level size can very depending on the level though. The 2D camera can only ever see a small rectangular region of the world. The out of bounds section of the level (outside of the circular world map) appears black just like its always in the fog of war.

Unlike in Northgard, but just as in Settlers: HoK, the resources of the terrain/world are finite. A tree that has been chopped does not regrow. The actual terrain/tile map and terrain height of a level does not change during play though.

The game world is mostly flat, as the game is 2D, but it has one additional height level: hills. The hills are done via tiles in the tile map that seem to have been elevated multiple tiles high out of the terrain. On the cliff side of the hill troops can neither go down or up the hill. On the flat side of the hill troops can walk up the hill which looks just like walking on the flat plane of the world but suddenly they are on top of the hill (see Arc Lands which has the same tile map and hill concept).

There exist multiple different biomes. The default biome is plains, but there is also a dark forest biome and a desert/mesa biome and many more.
Many biomes have lakes and rivers as well that act as obstacles during play.

There is both a weather cycle and a season cycle. Weather is mostly sunny but can also be rainy, reducing the view range of troops and buildings. The seasons cycle between summer (default) and winter (lakes are frozen; rain becomes snow instead).

Most buildings and troops can be upgraded in exchange for resources. The upgraded versions of the buildings and troops are different in appearance and are better/more effective at their job.

When a troop is going up a hill/slope then there height coordinate smoothly goes from 0 (or whatever height they were on) to 1 (or height + 1).
Melee troops that are fully on a hill cannot attack something that is fully one level below or above them. Ranged troops can still attack something that is on a different height level.
When they attack something lower then them, the attack range does not differ, but when they want to shoot up their attack range decreases. The view range of any troop or building is not affected by how high up they are.

# Pathfinding

When troops want to navigate or ar tasked to navigate to a certain position in the world they use pathfinding to compute the shortest route to their destination, taking into account terrain and buildings. The troops correctly use hill slopes to navigate across hills. Troops may only use information for their pathfinding from areas of the level that are either directly visible by a friendly troop or building or that was previously visible (i.e. explored already). For previously visible regions the position of buildings is not known and thus cannot be used for pathfinding. Thus, when the troop does move closer and the buildings become visible the path may need to be updated due to the new obstacles.

The player can still ask troops to pathfind into previously explored or completely unexplored parts of the level. In these cases the troops pathfinding acts greedy: completely unexplored parts of the level are assumed to be completely walkable without obstacles, until they are explored and an obstacle suddenly reveals itself.

# Enemy clans/factions

Most levels contain clans/factions that are not controlled by the player (i.e. npcs). These are instead controlled by a heuristics and rules driven AI, offering multiple parameters to get different types of enemy play styles and personalities. The enemy AI does not cheat: it must gather and use the same limited resources just like the player must.

# Art style

The art style is heavily inspired by Arc Lands (pixel art, small but prominent color palette, thick dark outlines).
The game is viewed from the top down (viewed from the front; orthogonal projection, but its not true 3D anyways its 2D that fakes being 3D), at a 45 degree vertical angle.
To make this clear: its not isometric, its top down, front facing, as can be seen in the game Arc Lands.
The thick dark outlines are single color: very dark gray/black. They are usually 2 pixels thick and appear on all sides of a model (troop, building, nature prop) except for the side that is supposed to touch the ground.

Slotbound has a similar and also quite charming art style, although there are differences, mainly that the Slotbound sprites do not have the thick outline.

The color palette used for all the pixel art of the game (troops, buildings, tiles, UI, effects, ...) is the unofficial Arc Lands palette: https://lospec.com/palette-list/arc-lands

The sprites of most visual elements are NOT procedural and instead provided as .png game assets. Prototyping using procedurally generated appearances of characters and other objects is allowed however.

# UI

The entire game window, meaning the world/level and the UI, is pixel perfect. Basically, you can think of the entire game window as a canvas of NxM pixels, where each of these game pixels takes up multiple screen pixels (its a pixel art game of course). You can however zoom in with the 2D camera onto the level/world but that only scales up the world/level by an integer scaling.
So zoom in once and then each pixel of the level takes up e.g. 2x2 game pixel, and thus maybe 8x8 screen pixels. Zoom in again and it scales to 3x or maybe 4x scaling.

The game window is designed to be 16x9 aspect ratio. Both taller and wider aspect ratios are allowed and supported by both the 2D camera and the UI but it has to be made sure that a player does not gain any unfair advantage from that during play: e.g. it should not be the case that the player can see more of the world at once due to a different aspect ratio.

# Technical aspects

The final playable game, Radiant Realms, is written in C++ and uses SDL3 and more specifically SDL_GPU.
