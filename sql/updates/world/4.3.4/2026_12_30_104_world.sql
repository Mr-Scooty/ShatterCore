-- Sunstrider Isle. Use the build 15595 introductions and practice quests.
UPDATE quest_template_addon SET PrevQuestID=8325 WHERE ID=8329;
UPDATE quest_template SET RewardNextQuest=27091 WHERE ID=8329;
UPDATE quest_template_addon SET PrevQuestID=8329 WHERE ID=27091;
UPDATE quest_template_addon SET AllowableClasses=8 WHERE ID=10071;

-- Six trainers still had bindings for older menus. Keep the beginner
-- curricula and pair each with the gossip menu on the current template.
DELETE FROM creature_trainer WHERE (CreatureID IN (15279,15280,15283,15284) AND MenuID=0 AND OptionID=3)
 OR (CreatureID=15285 AND MenuID=6650 AND OptionID=0) OR (CreatureID=15513 AND MenuID=6652 AND OptionID=0)
 OR (CreatureID IN (15279,15280,15283,15284,15285,15513) AND MenuID BETWEEN 14136 AND 14141 AND OptionID=0);
INSERT INTO creature_trainer (CreatureID,TrainerID,MenuID,OptionID) VALUES
(15279,44,14136,0),(15280,168,14137,0),(15283,32,14138,0),
(15284,127,14139,0),(15285,17,14140,0),(15513,15,14141,0);
DELETE FROM gossip_menu_option WHERE MenuID BETWEEN 14136 AND 14141 AND OptionID=0;
INSERT INTO gossip_menu_option (MenuID,OptionID,OptionIcon,OptionText,OptionBroadcastTextID,OptionType,OptionNpcFlag) VALUES
(14136,0,3,'I am interested in mage training.',2522,5,16),
(14137,0,3,'Please teach me.',8442,5,16),
(14138,0,3,'I am interested in warlock training.',2544,5,16),
(14139,0,3,'I seek more training in the priestly ways.',7169,5,16),
(14140,0,3,'I require rogue training.',11073,5,16),
(14141,0,3,'I seek training in the ways of the Hunter.',7643,5,16);

-- Healing the Wounded. Only the priest casting Flash Heal gets credit.
UPDATE creature_template SET AIName='SmartAI' WHERE entry=44857;
DELETE FROM smart_scripts WHERE entryorguid=44857 AND source_type=0 AND id=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,action_type,action_param1,target_type,comment) VALUES
(44857,0,0,8,100,2061,33,44175,7,'Wounded Outrunner - On Flash Heal - Credit the caster');
