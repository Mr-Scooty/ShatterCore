-- An Ancient Enemy. The original static protection is removed by
-- the final blow after Zuni's sacrifice. Other players can join mid-encounter.
UPDATE creature_template SET ScriptName='npc_voljin_sea_witch' WHERE entry=38225;
UPDATE creature_template SET ScriptName='npc_zarjira', faction=14, RegenHealth=0 WHERE entry=38306;
UPDATE creature_template SET ScriptName='npc_vanira_recall' WHERE entry=38437;
UPDATE creature_template SET ScriptName='npc_fire_of_the_seas', npcflag=npcflag | 16777216 WHERE entry=38542;
UPDATE gameobject_template SET ScriptName='go_spitescale_brazier' WHERE entry IN (202215,202216,202217);
DELETE FROM npc_spellclick_spells WHERE npc_entry=38542 AND spell_id=73296;
INSERT INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type) VALUES (38542,73296,1,0);
DELETE FROM gossip_menu_option WHERE MenuID=11126 AND OptionID=1;
INSERT INTO gossip_menu_option (MenuID,OptionID,OptionText,OptionBroadcastTextID,OptionType,OptionNpcflag)
SELECT 11126,1,Text,38946,1,1 FROM broadcast_text WHERE ID=38946;
DELETE FROM conditions WHERE (SourceTypeOrReferenceId=15 AND ((SourceGroup IN (11020,11107) AND SourceEntry=0) OR (SourceGroup=11126 AND SourceEntry=1)))
    OR (SourceTypeOrReferenceId=13 AND SourceEntry=73294);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2) VALUES
(15,11020,0,9,24814,0),(15,11107,0,28,24814,0),(15,11126,1,8,24814,0),(13,1,73294,31,3,38306);
