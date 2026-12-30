-- Eversong creature abilities and conversations. Timings follow AzerothCore's
-- Eversong scripts, using the corresponding build 15595 spells.
-- Eversong Tenders have no mana pool. Trigger their one low-health heal.
UPDATE creature_template SET AIName='SmartAI' WHERE entry IN (15280,15635,15649,15650,15949,15967,16366,16367,16855);
DELETE FROM smart_scripts WHERE (source_type=0 AND entryorguid IN (15280,15635,15649,15650,15949,15967,16366,16367,16855) AND id=0)
 OR (source_type=9 AND entryorguid=1528000 AND id IN (0,1));
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,comment) VALUES
(15280,0,0,1,100,512,5000,8000,5000,8000,80,1528000,0,0,0,0,0,1,0,0,'Jesthenis Sunstriker - Converse with Matron Arena'),
(15635,0,0,2,100,1,10,30,0,0,11,12160,2,0,0,0,0,1,0,0,'Eversong Tender - Low health - Rejuvenation'),
(15649,0,0,2,100,1,5,15,0,0,11,29117,32,0,0,0,0,2,0,0,'Feral Dragonhawk Hatchling - Low health - Feather Burst'),
(15650,0,0,0,100,0,3100,3100,22800,22800,11,29117,0,0,0,0,0,2,0,0,'Crazed Dragonhawk - In combat - Feather Burst'),
(15949,0,0,0,100,0,2500,3000,9500,10000,11,6818,0,0,0,0,0,2,0,0,'Thaelis the Hungerer - In combat - Corrupted Intellect'),
(15967,0,0,2,100,1,20,40,0,0,11,7994,0,0,0,0,0,2,0,0,'Ether Fiend - Low health - Nullify Mana'),
(16366,0,0,1,100,0,8000,15000,8000,15000,10,1,5,11,18,24,25,1,0,0,'Sempstress Ambershine - Out of combat - Social emote'),
(16367,0,0,1,100,0,8000,15000,8000,15000,10,1,5,11,18,24,25,1,0,0,'Botanist Tyniarrel - Out of combat - Social emote'),
(16855,0,0,0,100,0,4500,6000,25000,26000,11,6016,0,0,0,0,0,2,0,0,'Tregla - In combat - Pierce Armor'),
(1528000,9,0,1,100,0,0,0,0,0,10,1,6,273,274,0,0,1,0,0,'Jesthenis Sunstriker - Conversation - Emote'),
(1528000,9,1,1,100,0,0,2000,0,0,10,1,6,273,274,0,0,19,15284,20,'Jesthenis Sunstriker - Conversation - Matron Arena replies');
