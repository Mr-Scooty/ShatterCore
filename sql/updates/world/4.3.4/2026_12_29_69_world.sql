-- Bladefist Bay's boarding party inherits phase 170 from this dock trigger.
DELETE FROM creature WHERE guid=9001122 AND id=12999 AND map=1 AND areaId=374;
INSERT INTO creature (guid,id,map,zoneId,areaId,PhaseId,position_x,position_y,position_z,orientation,ScriptName)
VALUES (9001122,12999,1,14,374,170,1440.0,-5017.0,12.3,4.71,'');

-- Route the dock conversations and the voyage through CreatureTextMgr so
-- the localized text and the corresponding voice clip play together.
DELETE FROM creature_text WHERE ID=0 AND (
    (CreatureID=44523 AND GroupID BETWEEN 0 AND 26) OR
    (CreatureID=43844 AND GroupID BETWEEN 0 AND 10) OR
    (CreatureID=39478 AND GroupID BETWEEN 7 AND 10));
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Sound,BroadcastTextId,Comment)
SELECT scriptLines.entry, scriptLines.firstGroup + (b.ID - scriptLines.firstText), 0, b.Text, scriptLines.chatType,
       b.LanguageID, 100, b.EmoteID1, b.SoundEntriesID, b.ID, 'Call of Duty - Bladefist Bay expedition'
FROM broadcast_text b
JOIN (
    SELECT 44523 AS entry, 0 AS firstGroup, 43081 AS firstText, 43087 AS lastText, 12 AS chatType
    UNION ALL SELECT 44523,  7, 43037, 43043, 12
    UNION ALL SELECT 44523, 14, 43045, 43045, 12
    UNION ALL SELECT 44523, 15, 43058, 43058, 12
    UNION ALL SELECT 44523, 16, 43049, 43056, 12
    UNION ALL SELECT 44523, 24, 43080, 43080, 12
    UNION ALL SELECT 44523, 25, 43093, 43094, 12
    UNION ALL SELECT 43844,  0, 43089, 43091, 14
    UNION ALL SELECT 43844,  3, 43095, 43102, 14
    UNION ALL SELECT 39478,  7, 43106, 43109, 12
) AS scriptLines ON b.ID BETWEEN scriptLines.firstText AND scriptLines.lastText;
