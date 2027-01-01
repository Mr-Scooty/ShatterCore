-- Dragon Soul, normal approaches to the Maw of Go'rath and Maw of Shu'ma.
-- Complete the unused 25-player templates, retaining their larger health pools.
UPDATE `creature_template` SET `difficulty_entry_1`=`entry`+1 WHERE `entry` IN (57875,57877,57890);
UPDATE `creature_template` SET `difficulty_entry_1`=57429 WHERE `entry`=57387;
UPDATE `creature_template` d JOIN `creature_template` c ON d.`entry`=c.`difficulty_entry_1`
SET d.`minlevel`=c.`minlevel`,
    d.`maxlevel`=c.`maxlevel`,
    d.`exp`=c.`exp`,
    d.`faction`=c.`faction`,
    d.`speed_walk`=c.`speed_walk`,
    d.`speed_run`=c.`speed_run`,
    d.`BaseAttackTime`=c.`BaseAttackTime`,
    d.`unit_flags`=c.`unit_flags`,
    d.`StaticFlags`=c.`StaticFlags`,
    d.`StaticFlags2`=c.`StaticFlags2`,
    d.`StaticFlags3`=c.`StaticFlags3`,
    d.`lootid`=c.`lootid`
WHERE c.`entry` IN (57875,57877,57890,57387);
UPDATE `creature_template` d JOIN `creature_template` c ON d.`entry`=c.`difficulty_entry_1`
SET d.`lootid`=c.`lootid` WHERE c.`entry` IN (57333,57382,57384,57386,57388);

-- Keep the Eye and Flail SmartAI. Claws need a melee-range check and a throw.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=57890;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ds_maw_claw' WHERE `entry`=57890;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ds_maw_globule' WHERE `entry` IN (57333,57382,57384,57386,57387,57388);

-- The Shadowed Globule uses the single-target version of Deep Corruption.
DELETE FROM `spell_script_names` WHERE `spell_id`=108220 AND `ScriptName`='spell_yorsahj_deep_corruption';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (108220,'spell_yorsahj_deep_corruption');
DELETE FROM `spell_proc` WHERE `SpellId`=108220;
INSERT INTO `spell_proc` (`SpellId`,`ProcFlags`,`SpellTypeMask`,`Chance`) VALUES (108220,0x88800,0x2,100);

-- Reconstructed placements, with the entry and return portals kept clear.
DELETE FROM `creature_formations` WHERE `LeaderGUID` IN (9011804,9011809,9011814,9011819,9011825,9011831);
DELETE FROM `creature_addon` WHERE `guid` IN (9011819,9011825,9011831);
DELETE FROM `waypoint_data` WHERE `id` IN (90118190,90118250,90118310);
DELETE FROM `creature` WHERE `map`=967 AND `guid` BETWEEN 9011804 AND 9011836;
INSERT INTO `creature` (`guid`,`id`,`map`,`spawnMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`curhealth`,`MovementType`) VALUES
(9011804,57890,967,3,-1815,-1921,-226.095,0,7200,0,0),
(9011805,57875,967,3,-1826,-1921,-225.187,0,7200,0,0),
(9011806,57877,967,3,-1817,-1931,-225.221,0,7200,0,0),
(9011807,57877,967,3,-1817,-1911,-225.177,0,7200,0,0),
(9011808,57877,967,3,-1807,-1921,-226.173,0,7200,0,0),
(9011809,57890,967,3,-1715,-1921,-225.208,3.1416,7200,0,0),
(9011810,57875,967,3,-1704,-1921,-224.602,3.1416,7200,0,0),
(9011811,57877,967,3,-1713,-1911,-225.333,3.1416,7200,0,0),
(9011812,57877,967,3,-1713,-1931,-224.486,3.1416,7200,0,0),
(9011813,57877,967,3,-1723,-1921,-225.805,3.1416,7200,0,0),
(9011814,57890,967,3,-1765,-1864,-225.186,4.7124,7200,0,0),
(9011815,57875,967,3,-1765,-1853,-224.593,4.7124,7200,0,0),
(9011816,57877,967,3,-1775,-1862,-225.273,4.7124,7200,0,0),
(9011817,57877,967,3,-1755,-1862,-224.296,4.7124,7200,0,0),
(9011818,57877,967,3,-1765,-1872,-225.806,4.7124,7200,0,0),
(9011819,57333,967,3,-1817,-3030,-180.439,1.5708,7200,0,2),
(9011820,57382,967,3,-1813,-3035,-180.694,1.5708,7200,0,0),
(9011821,57384,967,3,-1821,-3035,-180.485,1.5708,7200,0,0),
(9011822,57386,967,3,-1811,-3040,-180.526,1.5708,7200,0,0),
(9011823,57387,967,3,-1817,-3040,-180.436,1.5708,7200,0,0),
(9011824,57388,967,3,-1823,-3040,-180.44,1.5708,7200,0,0),
(9011825,57333,967,3,-1713,-3030,-180.426,4.7124,7200,0,2),
(9011826,57382,967,3,-1717,-3025,-180.388,4.7124,7200,0,0),
(9011827,57384,967,3,-1709,-3025,-180.433,4.7124,7200,0,0),
(9011828,57386,967,3,-1719,-3020,-180.216,4.7124,7200,0,0),
(9011829,57387,967,3,-1713,-3020,-180.278,4.7124,7200,0,0),
(9011830,57388,967,3,-1707,-3020,-180.526,4.7124,7200,0,0),
(9011831,57333,967,3,-1765,-3086,-180.617,0,7200,0,2),
(9011832,57382,967,3,-1770,-3090,-180.452,0,7200,0,0),
(9011833,57384,967,3,-1770,-3082,-180.538,0,7200,0,0),
(9011834,57386,967,3,-1775,-3092,-180.43,0,7200,0,0),
(9011835,57387,967,3,-1775,-3086,-180.389,0,7200,0,0),
(9011836,57388,967,3,-1775,-3080,-180.318,0,7200,0,0);

INSERT INTO `creature_formations` (`LeaderGUID`,`MemberGUID`,`FollowDistance`,`FollowAngle`,`GroupAI`) VALUES
(9011804,9011804,0,0,3),
(9011804,9011805,0,0,3),
(9011804,9011806,0,0,3),
(9011804,9011807,0,0,3),
(9011804,9011808,0,0,3),
(9011809,9011809,0,0,3),
(9011809,9011810,0,0,3),
(9011809,9011811,0,0,3),
(9011809,9011812,0,0,3),
(9011809,9011813,0,0,3),
(9011814,9011814,0,0,3),
(9011814,9011815,0,0,3),
(9011814,9011816,0,0,3),
(9011814,9011817,0,0,3),
(9011814,9011818,0,0,3),
(9011819,9011819,0,0,515),
(9011819,9011820,6.4,218.66,515),
(9011819,9011821,6.4,141.34,515),
(9011819,9011822,11.66,210.96,515),
(9011819,9011823,10,180,515),
(9011819,9011824,11.66,149.04,515),
(9011825,9011825,0,0,515),
(9011825,9011826,6.4,218.66,515),
(9011825,9011827,6.4,141.34,515),
(9011825,9011828,11.66,210.96,515),
(9011825,9011829,10,180,515),
(9011825,9011830,11.66,149.04,515),
(9011831,9011831,0,0,515),
(9011831,9011832,6.4,218.66,515),
(9011831,9011833,6.4,141.34,515),
(9011831,9011834,11.66,210.96,515),
(9011831,9011835,10,180,515),
(9011831,9011836,11.66,149.04,515);

INSERT INTO `creature_addon` (`guid`,`waypointPathId`) VALUES
(9011819,90118190),
(9011825,90118250),
(9011831,90118310);
INSERT INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`) VALUES
(90118190,1,-1817,-3014,-180.43),
(90118190,2,-1817,-3030,-180.439),
(90118190,3,-1817,-3046,-180.36),
(90118190,4,-1817,-3030,-180.439),
(90118250,1,-1713,-3046,-180.384),
(90118250,2,-1713,-3030,-180.426),
(90118250,3,-1713,-3014,-180.349),
(90118250,4,-1713,-3030,-180.426),
(90118310,1,-1749,-3086,-180.317),
(90118310,2,-1765,-3086,-180.617),
(90118310,3,-1781,-3086,-180.262),
(90118310,4,-1765,-3086,-180.617);

-- The captain now checks the instance directly. These were using an
-- object type mask for an encounter state and failed validation at startup.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=13252 AND `SourceEntry`=1
 AND `ConditionTypeOrReference`=32 AND `ConditionValue1` IN (5,6) AND `ConditionValue2`=3 AND `ConditionValue3`=2;

-- Include shield and periodic-heal applications. Individual HoT ticks are ignored.
UPDATE `spell_proc` SET `ProcFlags`=0x8800,`SpellTypeMask`=0x6 WHERE `SpellId` IN (105171,108220);
