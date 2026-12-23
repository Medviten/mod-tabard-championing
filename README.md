# mod-tabard-championing

Cataclysm's championing for every faction tabard, in every dungeon, for AzerothCore.

Wearing a faction's tabard, every kill in a dungeon that isn't grey to you gives that faction reputation: 5 for a
normal creature, 10 for an elite, 100 for a dungeon boss (configurable), with the core's reputation rate, racial
bonuses and low-level penalty applied. It comes on top of what the creature already gives, and the whole group in
reward range gets it, each for their own tabard. Kills with no XP (`CREATURE_FLAG_EXTRA_NO_XP`) and creatures with
reputation rewards turned off don't count.

Which faction a tabard champions:

- its row in the world table `mod_tabard_championing` (the battleground tabards, Argent Dawn, Tabard of Stormwind);
- else the faction the item requires reputation with (`RequiredReputationFaction`: city, Outland and custom race
  tabards), unless `TabardChampioning.UseRequiredReputation = 0`.

Tabards with WotLK's own championing aura (Argent Crusade, Ebon Blade, Kirin Tor, Wyrmrest Accord) are left to the
core, which redirects kill reputation to them in level-80 dungeons.

## Install

Clone into `modules/`, re-run CMake, build. The world table comes from `data/sql/db-world`. Copy
`conf/TabardChampioning.conf.dist` to `TabardChampioning.conf` in the server's module config folder.

To add a tabard: `INSERT INTO mod_tabard_championing (item, faction, comment) VALUES (...)`, then restart.
