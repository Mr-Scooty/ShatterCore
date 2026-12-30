-- A Vision of the Past. The incense requires focus 1673 inside the Deadmines.
DELETE FROM gameobject WHERE guid = 9106003 AND id = 204039;
INSERT INTO gameobject (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,rotation3,spawntimesecs,animprogress,state)
VALUES (9106003,204039,36,1581,1581,3,169,-14.5732,-385.475,62.4561,0,1,300,255,1);

UPDATE creature_template SET ScriptName = 'npc_westfall_vision' WHERE entry = 42693;
DELETE FROM spell_script_names WHERE spell_id = 79586 AND ScriptName = 'spell_westfall_incense_burner';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (79586,'spell_westfall_incense_burner');

-- A disconnected player must not retain the event lock or vision phase on login.
INSERT INTO spell_custom_attr (entry,attributes) VALUES (79551,0x01000000),(79587,0x01000000)
ON DUPLICATE KEY UPDATE attributes = attributes | 0x01000000;

-- Bind the scene to the existing localized broadcast records. TextRange 5 targets the viewer.
DELETE FROM creature_text WHERE (CreatureID = 42371 AND GroupID BETWEEN 0 AND 0)
 OR (CreatureID = 42697 AND GroupID BETWEEN 0 AND 4)
 OR (CreatureID = 42699 AND GroupID BETWEEN 0 AND 3);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Sound,BroadcastTextId,TextRange,comment)
SELECT dlg.actor, dlg.line, 0, COALESCE(NULLIF(b.Text,''),b.Text1), dlg.chat, b.LanguageID, 100, b.EmoteID1, b.SoundEntriesID, b.ID, 5, 'A Vision of the Past'
FROM (
    SELECT 42371 AS actor, 0 AS line, 12 AS chat, 42604 AS broadcastId UNION ALL
    SELECT 42697, 0, 14, 42595 UNION ALL
    SELECT 42697, 1, 14, 6063 UNION ALL
    SELECT 42697, 2, 16, 1048 UNION ALL
    SELECT 42697, 3, 14, 6064 UNION ALL
    SELECT 42697, 4, 14, 6065 UNION ALL
    SELECT 42699, 0, 14, 42593 UNION ALL
    SELECT 42699, 1, 14, 42594 UNION ALL
    SELECT 42699, 2, 14, 42602 UNION ALL
    SELECT 42699, 3, 12, 42603
) dlg INNER JOIN broadcast_text b ON b.ID = dlg.broadcastId;
