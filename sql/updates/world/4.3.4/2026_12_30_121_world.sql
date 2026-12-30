-- On acceptance, separate the scene from the normal garrison. Show the fires as
-- soon as the scene ends, including the trip to Stormwind before turning in.
DELETE FROM phase_area WHERE AreaId = 108 AND PhaseId = 232;
INSERT INTO phase_area (AreaId,PhaseId,Comment) VALUES (108,232,'Sentinel Hill - Rise of the Brotherhood in progress');
DELETE FROM conditions WHERE SourceTypeOrReferenceId = 26 AND SourceGroup IN (226,232) AND SourceEntry = 108 AND ConditionValue1 = 26322;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(26,232,108,47,26322,8,'Sentinel Hill - Rise of the Brotherhood in progress'),
(26,226,108,47,26322,66,'Sentinel Hill - Rise of the Brotherhood complete or rewarded');

UPDATE spell_area SET quest_start_status = 66 WHERE spell = 80005 AND area = 108 AND quest_start = 26322;
DELETE FROM spell_area WHERE spell = 79663 AND area = 108 AND quest_start = 26322;
INSERT INTO spell_area (spell,area,quest_start,flags,quest_start_status) VALUES (79663,108,26322,3,8);
UPDATE creature_template SET ScriptName = 'npc_westfall_rise_of_the_brotherhood' WHERE entry = 42750;
DELETE FROM spell_script_names WHERE spell_id = 79663 AND ScriptName = 'spell_westfall_summon_gryan';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (79663,'spell_westfall_summon_gryan');
INSERT INTO spell_custom_attr (entry,attributes) VALUES (79663,0x01000000),(79724,0x01000000)
ON DUPLICATE KEY UPDATE attributes = attributes | 0x01000000;

-- Thor is the way out after the attack.
UPDATE creature SET phaseUseFlags = 1, PhaseId = 0 WHERE guid = 275147 AND id = 523;

-- The original fires are on the perimeter. The blackguards also set the tower alight.
DELETE FROM gameobject WHERE guid BETWEEN 9106004 AND 9106008 AND id IN (204099,204095);
INSERT INTO gameobject (guid,id,map,zoneId,areaId,PhaseId,position_x,position_y,position_z,rotation3,spawntimesecs,animprogress,state) VALUES
(9106004,204099,0,40,108,226,-10502.2,1037.7,60.6,1,300,255,1),
(9106005,204099,0,40,108,226,-10509.3,1037.4,60.6,1,300,255,1),
(9106006,204099,0,40,108,226,-10511.4,1031.6,67.8,1,300,255,1),
(9106007,204099,0,40,108,226,-10498.6,1033.0,95.6,1,300,255,1),
(9106008,204095,0,40,108,226,-10505.4,1037.4,60.6,1,300,255,1);

DELETE FROM conditions WHERE SourceTypeOrReferenceId = 13 AND SourceEntry = 79778 AND SourceGroup = 1 AND ConditionValue2 = 42793;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceEntry,SourceGroup,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment)
VALUES (13,79778,1,31,3,42793,'Toss Torch - Sentinel Hill Fire Trigger');

-- Bind the scene to the existing localized broadcast records. TextRange 5 targets the viewer.
DELETE FROM creature_text WHERE (CreatureID = 42744 AND GroupID BETWEEN 0 AND 1)
 OR (CreatureID = 42748 AND GroupID BETWEEN 0 AND 0)
 OR (CreatureID = 42749 AND GroupID BETWEEN 0 AND 9)
 OR (CreatureID = 42750 AND GroupID BETWEEN 0 AND 2);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Sound,BroadcastTextId,TextRange,comment)
SELECT dlg.actor, dlg.line, 0, COALESCE(NULLIF(b.Text,''),b.Text1), dlg.chat, b.LanguageID, 100, b.EmoteID1, b.SoundEntriesID, b.ID, 5, 'Rise of the Brotherhood'
FROM (
    SELECT 42744 AS actor, 0 AS line, 12 AS chat, 42674 AS broadcastId UNION ALL
    SELECT 42744, 1, 12, 42675 UNION ALL
    SELECT 42748, 0, 12, 42663 UNION ALL
    SELECT 42749, 0, 12, 42656 UNION ALL
    SELECT 42749, 1, 12, 42658 UNION ALL
    SELECT 42749, 2, 12, 42659 UNION ALL
    SELECT 42749, 3, 14, 42660 UNION ALL
    SELECT 42749, 4, 12, 42661 UNION ALL
    SELECT 42749, 5, 12, 42662 UNION ALL
    SELECT 42749, 6, 12, 42673 UNION ALL
    SELECT 42749, 7, 12, 42676 UNION ALL
    SELECT 42749, 8, 12, 42677 UNION ALL
    SELECT 42749, 9, 14, 42672 UNION ALL
    SELECT 42750, 0, 12, 42655 UNION ALL
    SELECT 42750, 1, 12, 42657 UNION ALL
    SELECT 42750, 2, 14, 42681
) dlg INNER JOIN broadcast_text b ON b.ID = dlg.broadcastId;
