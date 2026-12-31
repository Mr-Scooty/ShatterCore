-- The gong and four timed rescues in heroic Zul'Aman.
-- The last two spawns originally depicted the already sacrificed scouts.
UPDATE `creature` SET `id`=52943, `position_x`=-73.8, `position_y`=1164.6, `position_z`=5.3 WHERE `guid`=339111 AND `map`=568 AND `id`=52944;
UPDATE `creature` SET `id`=52945, `position_x`=383.7, `position_y`=1083.2, `position_z`=5.9 WHERE `guid`=292089 AND `map`=568 AND `id`=52946;
UPDATE `creature_template` SET `unit_flags`=33024, `ScriptName`='npc_zulaman_captive_scout' WHERE `entry` IN (52939,52941,52943,52945);
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry` IN (52939,52943,52945) AND `auras`='42726';
UPDATE `gameobject` SET `state`=1 WHERE `map`=568 AND `id` IN (187377,187378,187379,187380);

-- Witch Doctor T'wansi offers the quest at the entrance without the retired Budd chain.
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=29186 AND `PrevQuestID`=29184;
DELETE FROM `creature_loot_template` WHERE `Entry`=24239 AND `Item`=69264;
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`MinCount`,`MaxCount`,`Comment`) VALUES
(24239,69264,100,1,1,1,1,'Hex Lord Malacrass - The Hex Lord''s Fetish');

-- All four containers can be first, second, third or last. The instance assigns
-- their loot mode when the corresponding boss falls, even if opened later.
UPDATE `gameobject_template` SET `Data0`=57, `Data2`=0, `Data15`=1, `ScriptName`='go_zulaman_scout_reward' WHERE `entry` IN (186648,186667,186672,187021);
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (22699,22790,22797,22968);
INSERT INTO `gameobject_loot_template` (`Entry`,`Item`,`Chance`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
SELECT `Data1`,`Item`,`Chance`,`Mode`,`GroupId`,1,1,`Description` FROM `gameobject_template`
CROSS JOIN (
    SELECT 69886 AS `Item`,100 AS `Chance`,1 AS `Mode`,0 AS `GroupId`,'First rescue - Bag of Coins' AS `Description`
    UNION ALL SELECT 69584,0,2,1,'Second rescue - Recovered Cloak of Frostheim'
    UNION ALL SELECT 69585,0,2,1,'Second rescue - Wristwraps of Madness'
    UNION ALL SELECT 69586,0,2,1,'Second rescue - Two-Toed Boots'
    UNION ALL SELECT 69587,0,2,1,'Second rescue - Chestplate of Hubris'
    UNION ALL SELECT 69588,0,2,1,'Second rescue - Skullcrusher Warboots'
    UNION ALL SELECT 69589,0,4,2,'Third rescue - Leggings of Dancing Blades'
    UNION ALL SELECT 69590,0,4,2,'Third rescue - Mojo-Mender''s Gloves'
    UNION ALL SELECT 69591,0,4,2,'Third rescue - Voodoo Hexblade'
    UNION ALL SELECT 69592,0,4,2,'Third rescue - Reforged Trollbane'
    UNION ALL SELECT 69593,0,4,2,'Third rescue - Battleplate of the Amani Empire'
    UNION ALL SELECT 69747,100,8,0,'Fourth rescue - Amani Battle Bear'
) AS `Rewards` WHERE `entry` IN (186648,186667,186672,187021);

INSERT INTO `item_template_addon` (`Id`,`MinMoneyLoot`,`MaxMoneyLoot`) VALUES
(69886,400000,600000) ON DUPLICATE KEY UPDATE `MinMoneyLoot`=400000,`MaxMoneyLoot`=600000;
