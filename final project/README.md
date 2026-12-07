# The Spirit Herb Trial

A top-down sword-fighting game about a young cultivator. It is inspired by the **animated series** *A Record of a Mortal's Journey to Immortality* and the **video game** *Wandering Sword*.

## Goal

Collect three spirit herbs, find the pill recipe, and defeat the guardian wolf for a spirit core. Brew the Meridian Pill at the shrine, break the jade seal, defeat the Crimson Wolf King, and leave through the final gate.

If you are defeated, you return to the entrance of the current area. You keep your collected materials, manuals, and opened chests.

## Run

On macOS, double-click `Run.command`. You can also open a terminal in this folder and run:

    make run

You need g++, make, pkg-config, and raylib installed.

## Full artwork

This public copy includes the redistributable game assets. It uses simpler graphics without the separately licensed Jianghu textures.

For the full artwork, get [Jianghu: Immortal Peaks Lite](https://infreak.itch.io/jianghu-immortal-peaks-lite) from the creator. The game expects the textures below under `assets/art/`. The source pack may use different filenames.

- `cloud_stele.png`
- `flying_sword.png`
- `giant_sword.png`
- `hero_attack.png`
- `hero_idle.png`
- `hero_walk.png`
- `icon_jade_slip.png`
- `icon_pill.png`
- `icon_stone.png`
- `icon_sword.png`
- `icon_talisman.png`
- `jianghu_terrain.png`
- `lingzhi.png`
- `mossy_boulder.png`
- `peach_tree.png`
- `pine_tree.png`
- `rock_spire.png`

## Controls

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move |
| Hold E | Spirit Sight: reveal hidden items and clues; wolves can detect you from farther away |
| Space | Swing your sword; also opens chests after two hits |
| F | Read a note or use a gate or furnace |
| Q | Use a healing pill |
| Tab | Open or close the quest journal |
| H | Open or close the help screen |
| T | Hide or show the opening guide |
| P | Pause or resume |
| Enter | Start the game |
| R | Start again after winning |

## Items

- **Jade Body manual:** maximum health +1 and restores one heart.
- **Swift Sword manual:** sword damage +1.
- **Quiet Breath manual:** wolves detect you from a shorter distance while Spirit Sight is active.
- **Ward Talisman:** blocks one hit.
- **Meridian Pill:** maximum health +2 and sword damage +1. Its bonuses stack with the manuals.

The manuals and talisman are optional. The herbs, recipe, spirit core, and Meridian Pill are needed to finish the game.

## Areas

1. **Mountain Hut:** learn the controls and read the master's note.
2. **Outer Bamboo Grove:** collect the first herb. A wolf drops a chest.
3. **Mist Bamboo Grove:** find two hidden herbs, the recipe, and optional manuals.
4. **Ruined Mountain Shrine:** get the spirit core, brew the pill, and break the seal.
5. **Moonlit Pass:** choose a route, avoid wolves and vines, and defeat the Wolf King.

## Project files

The game uses Entity, Map, and Scene classes, a fixed time step, three types of moving AI, animation, a shader, music, and sound effects. The source code is in main.cpp and CS3113/. The shader files are in shaders/. Game art and audio are in assets/. See [ASSET_CREDITS.md](ASSET_CREDITS.md) for their sources and licenses. Codex assisted with integrating the instructor’s starter classes.
