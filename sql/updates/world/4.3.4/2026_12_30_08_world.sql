-- Grim Batol - normal dragonspawn and Wyrmcaller packs.
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_dragonspawn_warlord' WHERE `entry` IN (39626,39909);
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_twilight_wyrmcaller' WHERE `entry` = 39873;
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_twilight_drake' WHERE `entry` = 41095;

-- Feed Pet has a nearby-entry implicit target. Two callers must not buff the same drake.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 76816 AND `SourceGroup` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,76816,31,0,3,41095,'Feed Pet targets Twilight Drake'),
(13,1,76816,33,0,1,3,'Feed Pet targets the drake owned by the caster');
