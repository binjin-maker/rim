# FARSTEAD

A frontier colony sim in the spirit of RimWorld. A few survivors land on a rough world with whatever they could carry. You don't control them directly: you plan the colony, set their work and keep them alive while the storyteller throws weather, illness, raiders and good luck at them.

Download `Farstead.ex_`, rename it to `Farstead.exe` and run it. The game updates itself: on launch it checks this repo, downloads the new version in the background and asks you to restart when it's ready.

## What's in it

- **Three storytellers** (Clara Climb, Pia Pause, Rory Roulette), **six difficulties** from Peaceful to Hopeless, and **three scenarios**: Crashlanded (3 survivors), Lost tribe (5 tribespeople, slower research) and The wanderer (1 rich traveler and a dog).
- **Six biomes**: temperate forest, boreal forest, tundra, arid shrubland, desert and tropical rainforest, each with its own plants, animals, rock and weather. Maps are 150, 200 or 250 tiles across, with mountains, caves, ore veins, rivers and marsh.
- **Colonists with real people in them**: backstories, traits, 12 skills with passions, needs (food, rest, recreation, comfort, beauty, outdoors), moods built from dozens of thoughts, mental breaks (wandering, binges, tantrums, berserk, fire-starting), friendships and insults.
- **A full body model**: 22 body parts, cuts, gunshots, bites, burns, frostbite, missing limbs, bleeding, pain shock, infections, flu, plague, malnutrition, hypothermia and heatstroke. Doctors tend wounds with herbal medicine, medicine or nanomeds.
- **20 kinds of work** with a priority grid, a 24-hour schedule, allowed areas and medical policies.
- **Building**: walls, doors and autodoors in wood, steel, stone or rare materials, floors, beds, tables, chairs, joy objects, workbenches, sculptures, power grids with generators, solar, wind and batteries, lights, heaters, coolers, vents, turrets, traps and graves. Rooms are detected automatically with temperature, beauty, cleanliness and impressiveness.
- **Crafting** with bills (do X times, do until you have X, forever), material choice and quality from awful to legendary. Cooking, butchering, stonecutting, tailoring, smithing, machining, fabrication, medicine and art.
- **Farming and animals**: growing zones, hydroponics and sun lamps, crops that freeze or get blighted, 25 animal species to hunt, tame and slaughter, predators, revenge, manhunter packs and herds.
- **A research tree** with 34 projects.
- **Combat**: cover, line of sight, accuracy by range, bursts, armor that deflects, 16 weapons (revolvers to pulse rifles, knives to longswords), raids by pirates, tribes and machines, drop-pod raids, sandbags and turrets, prisoners, recruitment and rescue.
- **Events**: caravans and trading, visitors, wanderers, fugitives, escape capsules, cargo drops, orbital debris, meteorites, solar flares, eclipses, heat waves, cold snaps, ash fallout, firestorms, auroras, short circuits and outbreaks.
- **Weather and seasons**: rain, thunderstorms, fog, snow that piles up, blizzards, day and night lighting, fire that spreads through grass and wooden walls.
- Save slots plus daily autosave, options for volume, UI scale, edge scrolling and fullscreen.

## Controls

| Input | Action |
| --- | --- |
| Left click / drag | Select (drag a box to select colonists). Click again to cycle through things on the same tile. Double-click a pawn to select all of its kind on screen. |
| Right click | Orders for the selected colonist. Drafted colonists move or attack. |
| WASD / arrows, middle-drag, edge scroll | Move the camera |
| Mouse wheel | Zoom |
| Space | Pause |
| 1 / 2 / 3 | Normal, fast and superfast speed |
| R | Draft or undraft selected colonists |
| Q / E | Rotate the building you're placing |
| Tab | Architect menu |
| F1 to F8 | Work, Schedule, Assign, Animals, Wildlife, Research, Factions, History |
| Esc | Cancel, close, deselect, menu |

Type `2323` in a game for dev mode (god mode, research, resources, incidents, weather and more).

Saves are in `%APPDATA%\Farstead\`.

## Building

`./build.sh win` cross-compiles the Windows exe with zig (`pip install ziglang`), `./build.sh linux` builds a Linux binary. Pure C and raylib 5.5. Every sprite and terrain texture is original art drawn by `tools/gen_art.py` (`./build.sh win --art` regenerates it; needs `pip install cairocffi numpy pillow`).

## Music and sound

All music and sounds are free-use from OpenGameArt. CC0 unless marked **CC-BY** (credited here as the license asks).

**Music**
- Title: *Grim Decade* by [hitctrl and TAD](https://opengameart.org/content/grim-decade) (**CC-BY 3.0**)
- *Lone Scavenger*, *Wasteland Caravan* and *Desert Settlement* by [vitalezzz](https://opengameart.org/content/lone-scavenger)
- *Post-Apocalyptic Morning, Afternoon and Night* by [mintodog](https://opengameart.org/content/post-apocalyptic-morning-afternoon-and-night)
- *Sunset Plains* by [Yoiyami](https://opengameart.org/content/sunset-plains)
- *Dust* by [Tri-Tachyon](https://opengameart.org/content/soundscape-dust-ambient-guitar) (**CC-BY 4.0**)
- *Journey to Aries Peak* by [hitctrl and TAD](https://opengameart.org/content/journey-to-aries-peak) (**CC-BY 3.0**)
- *After The Disaster* parts 2 and 7 by [OneManSymphony](https://opengameart.org/content/after-the-disaster-pt-1-through-8) (**CC-BY 4.0**)
- *A Small Fire Will Do* by [trex0n](https://opengameart.org/content/a-small-fire-will-do-calming-loop)
- Combat: *Fight Them Until We Can't* and *The Reach of Hunger* by [Zander Noriega](https://opengameart.org/content/fight-them-until-we-cant) (**CC-BY 3.0**), *Battle Theme* by [Wolfgang_](https://opengameart.org/content/battle-theme-0), *Vicegrip of Pursuit* by [sudocolon](https://opengameart.org/content/pursuit)

**Sounds**
- [Interface Sounds](https://opengameart.org/content/interface-sounds) and [50 RPG Sound Effects](https://opengameart.org/content/50-rpg-sound-effects) by Kenney
- [100 CC0 metal and wood SFX](https://opengameart.org/content/100-cc0-metal-and-wood-sfx) and [100 CC0 SFX](https://opengameart.org/content/100-cc0-sfx) by rubberduck
- [Gunshot sounds](https://opengameart.org/content/gunshot-sounds) by Tabasco
- [Light machine gun](https://opengameart.org/content/light-machine-gun) by kuraiwolf (**CC-BY 4.0**)
- [Tree chop, fall, thud](https://opengameart.org/content/tree-chop-fall-thud) by Kheetor
- [Rain loop](https://opengameart.org/content/amb-rain-loop-1) by Kresiek
- [Thunder](https://opengameart.org/content/thunder) by jerimee (**CC-BY 3.0**)
- [Fire crackling](https://opengameart.org/content/fire-crackling) by AntumDeluge
- [7 eating crunches](https://opengameart.org/content/7-eating-crunches), [saw](https://opengameart.org/content/saw-or-wood-impact) and [gun reloads](https://opengameart.org/content/2-gun-reloads) by StarNinjas
- [Punch](https://opengameart.org/content/punch) by qubodup
- [2 high quality explosions](https://opengameart.org/content/2-high-quality-explosions) by qubodup (**CC-BY 3.0**)
- [Rock breaking](https://opengameart.org/content/rockbreaking) by Lamoot (**CC-BY 3.0**)
- [Archers shooting](https://opengameart.org/content/archers-shooting) by copyc4t (**CC-BY 3.0**)

**Fonts**: Liberation Sans and Anton, both under the SIL Open Font License 1.1.
