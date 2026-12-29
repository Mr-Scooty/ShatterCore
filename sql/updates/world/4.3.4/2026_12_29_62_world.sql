-- Winter Veil in Growless Cave. Spawn reference: TrinityCore TDB 4.4.2.26081, mapped to build 15595.

-- Event 2 - creatures
DELETE s, e FROM creature s JOIN game_event_creature e ON e.guid=s.guid WHERE e.eventEntry=2 AND s.guid BETWEEN 9101200 AND 9101204;
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,equipment_id,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(9101200,13636,0,267,1683,1,0,147.423,-208.914,153.49,0.15708,120),
(9101201,15664,0,267,1683,1,0,230.622,-295.328,151.438,3.31613,900),
(9101202,54499,0,267,1683,1,0,213.448,-267.297,145.215,3.1765,600),
(9101203,55003,0,267,1683,1,0,227.42,-294.53,151.523,6.05629,900),
(9101204,55003,0,267,1683,1,0,227.585,-296.625,151.517,0.610865,900);
INSERT INTO game_event_creature (eventEntry,guid) SELECT 2,guid FROM creature WHERE guid BETWEEN 9101200 AND 9101204;

-- The Greench and his two mounted helpers. Vehicle 949 has one seat for each throw.
UPDATE creature_template SET minlevel=88,maxlevel=88,exp=3,faction=14,DamageModifier=12,VehicleId=949,ScriptName='npc_abominable_greench' WHERE entry=54499;
UPDATE creature_template SET minlevel=85,maxlevel=85,exp=3,faction=14,unit_flags=33554432 WHERE entry IN (54509,54524,54523,54519);
UPDATE creature_template SET ScriptName='npc_greench_throw' WHERE entry IN (54523,54519);
UPDATE creature_template SET minlevel=85,maxlevel=85,exp=3,unit_flags=768 WHERE entry=55003;

DELETE FROM npc_spellclick_spells WHERE npc_entry=54499 AND spell_id=46598;
INSERT INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type) VALUES (54499,46598,1,0);
DELETE FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=54499 AND SourceEntry=46598;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(18,54499,46598,0,31,3,54509,'Only the Nasty Little Helper can board the Greench in seat 0'),
(18,54499,46598,1,31,3,54524,'Only the Wicked Little Helper can board the Greench in seat 1');
DELETE FROM vehicle_template_accessory WHERE entry=54499 AND seat_id IN (0,1);
INSERT INTO vehicle_template_accessory (entry,accessory_entry,seat_id,minion,description,summontype,summontimer) VALUES
(54499,54509,0,1,'The Abominable Greench - Nasty Little Helper',8,0),
(54499,54524,1,1,'The Abominable Greench - Wicked Little Helper',8,0);

-- Only the thrown tree may be destroyed by the secondary effect of Abominable Crush.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN (101886,102760);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(13,1,101886,0,31,3,54519,'Abominable Crush - target Winter Veil Tree'),
(13,1,102760,0,31,4,0,'Rescue Metzen Credit - target players');

-- The old reindeer dust menu ID is also used by Gordun. Give Metzen his own
-- menu and let the encounter enable gossip for the duration of the rescue.
UPDATE creature_template SET npcflag=npcflag & ~1,gossip_menu_id=91012 WHERE entry=15664;
DELETE FROM gossip_menu WHERE MenuID IN (21251,91012) AND TextID=8076;
INSERT INTO gossip_menu (MenuID,TextID) VALUES (91012,8076);
DELETE FROM gossip_menu_option WHERE MenuID IN (21251,91012) AND OptionID=0;
INSERT INTO gossip_menu_option (MenuID,OptionID,OptionText,OptionBroadcastTextID,OptionType,OptionNpcflag,ActionMenuID)
SELECT 91012,0,Text,ID,1,1,21252 FROM broadcast_text WHERE ID=11350;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup IN (21251,91012) AND SourceEntry=0 AND ConditionTypeOrReference IN (2,9);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,Comment) VALUES
(15,91012,0,0,9,6983,'Rescue Metzen - Horde daily active'),
(15,91012,0,1,9,7043,'Rescue Metzen - Alliance daily active');
UPDATE smart_scripts SET event_param1=91012 WHERE entryorguid=15664 AND source_type=0 AND event_type=62 AND event_param1=21251;
UPDATE smart_scripts SET action_param2=2,comment='Metzen the Reindeer - On gossip select - Rescue Metzen Credit'
WHERE entryorguid=15664 AND source_type=0 AND event_type=62 AND action_type=11 AND action_param1=102760;

-- Quest-specific multi-use sacks. Spell 102781 creates the stolen treats for the interacting player.
DELETE FROM gameobject_template WHERE entry IN (209497,209506);
INSERT INTO gameobject_template (entry,type,displayId,name,IconName,castBarCaption,unk1,size,Data0,Data1,Data3,Data10,Data20,Data23,AIName,ScriptName) VALUES
(209497,10,7678,'Stolen Treats','','','',2,1691,7043,3000,102781,1,1,'',''),
(209506,10,7678,'Stolen Treats','','','',2,1691,6983,3000,102781,1,1,'','');

-- Daily quests are tracked in the daily log, outside permanent quest history.
-- The Hero of the Day also remains available after receiving this year's thank you.
UPDATE quest_template_addon SET PrevQuestID=0,AllowableRaces=IF(ID IN (6984,8799),946,2098253) WHERE ID IN (6984,7045,8763,8799);
-- Move the disguise kit mail from the retired Stolen Winter Veil Treats quests.
UPDATE quest_template_addon SET RewardMailTemplateID=0,RewardMailDelay=0 WHERE ID IN (6963,7042) AND RewardMailTemplateID IN (108,117);
UPDATE quest_template_addon SET RewardMailTemplateID=IF(ID=6984,108,117),RewardMailDelay=86400 WHERE ID IN (6984,7045);
UPDATE quest_template_addon SET SpecialFlags=SpecialFlags | 1 WHERE ID IN (8763,8799);
DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN (6984,7045,8763,8799) AND ConditionTypeOrReference IN (43,8);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,Comment) VALUES
(19,6984,0,43,6983,'Smokywood Pastures - completed Horde daily'),
(19,7045,0,43,7043,'Smokywood Pastures - completed Alliance daily'),
(19,8799,0,43,6983,'The Hero of the Day - completed Horde daily'),
(19,8763,0,43,7043,'The Hero of the Day - completed Alliance daily'),
(19,8799,1,8,6984,'The Hero of the Day - Horde thank you'),
(19,8763,1,8,7045,'The Hero of the Day - Alliance thank you');
