-- Shadowfang Keep, normal (map 33). JournalEncounterItem, build 15595,
-- encounters 96-100. Roll one item per boss independently of class objectives.
-- Springvale's group and Godfrey's reference 469640 are already correct.
DELETE FROM `creature_loot_template` WHERE
    (`Entry` = 46962 AND `Item` IN (1292,3230,6314,6323,6324,6341,6642,60876,60881))
 OR (`Entry` = 3887 AND `Item` IN (5254,5943,6319,6321,6323))
 OR (`Entry` = 46963 AND `Item` IN (1292,3230,6341,6642,63450,63452,63453,63454,63455))
 OR (`Entry` = 46964 AND `Item` IN (60877,60882));

INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`GroupId`,`Comment`) VALUES
(46962,6314,0,0,1,'Baron Ashbury - Wolfmaster Cape'),
(46962,6323,0,0,1,'Baron Ashbury - Baron''s Scepter'),
(46962,6324,0,0,1,'Baron Ashbury - Robes of Arugal'),
(3887,5254,0,0,1,'Baron Silverlaine - Rugged Spaulders'),
(3887,5943,0,0,1,'Baron Silverlaine - Rift Bracers'),
(3887,6319,0,0,1,'Baron Silverlaine - Girdle of the Blindwatcher'),
(3887,6321,0,0,1,'Baron Silverlaine - Silverlaine''s Family Seal'),
(46963,1292,0,0,1,'Lord Walden - Butcher''s Cleaver'),
(46963,3230,0,0,1,'Lord Walden - Black Wolf Bracers'),
(46963,6341,0,0,1,'Lord Walden - Eerie Stable Lantern'),
(46963,6642,0,0,1,'Lord Walden - Phantom Armor'),
(46964,60877,100,1,0,'Lord Godfrey - Godfrey''s Crystal Scope'),
(46964,60882,100,1,0,'Lord Godfrey - Tenebrous Orb');

-- Level 20 class quests. These are multi-drop items, one per eligible player.
DELETE FROM `creature_loot_template` WHERE
    (`Entry` IN (47131,47132,47134,47135,47136) AND `Item` = 60874)
 OR (`Entry` IN (3873,3875,3877,47231,47232) AND `Item` = 60875);
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`Comment`) VALUES
(47131,60874,100,1,'Frantic Geist - Deathless Sinew'),
(47132,60874,100,1,'Dark Creeper - Deathless Sinew'),
(47134,60874,100,1,'Corpse Eater - Deathless Sinew'),
(47135,60874,100,1,'Fetid Ghoul - Deathless Sinew'),
(47136,60874,100,1,'Unstable Ravager - Deathless Sinew'),
(3873,60875,100,1,'Tormented Officer - Ghostly Essence'),
(3875,60875,100,1,'Haunted Servitor - Ghostly Essence'),
(3877,60875,100,1,'Wailing Guardsman - Ghostly Essence'),
(47231,60875,100,1,'Shadowy Attendant - Ghostly Essence'),
(47232,60875,100,1,'Ghostly Cook - Ghostly Essence');
