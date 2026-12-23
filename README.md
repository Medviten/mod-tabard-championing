# mod-tabard-championing

Cataclysm's championing for every faction tabard, in every dungeon and raid, for AzerothCore.

Each character chooses: `.championing on|off|status` (off by default; the WHE Options add-on has a checkbox). With it
on and a faction's tabard equipped, every kill in a dungeon or raid that isn't grey to you gives that faction
reputation, on top of what the creature already gives. The whole group in reward range gets it, each for their own
tabard and setting. Kills with no XP (`CREATURE_FLAG_EXTRA_NO_XP`) and creatures with reputation rewards turned off
don't count.

| | trash | boss |
| --- | --- | --- |
| normal dungeon | 10 | 150 |
| heroic dungeon | 15 | 250 |
| raid | 15 | 250 |

The dungeon values are Cataclysm 4.3.4's (TrinityCore TDB `creature_onkill_reward`); Cataclysm's raids gave none, so
raids use the heroic values. All are configurable, and the core's reputation rate, racial bonuses and low-level
penalty apply.

Which faction a tabard champions:

- its row in the world table `mod_tabard_championing` (the battleground tabards, Argent Dawn, Tabard of Stormwind);
- else the faction the item requires reputation with (city, Outland and custom race tabards), unless
  `TabardChampioning.UseRequiredReputation = 0`.

Those tabards need no reputation to buy or wear: their requirement is cleared in memory when the server starts
(`TabardChampioning.LiftReputationRequirements`). Clients that cached the old item data still show the requirement
until their item cache (`Cache\WDB`) is cleared.

Tabards with an equip spell (WotLK's championing tabards: Argent Crusade, Ebon Blade, Kirin Tor, Wyrmrest Accord) are
left to the core, which redirects kill reputation to them in level-80 dungeons.

## Install

Clone into `modules/`, re-run CMake, build. The world table comes from `data/sql/db-world`. Copy
`conf/TabardChampioning.conf.dist` to `TabardChampioning.conf` in the server's module config folder.
`EnablePlayerSettings = 1` in worldserver.conf keeps each character's choice.

To add a tabard: `INSERT INTO mod_tabard_championing (item, faction, comment) VALUES (...)`, then restart.
