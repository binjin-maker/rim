#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "raylib.h"
#include "atlas.h"

#define GAME_NAME "FARSTEAD"
#define GAME_VERSION "1.0.2"
#define REPO_RAW "https://raw.githubusercontent.com/binjin-maker/rim/main/"
#define EXE_ASSET "Farstead.ex_"
#define SAVE_MAGIC 0x46535431u

#define MAXW 250
#define MAXH 250
#define MAXT (MAXW * MAXH)
#define MAXPAWN 300
#define MAXITEM 14000
#define MAXBLD 8000
#define MAXZONE 48
#define MAXROOM 3000
#define MAXBILL 400
#define MAXLORD 24
#define MAXLETTER 80
#define MAXTHOUGHT 28
#define MAXHEDIFF 22
#define MAXPATH 1600
#define MAXBENCHBILL 8
#define MAXPROJ 600
#define MAXMOTE 1400
#define MAXNET 256
#define MAXTRADE 64
#define MAXLOG 20

#define TICKS_DAY 60000
#define TICKS_HOUR 2500
#define DAYS_SEASON 15
#define DAYS_YEAR 60

#ifndef PI
#define PI 3.14159265358979f
#endif

typedef struct { int type, stage, tileA, tileB, tileC, thA, thB, count, work, total, bill, timer, extra, forced; } Job;

enum { TR_SOIL, TR_RICHSOIL, TR_GRAVEL, TR_SAND, TR_MARSH, TR_MUD, TR_SHALLOW, TR_DEEP, TR_ICE, TR_STONY, TR_ROUGH, TR_SMOOTH, TR_HARDPAN, TR_COUNT };
enum { FL_NONE, FL_WOOD, FL_STRAW, FL_CONCRETE, FL_STEEL, FL_CARPET_RED, FL_CARPET_BLUE, FL_CARPET_GREEN, FL_TILE, FL_FLAG, FL_STERILE, FL_BRIDGE, FL_SMOOTH, FL_COUNT };
enum { RK_NONE, RK_GRANITE, RK_LIMESTONE, RK_SANDSTONE, RK_MARBLE, RK_SLATE, RK_COUNT };
enum { ORE_NONE, ORE_STEEL, ORE_SILVER, ORE_GOLD, ORE_DURAPLATE, ORE_URANIUM, ORE_JADE, ORE_COMPONENT, ORE_COUNT };
enum { ROOF_NONE, ROOF_BUILT, ROOF_THIN, ROOF_THICK };
enum { ST_NONE, ST_WOOD, ST_STEEL, ST_GRANITE, ST_LIMESTONE, ST_SANDSTONE, ST_MARBLE, ST_SLATE, ST_SILVER, ST_GOLD, ST_DURAPLATE,
       ST_URANIUM, ST_JADE, ST_CLOTH, ST_LEATHER, ST_WOOL, ST_IRONSILK, ST_COUNT };
enum { SC_WOODY = 1, SC_METAL = 2, SC_STONE = 4, SC_FABRIC = 8 };

enum {
    IT_NONE,
    IT_WOOD, IT_STEEL, IT_COMPONENT, IT_SILVER, IT_GOLD, IT_DURAPLATE, IT_URANIUM, IT_JADE,
    IT_CHUNK_GRANITE, IT_CHUNK_LIMESTONE, IT_CHUNK_SANDSTONE, IT_CHUNK_MARBLE, IT_CHUNK_SLATE,
    IT_BLOCK_GRANITE, IT_BLOCK_LIMESTONE, IT_BLOCK_SANDSTONE, IT_BLOCK_MARBLE, IT_BLOCK_SLATE,
    IT_CLOTH, IT_LEATHER, IT_WOOL, IT_IRONSILK,
    IT_MEAT, IT_RICE, IT_CORN, IT_POTATO, IT_BERRIES, IT_STRAWBERRY, IT_MILK, IT_EGGS, IT_HAY, IT_SUNFRUIT,
    IT_MEAL_SIMPLE, IT_MEAL_FINE, IT_MEAL_LAVISH, IT_RATION, IT_TRAILMIX, IT_KIBBLE,
    IT_HERBALMED, IT_MEDICINE, IT_NANOMED,
    IT_REVOLVER, IT_AUTOPISTOL, IT_BOLTRIFLE, IT_SHOTGUN, IT_ASSAULT, IT_LMG, IT_SNIPER, IT_SHORTBOW, IT_RECURVE, IT_PULSE,
    IT_KNIFE, IT_CLUB, IT_SPEAR, IT_MACE, IT_LONGSWORD, IT_AXE,
    IT_TSHIRT, IT_SHIRT, IT_PANTS, IT_JACKET, IT_DUSTER, IT_PARKA, IT_FLAKVEST, IT_TRIBAL, IT_TUQUE, IT_WIDEHAT, IT_HELMET, IT_FLAKHELM, IT_HOOD,
    IT_SCULPT_S, IT_SCULPT_L,
    IT_CORPSE,
    IT_COUNT
};
enum { IC_RESOURCE, IC_CHUNK, IC_TEXTILE, IC_MEAT, IC_PLANTFOOD, IC_ANIMALPROD, IC_FEED, IC_MEAL, IC_MEDICINE, IC_RANGED, IC_MELEE,
       IC_APPAREL, IC_ART, IC_CORPSE_HUMAN, IC_CORPSE_ANIMAL, IC_COUNT };
enum { IF_FOOD = 1, IF_RAWFOOD = 2, IF_VEG = 4, IF_MEATY = 8, IF_FLAMMABLE = 16, IF_STUFFED = 32, IF_QUALITY = 64, IF_HUMANEDIBLE = 128, IF_ANIMALFEED = 256 };
enum { AP_SKIN, AP_LEGS, AP_MIDDLE, AP_OUTER, AP_HEAD, AP_SLOTS };
enum { QL_AWFUL, QL_POOR, QL_NORMAL, QL_GOOD, QL_EXCELLENT, QL_MASTER, QL_LEGENDARY, QL_COUNT };

enum {
    BD_NONE,
    BD_WALL, BD_DOOR, BD_AUTODOOR, BD_SANDBAGS,
    BD_BED, BD_DBED, BD_HBED,
    BD_TABLE12, BD_TABLE22, BD_TABLE24, BD_STOOL, BD_CHAIR, BD_ARMCHAIR, BD_ENDTABLE, BD_DRESSER, BD_PLANTPOT, BD_SHELF,
    BD_LAMP, BD_TORCH, BD_SUNLAMP, BD_CAMPFIRE,
    BD_STOVE_FUEL, BD_STOVE_ELEC, BD_BUTCHER, BD_BUTCHERSPOT, BD_CRAFTSPOT, BD_TAILOR, BD_SMITHY, BD_MACHINING, BD_STONECUTTER,
    BD_FABRICATION, BD_DRUGLAB, BD_RESEARCH, BD_RESEARCH_HI, BD_COMMS,
    BD_GEN_WOOD, BD_SOLAR, BD_TURBINE, BD_BATTERY, BD_CONDUIT, BD_SWITCH,
    BD_HEATER, BD_COOLER, BD_VENT, BD_PCOOLER,
    BD_TURRET, BD_SPIKETRAP,
    BD_GRAVE, BD_HORSESHOES, BD_CHESS, BD_BILLIARDS, BD_TV, BD_HYDROPONICS,
    BD_SCULPT_S, BD_SCULPT_L,
    BD_SHIPCHUNK, BD_DROPPOD,
    BD_COUNT
};
enum { AC_ORDERS, AC_ZONE, AC_STRUCTURE, AC_PRODUCTION, AC_FURNITURE, AC_POWER, AC_SECURITY, AC_MISC, AC_FLOORS, AC_JOY, AC_TEMP, AC_COUNT };
enum { BF_IMPASS = 1, BF_WALL = 2, BF_DOOR = 4, BF_BED = 8, BF_TABLE = 16, BF_SEAT = 32, BF_BENCH = 64, BF_POWERGEN = 128, BF_POWERUSE = 256,
       BF_BATTERY = 512, BF_FUEL = 1024, BF_LIGHT = 2048, BF_JOY = 4096, BF_STUFF = 8192, BF_NOPLAYER = 16384, BF_TRANSMIT = 32768,
       BF_FLAMMABLE = 65536, BF_BLOCKSIGHT = 131072, BF_ROTATE = 262144, BF_LINKED = 524288, BF_HEAT = 1048576, BF_STORAGE = 2097152 };
enum { BS_BLUEPRINT, BS_FRAME, BS_DONE };

enum { PL_NONE, PL_GRASS, PL_TALLGRASS, PL_BUSH, PL_BERRY, PL_BRAMBLE, PL_DESERTSHRUB, PL_MOSS, PL_MENDROOT_WILD, PL_SUNFRUIT,
       PL_PINCUSHION, PL_AGAVE,
       PL_OAK, PL_POPLAR, PL_PINE, PL_BIRCH, PL_MAPLE, PL_WILLOW, PL_PALM, PL_CECROPIA, PL_BAMBOO, PL_SAGUARO, PL_DRAGO, PL_TEAK, PL_SPRUCE,
       PL_RICE, PL_POTATO, PL_CORN, PL_STRAWBERRY, PL_COTTON, PL_HAYGRASS, PL_IRONSILK, PL_MENDROOT, PL_TREESAPLING,
       PL_COUNT };
enum { PK_GRASS, PK_BUSH, PK_TREE, PK_CROP, PK_CACTUS };
enum { PF_SOWN = 1, PF_BLIGHT = 2, PF_CUT = 4, PF_HARVEST = 8, PF_DYING = 16 };

enum { WK_FIREFIGHT, WK_PATIENT, WK_DOCTOR, WK_BEDREST, WK_BASIC, WK_WARDEN, WK_HANDLE, WK_COOK, WK_HUNT, WK_CONSTRUCT, WK_GROW,
       WK_MINE, WK_PLANTCUT, WK_SMITH, WK_TAILOR, WK_ART, WK_CRAFT, WK_HAUL, WK_CLEAN, WK_RESEARCH, WK_COUNT };
enum { SK_SHOOT, SK_MELEE, SK_CONSTRUCT, SK_MINING, SK_COOKING, SK_PLANTS, SK_ANIMALS, SK_CRAFTING, SK_ARTISTIC, SK_MEDICAL, SK_SOCIAL,
       SK_INTELLECT, SK_COUNT };
enum { SCH_ANY, SCH_WORK, SCH_JOY, SCH_SLEEP };

enum { TRT_NONE, TRT_SUNNY, TRT_GLOOMY, TRT_JOYFUL, TRT_MELANCHOLIC, TRT_UNBREAKABLE, TRT_STEADY, TRT_JITTERY, TRT_FRAGILE,
       TRT_WORKHORSE, TRT_DILIGENT, TRT_IDLER, TRT_SLUGGARD, TRT_THICKSKIN, TRT_DELICATE, TRT_AGILE, TRT_SCRAPPER, TRT_QUICKTRIGGER,
       TRT_MARKSMAN, TRT_SWIFT, TRT_PLODDER, TRT_NOCTURNAL, TRT_GENTLE, TRT_BLUNT, TRT_COLDHEARTED, TRT_BLOODTHIRSTY, TRT_PRODIGY,
       TRT_LIGHTSLEEPER, TRT_GLUTTON, TRT_SPARTAN, TRT_GRASPING, TRT_STRIKING, TRT_HOMELY, TRT_FIREBUG, TRT_MOLE, TRT_HARDY,
       TRT_SICKLY, TRT_ANXIOUS, TRT_COUNT };

enum { TH_NONE,
       TH_ATE_FINE, TH_ATE_LAVISH, TH_ATE_RAW, TH_ATE_NOTABLE, TH_ATE_RATION, TH_SLEPT_GROUND, TH_SLEPT_COLD, TH_SLEPT_HOT, TH_SLEPT_OUTSIDE,
       TH_SLEPT_BARRACKS, TH_OBSERVED_CORPSE, TH_OBSERVED_ROTTEN, TH_COLONIST_DIED, TH_FRIEND_DIED, TH_CHAT, TH_DEEPTALK, TH_INSULTED,
       TH_RESCUED, TH_KILLED, TH_CATHARSIS, TH_FOODPOISON, TH_AURORA, TH_NEWCOLONY, TH_PRISONER_RECRUITED, TH_BURIED, TH_WITNESS_DEATH,
       TH_ATE_CORPSE, TH_DRANK_SUNFRUIT, TH_HUNGRY, TH_RAVENOUS, TH_STARVING, TH_TIRED, TH_EXHAUSTED, TH_BORED, TH_JOYSTARVED,
       TH_UNCOMFORTABLE, TH_UGLY, TH_PRETTY, TH_CABINFEVER, TH_DARKNESS, TH_PAIN_MILD, TH_PAIN_MED, TH_PAIN_BAD, TH_SICK, TH_HOT,
       TH_COLD, TH_SOAKED, TH_BEDROOM_GOOD, TH_BEDROOM_AWFUL, TH_DINING_GOOD, TH_DINING_AWFUL, TH_NO_BEDROOM_GREEDY, TH_DREADPULSE,
       TH_CALMPULSE, TH_EXPECT, TH_TRAIT_MOOD, TH_ASH, TH_RECREATION_GOOD, TH_UNDERGROUND, TH_COUNT };

enum { MS_NONE, MS_SADWANDER, MS_BINGE, MS_HIDE, MS_TANTRUM, MS_BERSERK, MS_DAZE, MS_FIRESTART, MS_MANHUNTER, MS_COUNT };
enum { HD_NONE, HD_CUT, HD_STAB, HD_GUNSHOT, HD_BRUISE, HD_BURN, HD_BITE, HD_SCRATCH, HD_CRUSH, HD_FROSTBITE, HD_SCAR, HD_MISSING,
       HD_INFECTION, HD_FLU, HD_PLAGUE, HD_MALNUTRITION, HD_HYPOTHERMIA, HD_HEATSTROKE, HD_BLOODLOSS, HD_FOODPOISON, HD_ASHSICK, HD_COUNT };
enum { BP_TORSO, BP_NECK, BP_HEAD, BP_SKULL, BP_BRAIN, BP_LEYE, BP_REYE, BP_HEART, BP_LLUNG, BP_RLUNG, BP_LIVER, BP_STOMACH,
       BP_KIDNEYS, BP_SPINE, BP_LARM, BP_RARM, BP_LHAND, BP_RHAND, BP_LLEG, BP_RLEG, BP_LFOOT, BP_RFOOT, BP_COUNT };
enum { DM_CUT, DM_STAB, DM_BULLET, DM_BLUNT, DM_BURN, DM_BITE, DM_SCRATCH, DM_BOMB, DM_FROST, DM_COUNT };

enum { KND_HUMAN, KND_ANIMAL, KND_MECH };
enum { FAC_PLAYER, FAC_PIRATE, FAC_TRIBE, FAC_OUTLANDER, FAC_MECH, FAC_WILD, FAC_COUNT };
enum { SPC_DEER, SPC_WOOLOX, SPC_BOAR, SPC_HARE, SPC_SQUIRREL, SPC_IBEX, SPC_ALPACA, SPC_CAMEL, SPC_CARIBOU, SPC_WOLF, SPC_BEAR, SPC_POLARBEAR,
       SPC_COUGAR, SPC_FOX, SPC_ARCTICFOX, SPC_COW, SPC_PIG, SPC_DOG, SPC_CAT, SPC_GLIMMERHORN, SPC_BLASTBACK, SPC_RAT, SPC_HORSE, SPC_CHICKEN,
       SPC_TORTOISE, SPC_COUNT };
enum { MK_REAPER, MK_PIKEMAN, MK_CRAWLER, MK_COUNT };

enum {
    JB_NONE, JB_GOTO, JB_WAIT, JB_WANDER, JB_HAUL, JB_DELIVER, JB_BUILD, JB_DECONSTRUCT, JB_MINE, JB_SOW, JB_HARVEST, JB_CUT, JB_EAT,
    JB_SLEEP, JB_JOY, JB_BILL, JB_RESEARCH, JB_TEND, JB_RESCUE, JB_CAPTURE, JB_FEED, JB_CHAT_PRISONER, JB_HUNT, JB_TAME, JB_SLAUGHTER,
    JB_GATHER, JB_CLEAN, JB_FIREFIGHT, JB_REPAIR, JB_REFUEL, JB_BURY, JB_EQUIP, JB_WEAR, JB_ATTACK, JB_FLEE, JB_SOCIAL, JB_MENTAL,
    JB_TRADE, JB_GRAZE, JB_PREDATE, JB_EXIT, JB_ROOF, JB_DELIVER_FLOOR, JB_BUILD_FLOOR, JB_LAYDOWN, JB_STEAL, JB_KIDNAP, JB_TANTRUM,
    JB_DROP, JB_COUNT
};
enum { JOY_WALK, JOY_SKYGAZE, JOY_SOCIAL, JOY_HORSESHOES, JOY_CHESS, JOY_BILLIARDS, JOY_TV, JOY_CAMPFIRE, JOY_COUNT };

enum { RS_STONECUT, RS_SMITHING, RS_LONGBLADES, RS_COMPLEXFURN, RS_ELECTRICITY, RS_BATTERIES, RS_SOLAR, RS_WIND, RS_AIRCON,
       RS_PASSIVECOOL, RS_HYDROPONICS, RS_SUNLAMP, RS_MACHINING, RS_GUNSMITH, RS_BLOWBACK, RS_GASOP, RS_PRECISION, RS_FLAK,
       RS_MICROELEC, RS_FABRICATION, RS_AUTODOORS, RS_TURRETS, RS_STERILE, RS_HOSPITALBED, RS_MEDPROD, RS_PULSE, RS_IRONSILK,
       RS_TRAILRATION, RS_CARPETS, RS_CONCRETE, RS_BILLIARDS, RS_TV, RS_RECURVE, RS_COMMS, RS_COUNT };

enum { RC_MEAL_SIMPLE, RC_MEAL_FINE, RC_MEAL_LAVISH, RC_TRAILMIX, RC_KIBBLE, RC_BUTCHER, RC_BLOCKS, RC_COMPONENT, RC_MEDICINE,
       RC_TSHIRT, RC_SHIRT, RC_PANTS, RC_JACKET, RC_DUSTER, RC_PARKA, RC_TRIBAL, RC_TUQUE, RC_WIDEHAT, RC_HOOD,
       RC_KNIFE, RC_CLUB, RC_SPEAR, RC_MACE, RC_LONGSWORD, RC_AXE, RC_HELMET,
       RC_REVOLVER, RC_AUTOPISTOL, RC_BOLTRIFLE, RC_SHOTGUN, RC_ASSAULT, RC_LMG, RC_SNIPER, RC_FLAKVEST, RC_FLAKHELM,
       RC_SHORTBOW, RC_RECURVE, RC_PULSE, RC_SCULPT_S, RC_SCULPT_L, RC_TRIBAL_SPOT, RC_CLUB_SPOT, RC_COUNT };
enum { ING_NONE, ING_ITEM, ING_RAWFOOD, ING_MEAT, ING_VEG, ING_CORPSE, ING_CHUNK, ING_TEXTILE, ING_METAL, ING_ARTSTUFF, ING_WOODY };
enum { BILL_COUNT, BILL_UNTIL, BILL_FOREVER };

enum { BIO_TEMPERATE, BIO_BOREAL, BIO_TUNDRA, BIO_ARID, BIO_DESERT, BIO_JUNGLE, BIO_COUNT };
enum { WX_CLEAR, WX_FOG, WX_RAIN, WX_THUNDER, WX_FIRESTORM, WX_SNOW, WX_BLIZZARD, WX_COUNT };
enum { CD_SOLARFLARE, CD_ECLIPSE, CD_HEATWAVE, CD_COLDSNAP, CD_ASH, CD_DREAD, CD_CALM, CD_AURORA, CD_COUNT };
enum { LT_GOOD, LT_NEUTRAL, LT_THREAT, LT_DEATH };
enum { LC_NONE, LC_JOIN, LC_FUGITIVE, LC_CAPSULE, LC_TRADER };
enum { LORD_ASSAULT, LORD_TRADE, LORD_VISIT, LORD_FLEE, LORD_MANHUNT, LORD_FUGITIVE_CHASE };
enum { ZN_NONE, ZN_STOCK, ZN_DUMP, ZN_GROW };
enum { AREA_HOME = 1, AREA_A1 = 2, AREA_A2 = 4, AREA_A3 = 8, AREA_ROOF = 16, AREA_NOROOF = 32, AREA_SNOWCLEAR = 64 };
enum { DS_NONE, DS_MINE, DS_SMOOTH };
enum { PD_NONE, PD_HUNT, PD_TAME, PD_SLAUGHTER };
enum { OPT_GOTO, OPT_ATTACK, OPT_RESCUE, OPT_CAPTURE, OPT_TEND, OPT_EQUIP, OPT_WEAR, OPT_EAT, OPT_HAUL, OPT_MINE, OPT_BUILD, OPT_CUT, OPT_HARVEST, OPT_TRADE, OPT_CHAT, OPT_DROPCARRY, OPT_COUNT };
enum { MED_NONE, MED_HERBAL, MED_NORMAL, MED_BEST };
enum { STY_CASSIA, STY_PIA, STY_RORY, STORY_COUNT };
enum { SCN_CRASH, SCN_TRIBE, SCN_RICH, SCN_COUNT };

typedef struct { uint8_t type, part, perm, pad; float sev, tendQ; int tendT; float immune; int infT; } Hediff;
typedef struct { uint8_t type, stack; int16_t other; int ticks; } Thought;

typedef struct {
    uint8_t used, kind, species, faction, gender, body, head, hair, dead, downed, drafted, dir, ntraits, nth, nhd, mental;
    uint8_t prisoner, guest, tame, medPolicy, fireAtWill, areaMask, bubbleKind, selfTend, pdesig, carried, pad2, pad3;
    Color skin, hairc;
    char first[16], nick[16], last[16];
    int16_t age, child, adult;
    int8_t traits[3];
    uint8_t skill[SK_COUNT], passion[SK_COUNT];
    float xp[SK_COUNT];
    uint32_t noWork;
    float food, rest, joy, comfort, beauty, outdoors, mood, moodTarget;
    Thought th[MAXTHOUGHT];
    Hediff hd[MAXHEDIFF];
    float pain, conscious, moving, manip, sight, breath, bleed, partHP[BP_COUNT];
    int16_t weapon, apparel[AP_SLOTS], carry, bed, master, lord, target, lover, x, y, nx, ny, plen, ppos;
    float fx, fy, moveT, moveTotal;
    Job job;
    uint16_t path[MAXPATH];
    uint8_t pri[WK_COUNT], sched[24];
    int mentalT, aimT, cooldown, burst, interactT, idleT, spawnTick, lastHitT, bubbleT, joyKind, statusT, dangerT, jobFailT;
    float resistance, wild, prodT, bodySize, burnT, hitFlash, recoil, kidnapT;
    int16_t lastAttacker, pad4;
    int ignTile[6], ignT[6];
    char status[48];
} Pawn;

typedef struct {
    uint8_t used, def, stuff, quality, forbidden, pad0;
    int16_t count, hp, holder, resv, corpse, inBld;
    int32_t tile;
    float rot;
} Item;

typedef struct {
    uint8_t used, def, stuff, rot, state, faction, powerOn, powered, holdOpen, forPrisoners, medical, color, nbills, quality, decon, pad;
    int16_t x, y, w, h, net, resv, owner[2], bills[MAXBENCHBILL], turretTarget, contents;
    int16_t have[3];
    float hp, hpMax, work, total, stored, fuel, open, target, angle, anim;
    int openT, cooldown, burst, built;
} Bld;

typedef struct { uint8_t used, recipe, mode, suspended; int16_t count, target, done, bench; float radius; uint8_t stuff, pad[3]; } Bill;
typedef struct { uint8_t used, type, prio, plant, allowSow, pad[3]; char name[24]; uint64_t filter[2]; int cells; } Zone;
typedef struct { int cells, outdoors, roofed, role, open; float temp, beauty, clean, wealth, imp; int cx, cy; } Room;
typedef struct { uint8_t used, type, faction, stage; int startTick, stageTick, targetTile, exitTile, members, lost, traderKind, goodsSeed; } Lord;
typedef struct { uint8_t used, type, choice, read; char title[64]; char text[700]; int tile, pawn, tick, extra; } Letter;
typedef struct { char name[40]; int goodwill, hostile, everHostile; Color color; char leader[32]; } Faction;
typedef struct { uint8_t def, stuff, quality; int count; } TradeItem;

typedef struct {
    uint32_t magic, version, size;
    char colonyName[32];
    int seed, storyteller, difficulty, biome, scenario, W, H;
    int64_t tick;
    int speed;
    uint8_t terrain[MAXT], rockType[MAXT], rock[MAXT], ore[MAXT];
    uint16_t rockHP[MAXT];
    uint8_t floor[MAXT], floorStuff[MAXT], roof[MAXT], fog[MAXT], zone[MAXT], area[MAXT], desig[MAXT];
    uint8_t plant[MAXT], plantFlags[MAXT];
    float growth[MAXT];
    uint8_t filth[MAXT], filthAmt[MAXT], snow[MAXT], fire[MAXT], conduit[MAXT];
    int16_t bldAt[MAXT], itemAt[MAXT], roomOf[MAXT], resv[MAXT];
    uint8_t fbDef[MAXT], fbStuff[MAXT], fbHave[MAXT], roofWork[MAXT];
    float fbWork[MAXT];
    uint8_t elevation[MAXT];
    Pawn pawns[MAXPAWN];
    Item items[MAXITEM];
    Bld blds[MAXBLD];
    Zone zones[MAXZONE];
    Bill bills[MAXBILL];
    Lord lords[MAXLORD];
    Letter letters[MAXLETTER];
    Faction fac[FAC_COUNT];
    float research[RS_COUNT];
    uint8_t researched[RS_COUNT];
    int curResearch;
    int weather, prevWeather;
    float weatherT, weatherDur, weatherBlend, wind, outdoorTemp, tempDrift;
    int cond[CD_COUNT];
    float threatTimer, miscTimer, bigTimer, storyAdapt;
    int64_t lastThreatTick;
    int nletters, daysPassed, raids, deaths, joins, wealthItems, wealthBlds, lastAutosaveDay, devMode, godMode;
    int tradeLord, tradeTrader;
    TradeItem trade[MAXTRADE];
    int ntrade;
    float camX, camY, camZoom;
    int startTile, firstRaidDone, colonyLostTick;
    int stuffSel[BD_COUNT];
    char logText[MAXLOG][80];
    int logTick[MAXLOG];
    int nlog;
} Game;

extern Game *G;

typedef struct {
    const char *name, *plural;
    int spr, stack, cat, flags, stuff;
    float value, nutrition, rotDays, mass;
    int tint;
} ItemDef;
typedef struct { const char *name; Color col; float hp, beauty, work, value, flam, armorSharp, armorBlunt, insCold; int cats, itemDef; } StuffDef;
typedef struct {
    const char *name, *desc;
    int cat, w, h, spr, spr2, flags, stuffCats, stuffCost, costItem[3], costCount[3], research;
    float work, hp, beauty, comfort, value, power, fuelCap, fuelRate, light, cover, pathCost, heat;
    int joy, iox, ioy;
} BldDef;
typedef struct {
    const char *name;
    int kind, sprs[3], harvestItem, harvestCount, woodYield, sowable, research, leafless;
    float growDays, minFert, nutrition, beauty, pathCost, cover, flam, minTemp, scale;
    int sowSkill;
} PlantDef;
typedef struct {
    const char *name, *plural;
    int spr;
    float size, speed, hunger, wild, manhunt, hp, meat, attack, cooldown, scale;
    int leather, dmgType, predator, herbivore, product, productDays, productCount, biomes, packAnimal, lifeYears, nuzzle;
} SpeciesDef;
typedef struct {
    const char *name;
    int range, warmup, cooldown, burst, burstGap, dmg, dmgType, projSpeed, spr, melee, sound;
    float ap, acc[4];
} WeaponDef;
typedef struct { const char *name; int slot, sprBase, hat; float armorSharp, armorBlunt, insCold, insHeat; int stuffCats, stuffCost; } ApparelDef;
typedef struct {
    const char *name;
    unsigned long long benches;
    int ingType[3], ingItem[3], ingCount[3], outItem, outCount, skill, research, stuffSlot, minSkill, workType;
    float work;
} RecipeDef;
typedef struct { const char *name, *desc; int cost, pre[2], tech, gx, gy, bench; } ResearchDef;
typedef struct { const char *name, *desc; int conflictGroup; float mood; } TraitDef;
typedef struct { const char *title, *shortTitle, *desc; int skills[3], amounts[3]; uint32_t noWork; int adult; } Backstory;
typedef struct { const char *label; float mood; int duration, stackMax, social; } ThoughtDef;
typedef struct { const char *name, *desc; float tempAvg, tempAmp, plantDensity, rain, sand, marsh, gravel, hills; int plants[12], plantW[12], animals[10], animalW[10], rocks[3]; Color tint; } BiomeDef;
typedef struct { const char *label; float maxHP, coverage; int parent, inner; } BodyPartDef;
typedef struct { const char *name; float bleed, pain, heal; int dmgType; const char *label, *tendLabel; } HediffDef;
typedef struct { const char *name, *desc, *work; int skills[2]; } WorkDef;

extern const ItemDef ITEMS[IT_COUNT];
extern const StuffDef STUFF[ST_COUNT];
extern const BldDef BLDS[BD_COUNT];
extern const PlantDef PLANTS[PL_COUNT];
extern const SpeciesDef SPECIES[SPC_COUNT];
extern const SpeciesDef MECHS[MK_COUNT];
extern const WeaponDef WEAPONS[IT_COUNT];
extern const ApparelDef APPAREL[IT_COUNT];
extern const RecipeDef RECIPES[RC_COUNT];
extern const ResearchDef RESEARCH[RS_COUNT];
extern const TraitDef TRAITS[TRT_COUNT];
extern const Backstory CHILDHOODS[];
extern const Backstory ADULTHOODS[];
extern const int NCHILD, NADULT;
extern const ThoughtDef THOUGHTS[TH_COUNT];
extern const BiomeDef BIOMES[BIO_COUNT];
extern const BodyPartDef BODY[BP_COUNT];
extern const HediffDef HEDIFFS[HD_COUNT];
extern const WorkDef WORKS[WK_COUNT];
extern const char *SKILL_NAMES[SK_COUNT];
extern const char *TERRAIN_NAMES[TR_COUNT];
extern const float TERRAIN_FERT[TR_COUNT];
extern const int TERRAIN_COST[TR_COUNT];
extern const char *FLOOR_NAMES[FL_COUNT];
extern const char *ROCK_NAMES[RK_COUNT];
extern const char *ORE_NAMES[ORE_COUNT];
extern const char *QUALITY_NAMES[QL_COUNT];
extern const char *WEATHER_NAMES[WX_COUNT];
extern const char *COND_NAMES[CD_COUNT];
extern const char *MENTAL_NAMES[MS_COUNT];
extern const char *JOY_NAMES[JOY_COUNT];
extern const char *SEASON_NAMES[4];
extern const char *STORY_NAMES[STORY_COUNT];
extern const char *STORY_DESC[STORY_COUNT];
extern const char *DIFF_NAMES[6];
extern const char *DIFF_DESC[6];
extern const char *SCN_NAMES[SCN_COUNT];
extern const char *SCN_DESC[SCN_COUNT];
extern const char *AC_NAMES[AC_COUNT];
extern const int FLOOR_COST_ITEM[FL_COUNT], FLOOR_COST[FL_COUNT], FLOOR_RESEARCH[FL_COUNT];
extern const float FLOOR_BEAUTY[FL_COUNT], FLOOR_WORK[FL_COUNT];
extern const Color BED_COLORS[8];
extern const char *MALE_NAMES[], *FEMALE_NAMES[], *LAST_NAMES[], *NICKNAMES[];
extern const int NMALE, NFEMALE, NLAST, NNICK;

extern int SW, SH;
extern float UIS;
extern Font FONT, FONTB;
extern Texture2D ATLAS, TERRTEX;
extern int devTyped;
extern int screen;
extern float realTime;
extern int simTicksThisFrame;

typedef struct { float volMaster, volMusic, volSfx, uiScale; int edgePan, autosaveDays, fullscreen, showFps, lastSlot; } Settings;
extern Settings SV;

enum { SCR_TITLE, SCR_STORY, SCR_SITE, SCR_CHARS, SCR_GAME, SCR_LOADING };

typedef struct { float x, y, tx, ty, vx, vy, t, life, size, rot; int kind, hit, dmg, dmgType, shooter, target, wpn; float ap; Color col; } Proj;
typedef struct { float x, y, vx, vy, t, life, size, rot, vr; int kind, spr; Color col; char text[24]; } Mote;
extern Proj PROJ[MAXPROJ];
extern Mote MOTES[MAXMOTE];

static inline int IDX(int x, int y) { return y * G->W + x; }
static inline int INB(int x, int y) { return x >= 0 && y >= 0 && x < G->W && y < G->H; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline int TX(int t) { return t % G->W; }
static inline int TY(int t) { return t / G->W; }

uint32_t rnd_u32(void);
float rndf(void);
int rndi(int n);
int rndr(int a, int b);
float rnd_range(float a, float b);
int chance(float p);
void rnd_seed(uint32_t s);
float noise2(float x, float y, int seed);
float fbm2(float x, float y, int oct, int seed);
float dist_t(int a, int b);
int dist2_t(int a, int b);
const char *tfmt(const char *fmt, ...);
void str_copy(char *dst, const char *src, int n);

void defs_init(void);
int stuff_item(int st);
int item_stuff(int it);
int chunk_for_rock(int rk);
int block_for_rock(int rk);
int stuff_for_rock(int rk);
const char *item_label(const Item *it);
const char *item_def_name(int def, int stuff);
float item_value(const Item *it);
int item_cat(const Item *it);
const char *pawn_name(const Pawn *p);
const char *pawn_full_name(const Pawn *p);
const char *pawn_kind_label(const Pawn *p);
const char *bld_label(const Bld *b);
float season_temp(int64_t tick);
int season_of(int64_t tick);
int hour_of(int64_t tick);
int day_of_year(int64_t tick);
int year_of(int64_t tick);
const char *date_string(int64_t tick);
float sun_level(int64_t tick);

void map_generate(int biome, int W, int H, int seed);
void map_reveal_from(int t);
void map_unfog(int t);
void map_dirty_path(void);
void map_dirty_rooms(void);
void map_dirty_power(void);
void map_dirty_light(void);
void map_dirty_tex(void);
void map_tick(void);
void map_update_rooms(void);
void map_update_power(void);
void map_update_light(void);
void map_update_snow_tex(void);
int map_passable(int t);
int map_standable(int t);
int map_walkcost(int t);
int map_is_wall(int t);
int map_blocks_sight(int t);
int map_outdoors(int t);
int map_roofed(int t);
float map_temp(int t);
float map_glow(int t);
float map_sky_glow(void);
float map_fertility(int t);
int map_reach(int t);
int map_reachable(int from, int to);
int map_adjacent_standable(int from, int target, int *out);
int map_nearest_free(int t, int def, int maxR);
void map_set_fire(int t, int amt);
void map_add_filth(int t, int type, int amt);
float map_beauty_at(int t);
void map_mine_tile(int t, Pawn *byp);
void map_set_plant(int t, int def, float growth, int flags);
void map_kill_plant(int t);
int map_room(int t);
int map_choose_start(void);
const char *room_role_name(int role);
const char *room_imp_name(float imp);
void map_spawn_initial(void);
void map_roof_collapse_check(int t);
int map_roof_supported(int t);
void map_after_load(void);
void map_spawn_wildlife(int count);
extern uint8_t PATHCOST[MAXT];
extern int REACH[MAXT];
extern float GLOW[MAXT];
extern float SKYGLOW;
extern int pathDirty, roomsDirty, powerDirty, lightDirty, texDirty, nRooms;
extern Room ROOMS[MAXROOM];
typedef struct { float prod, use, stored, cap; int nbat, ok; } PowerNet;
extern PowerNet NETS[MAXNET];
extern int nNets;

int path_find(int from, int to, int adjacentOk, int faction, uint16_t *out, int maxLen, int *len);

int item_alloc(void);
void things_store_dirty(void);
int item_spawn(int def, int count, int tile, int stuff, int quality);
int item_spawn_near(int def, int count, int tile, int stuff, int quality);
void item_destroy(int i);
void item_place(int i, int tile);
void item_unplace(int i);
int item_split(int i, int count);
int item_at(int t);
int bld_at(int t);
int bld_create(int def, int stuff, int x, int y, int rot, int state, int faction);
void bld_destroy(int b, int leaveResources, int byDamage);
void bld_finish(int b);
void bld_damage(int b, float dmg, int attacker);
void bld_footprint(int def, int rot, int *w, int *h);
int bld_interact_tile(const Bld *b);
int bld_can_place(int def, int x, int y, int rot, int forBlueprint);
int bld_is_powered(const Bld *b);
int bld_needs_material(const Bld *b, int *item, int *count);
int bld_cost_item(const Bld *b, int slot);
int bld_cost_count(const Bld *b, int slot);
int bld_link_mask(int t, int def);
int zone_create(int type);
void zone_delete(int z);
int zone_accepts(int z, const Item *it);
int stock_best_cell(const Item *it, int from, int minPrio, int *prio);
int stock_priority_at(int t, const Item *it);
int count_item(int def);
int count_food(void);
float colony_wealth(void);
void haul_drop_carry(Pawn *p);
int find_item(Pawn *p, int (*pred)(const Item *, void *), void *ud, int maxDist, int *bestOut);
int bill_create(int bench, int recipe);
void bill_delete(int bill);
int recipe_available(int r);
int bench_accepts_recipe(int bench, int r);
int research_done(int r);
int research_available(int r);
int bld_available(int def);
int floor_available(int f);

int pawn_create(int kind, int species, int faction);
void pawn_generate_human(Pawn *p, int faction, int minAge, int maxAge);
void pawn_generate_animal(Pawn *p, int species);
void pawn_generate_mech(Pawn *p, int mk);
int pawn_spawn(int idx, int tile);
void pawn_despawn(Pawn *p);
void pawn_kill(Pawn *p, int killer, const char *cause);
void pawn_tick(Pawn *p);
void pawn_needs_tick(Pawn *p, int dt);
void pawn_health_tick(Pawn *p, int dt);
void pawn_update_capacities(Pawn *p);
void pawn_add_thought(Pawn *p, int th, int other);
float pawn_thought_mood(const Pawn *p, int i);
int pawn_situational(Pawn *p, int *ths, float *vals, int max);
void pawn_mood_target(Pawn *p);
float pawn_break_threshold(const Pawn *p, int level);
int pawn_has_trait(const Pawn *p, int tr);
float pawn_work_speed(const Pawn *p, int skill);
void pawn_learn(Pawn *p, int sk, float xp);
float pawn_move_speed(const Pawn *p);
int pawn_is_colonist(const Pawn *p);
int pawn_hostile_to(const Pawn *a, const Pawn *b);
int pawn_can_work(const Pawn *p, int wk);
int pawn_needs_tend(const Pawn *p);
int pawn_in_bed(const Pawn *p);
void pawn_damage(Pawn *p, float dmg, int dmgType, int attacker, float ap, int part);
void pawn_add_hediff(Pawn *p, int type, int part, float sev);
int pawn_find_hediff(const Pawn *p, int type);
void pawn_tend(Pawn *p, Pawn *doc, int medItem);
float pawn_temp_min(const Pawn *p);
float pawn_temp_max(const Pawn *p);
void pawn_equip(Pawn *p, int item);
void pawn_wear(Pawn *p, int item);
void pawn_drop_equipment(Pawn *p, int all);
const char *pawn_activity(Pawn *p);
void pawn_start_mental(Pawn *p, int ms);
void pawn_end_mental(Pawn *p);
int pawn_comfort_seat(const Pawn *p);
float pawn_market_value(const Pawn *p);
void pawn_set_status(Pawn *p, const char *s);
int pawn_tile(const Pawn *p);
void pawn_teleport(Pawn *p, int tile);
int pawn_at(int tile, int skip);
void pawn_recruit(Pawn *p);
int pawn_sched_now(const Pawn *p);
int pawn_capable_violence(const Pawn *p);
float pawn_armor(const Pawn *p, int part, int sharp);
void pawn_log(const char *fmt, ...);
extern const int AREA_BITS[5];

void ai_think(Pawn *p);
void ai_job_tick(Pawn *p);
void ai_end_job(Pawn *p, int success);
void ai_start(Pawn *p, int type);
int ai_move_tick(Pawn *p);
int ai_path_to(Pawn *p, int tile, int adjacent);
void ai_interrupt(Pawn *p);
int ai_try_job_on(Pawn *p, int tile, int forcedWork);
int ai_float_options(Pawn *p, int tile, char labels[][64], int *types, int max);
void ai_force_option(Pawn *p, int tile, int opt);
int ai_ignored(Pawn *p, int tile);
void ai_ignore(Pawn *p, int tile);
int ai_find_bed(Pawn *p, int forPatient);
int ai_reserved(int tile);
void ai_release_all(Pawn *p);

void combat_tick(Pawn *p);
int combat_can_shoot(Pawn *a, Pawn *b);
int combat_los(int a, int b);
float combat_hit_chance(Pawn *a, int targetTile, int *coverBld);
void combat_shoot(Pawn *a, int targetTile, int targetPawn);
void combat_melee(Pawn *a, Pawn *b);
void combat_explode(int tile, float radius, float dmg, int dmgType, int instigator);
void proj_tick(void);
void turret_tick(Bld *b);
int combat_weapon(const Pawn *p);
float combat_range(const Pawn *p);
int combat_nearest_enemy(Pawn *p, float maxDist, int needLOS);
void lord_tick(void);
int lord_create(int type, int faction, int target);
void fire_tick(void);
int map_fire_count(void);
int map_fire_tile(int k);
void ai_reset_reservations(void);
void work_invalidate(void);
int ai_find_bed(Pawn *p, int forPatient);
extern int itemsHigh, bldsHigh;

void story_tick(void);
void story_init(void);
void incident_fire(int inc, float points, int forced);
const char *incident_name(int inc);
int incident_count(void);
void letter_add(int type, const char *title, const char *text, int tile, int pawn, int choice);
void letter_resolve_fugitive(int li, int accept);
void message_add(const char *text, Color c);
void alerts_update(void);
int alerts_count(void);
const char *alert_text(int i, Color *c, int *tile, char *tip, int tipN);
void trade_open(int lord, int trader);
void trade_generate(int kind, int seed);
float trade_price(int def, int stuff, int quality, int buying);
void faction_init(void);
float story_threat_points(void);

void render_init(void);
void render_world(Camera2D cam);
void render_world_overlays(Camera2D cam);
void render_pawn(const Pawn *p, float x, float y, float scale, int dir, int portrait, Color tint);
void render_portrait(const Pawn *p, Rectangle r);
void render_sprite(int spr, float x, float y, float w, float h, float rot, Color tint, int flip);
void render_sprite_fit(int spr, Rectangle r, Color tint);
void render_item_icon(int def, int stuff, Rectangle r);
void render_bld_icon(int def, int stuff, Rectangle r);
void mote_add(int kind, float x, float y, const char *text, Color c);
void mote_tick(float dt);
void render_unload(void);
void render_settle(void);
Color stuff_color(int st);
Color item_tint(int def, int stuff);
extern Shader TERRAIN_SHADER;
extern RenderTexture2D LIGHT_RT;

void audio_init(void);
void audio_frame(float dt);
void sfx_play(int id, float vol, float pitch);
void sfx_at(int id, float x, float y, float vol);
void music_init(void);
void music_frame(float dt, int combat, int inGame);
enum { SFX_CLICK, SFX_HOVER, SFX_DRAG, SFX_PLACE, SFX_CANCEL, SFX_ERROR, SFX_LETTER_GOOD, SFX_LETTER_BAD, SFX_LETTER_NEUTRAL, SFX_DEATH,
       SFX_HAMMER, SFX_SAW, SFX_MINE, SFX_CHOP, SFX_HARVEST, SFX_EAT, SFX_PISTOL, SFX_RIFLE, SFX_SHOTGUN, SFX_AUTO, SFX_BOW,
       SFX_PULSE, SFX_PUNCH, SFX_SLASH, SFX_IMPACT, SFX_EXPLODE, SFX_DOOR, SFX_THUNDER, SFX_RAIN, SFX_FIRE, SFX_DRAFT, SFX_COIN,
       SFX_RESEARCH, SFX_COUNT };

void ui_init(void);
void ui_frame(float dt);
void ui_game(float dt, Camera2D *cam);
void ui_world_input(Camera2D *cam, float dt);
void ui_draw_world_tools(Camera2D cam);
int ui_blocked(void);
void ui_select_pawn(int i);
void ui_clear_selection(void);
void ui_open_letter(int i);
void ui_jump(int tile);
void ui_open_trade(void);
void ui_open_dialog_ext(int kind, int arg);
void ui_title(float dt);
void ui_story(float dt);
void ui_site(float dt);
void ui_chars(float dt);
void ui_text(const char *s, float x, float y, float size, Color c);
void ui_text_b(const char *s, float x, float y, float size, Color c);
float ui_text_w(const char *s, float size);
int ui_text_wrap(const char *s, Rectangle r, float size, Color c, int draw);
extern int selPawns[64], nSelPawns, selItem, selBld, selZone, selPlant, selTile;
extern Camera2D CAM;

int save_game(int slot);
int load_game(int slot);
int save_info(int slot, char *out, int n);
void settings_load(void);
void settings_save(void);
const char *save_dir(void);

void game_new(void);
void game_start_map(void);
void game_tick(void);
void game_frame(float dt);
void game_title_map(void);
extern int quitRequested;
extern float simLoad;
extern Pawn NEWCOLONISTS[8];
extern int nNewColonists;
extern int newStoryteller, newDifficulty, newBiome, newMapSize, newScenario, newSeason;
extern char newColonyName[32];
extern int newSeed;

void upd_boot(void);
void upd_start(void);
int upd_state(void);
const char *upd_remote(void);
void upd_restart(void);
const char *upd_local_version(void);
enum { U_IDLE, U_CHECKING, U_UPTODATE, U_DOWNLOADING, U_READY, U_FAILED, U_OFFLINE };

#endif
