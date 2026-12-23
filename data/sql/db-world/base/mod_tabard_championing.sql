-- Tabards whose item doesn't name its faction (RequiredReputationFaction = 0): the faction each one champions.
CREATE TABLE IF NOT EXISTS `mod_tabard_championing` (
  `item` INT UNSIGNED NOT NULL,
  `faction` INT UNSIGNED NOT NULL COMMENT 'Faction.dbc id',
  `comment` VARCHAR(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`item`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DELETE FROM `mod_tabard_championing` WHERE `item` IN (11364, 19031, 19032, 19505, 19506, 20131, 20132, 22999);
INSERT INTO `mod_tabard_championing` (`item`, `faction`, `comment`) VALUES
  (11364, 72, 'Tabard of Stormwind - Stormwind'),
  (19031, 729, 'Frostwolf Battle Tabard - Frostwolf Clan'),
  (19032, 730, 'Stormpike Battle Tabard - Stormpike Guard'),
  (19505, 889, 'Warsong Battle Tabard - Warsong Outriders'),
  (19506, 890, 'Silverwing Battle Tabard - Silverwing Sentinels'),
  (20131, 510, 'Battle Tabard of the Defilers - The Defilers'),
  (20132, 509, 'Arathor Battle Tabard - The League of Arathor'),
  (22999, 529, 'Tabard of the Argent Dawn - Argent Dawn');
