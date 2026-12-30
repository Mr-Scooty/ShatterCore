-- Moonbrook town square, The Dawning of a New Day
DELETE FROM areatrigger_scripts WHERE entry = 5998;
INSERT INTO areatrigger_scripts (entry,ScriptName) VALUES (5998,'at_westfall_moonbrook_rally');
UPDATE creature_template SET ScriptName = 'npc_westfall_moonbrook_rally' WHERE entry = 42680;

-- Bind the scene to the existing localized broadcast records. TextRange 5 targets the viewer.
DELETE FROM creature_text WHERE (CreatureID = 42680 AND GroupID BETWEEN 0 AND 8);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Sound,BroadcastTextId,TextRange,comment)
SELECT dlg.actor, dlg.line, 0, COALESCE(NULLIF(b.Text,''),b.Text1), dlg.chat, b.LanguageID, 100, b.EmoteID1, b.SoundEntriesID, b.ID, 5, 'The Dawning of a New Day'
FROM (
    SELECT 42680 AS actor, 0 AS line, 41 AS chat, 42569 AS broadcastId UNION ALL
    SELECT 42680, 1, 14, 42570 UNION ALL
    SELECT 42680, 2, 14, 42571 UNION ALL
    SELECT 42680, 3, 14, 42572 UNION ALL
    SELECT 42680, 4, 14, 42573 UNION ALL
    SELECT 42680, 5, 14, 42574 UNION ALL
    SELECT 42680, 6, 14, 42575 UNION ALL
    SELECT 42680, 7, 14, 42576 UNION ALL
    SELECT 42680, 8, 14, 42577
) dlg INNER JOIN broadcast_text b ON b.ID = dlg.broadcastId;
