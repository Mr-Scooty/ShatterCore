-- A Disarming Distraction. These riders belong to temporary holograms.
DELETE FROM `creature` WHERE `id`=46692 AND `map`=1 AND `areaId`=5698
    AND `guid` IN (271460,273101,273134,273139,273467,273519,273520,298265);
UPDATE `creature_template` SET `ScriptName`='npc_uldum_projector',`flags_extra`=`flags_extra`|128 WHERE `entry` IN (46682,46685,46687);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_holographic_projector';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (87020,'spell_uldum_holographic_projector');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=46617 AND `id`=0;
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_cursed_engineer' WHERE `entry`=46617;
DELETE FROM `creature_text` WHERE `CreatureID`=46617 AND `GroupID` IN (0,1,2);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 46617,l.line,l.variant,b.`Text`,12,100,b.`ID`,l.scene FROM (
    SELECT 0 line,0 variant,46807 msg,'Cursed Engineer - eredar' scene UNION ALL
    SELECT 0,1,46809,'Cursed Engineer - eredar' UNION ALL
    SELECT 0,2,46810,'Cursed Engineer - eredar' UNION ALL
    SELECT 0,3,46815,'Cursed Engineer - eredar' UNION ALL
    SELECT 1,0,46811,'Cursed Engineer - mechanostrider' UNION ALL
    SELECT 1,1,46812,'Cursed Engineer - mechanostrider' UNION ALL
    SELECT 1,2,46813,'Cursed Engineer - mechanostrider' UNION ALL
    SELECT 1,3,46814,'Cursed Engineer - mechanostrider' UNION ALL
    SELECT 2,0,46816,'Cursed Engineer - Epicus' UNION ALL
    SELECT 2,1,46817,'Cursed Engineer - Epicus' UNION ALL
    SELECT 2,2,46818,'Cursed Engineer - Epicus'
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;

UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216,`ScriptName`='npc_uldum_unstable_bomb_bot' WHERE `entry`=46888;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=46888 AND `spell_id`=87365;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (46888,87365,1,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=46888 AND `SourceEntry`=87365;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(18,46888,87365,9,27761,'Disarm Bomb Bot - A Disarming Distraction');

-- Projector pulses and the Mech Control Scrambler target only the
-- corresponding engineers or Twizzleflux the Insane.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (87122,87125,87126,87368);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,87122,31,3,46617,'Eredar hologram - Cursed Engineer'),
(13,1,87125,31,3,46617,'Mechanostrider hologram - Cursed Engineer'),
(13,1,87126,31,3,46617,'Epicus hologram - Cursed Engineer'),
(13,1,87368,31,3,46587,'Mech Control Scrambler - Twizzleflux the Insane');

-- Core Access Codes. The returning expedition confronts Twizzleflux
-- before the three gnomes succumb to the Curse of the Tombs.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_twizzleflux' WHERE `entry`=46587;
DELETE FROM `creature_text` WHERE (`CreatureID`=46587 AND `GroupID` BETWEEN 0 AND 4) OR (`CreatureID`=46920 AND `GroupID` IN (0,1));
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT l.npc,l.line,0,b.`Text`,l.chat,100,b.`ID`,'Core Access Codes' FROM (
    SELECT 46920 npc,0 line,46942 msg,14 chat UNION ALL
    SELECT 46920,1,46943,14 UNION ALL
    SELECT 46587,0,46957,14 UNION ALL
    SELECT 46587,1,46944,14 UNION ALL
    SELECT 46587,2,46945,14 UNION ALL
    SELECT 46587,3,46941,14 UNION ALL
    SELECT 46587,4,46962,42
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;

-- Hacking the Wibson. The Maintenance Tools already drop a quest-bound
-- axe. Use the mainframe's passenger seat only while the player has it.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_wibson_mainframe',`npcflag`=`npcflag`|16777216 WHERE `entry`=46715;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=46715 AND `spell_id`=46598;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (46715,46598,1,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=46715 AND `SourceEntry`=46598;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(18,46715,46598,9,27778,0,'Wibson Mainframe - Hacking the Wibson'),
(18,46715,46598,2,62621,1,'Wibson Mainframe - Maintenance Axe');
