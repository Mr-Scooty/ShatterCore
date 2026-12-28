-- UldumPhaseWreckedCamp replaces the tents and cargo around the
-- Obelisk of the Moon. Match the reveal of the burned troopers in
-- phase 338 and let the private explosion finish on the intact map.
DELETE FROM `terrain_swap_defaults` WHERE `MapId`=1 AND `TerrainSwapMap`=764;
INSERT INTO `terrain_swap_defaults` (`MapId`,`TerrainSwapMap`,`Comment`) VALUES
(1,764,'Uldum - Obelisk of the Moon after Shroud of the Makers');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=25 AND `SourceEntry`=764;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(25,764,47,28367,66,0,'Shroud of the Makers - Sabotage complete or rewarded'),
(25,764,1,94134,1,1,'Shroud of the Makers - Explosion scene finished');
