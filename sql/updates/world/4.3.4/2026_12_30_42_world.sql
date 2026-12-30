-- Dranosh'ar Blockade, Thunder Ridge and Skull Rock.
UPDATE quest_template_addon SET PrevQuestID=25196 WHERE ID=25236;
UPDATE quest_template_addon SET PrevQuestID=25262 WHERE ID=25263;
UPDATE quest_template_addon SET PrevQuestID=25205 WHERE ID=25206;
UPDATE quest_template_addon SET PrevQuestID=25206 WHERE ID=25648;

-- Fizzle and the thunder lizards are drowned. 52574 is a quest item
-- without an on-use spell. Attach the tether by clicking a carcass.
UPDATE creature_template SET AIName='', ScriptName='npc_fizzle_darkclaw' WHERE entry=3203;
UPDATE creature_template SET AIName='', ScriptName='npc_drowned_thunder_lizard', npcflag=npcflag | 16777216 WHERE entry=39464;
DELETE FROM npc_spellclick_spells WHERE npc_entry=39464 AND spell_id=73950;
INSERT INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type) VALUES (39464,73950,0,0);
DELETE FROM spell_area WHERE spell=11789 AND area=369 AND quest_start=25236;
INSERT INTO spell_area (spell,area,quest_start,flags,quest_start_status) VALUES (11789,369,25236,3,10);

-- Deadeye Shore. Sent for Help is an optional breadcrumb.
UPDATE creature_template SET AIName='', ScriptName='npc_deadeye_gladiator' WHERE entry IN (39351,39352,39353);
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid IN (3203,39464,39351,39352,39353);
UPDATE gossip_menu_option SET OptionType=1, OptionNpcflag=1 WHERE MenuID IN (11229,11230,11231,11239,11240);
DELETE FROM conditions WHERE (SourceTypeOrReferenceId=15 AND SourceGroup IN (11229,11230,11231,11239,11240) AND SourceEntry=0)
    OR (SourceTypeOrReferenceId=18 AND SourceGroup=39464 AND SourceEntry=73950)
    OR (SourceTypeOrReferenceId=13 AND SourceEntry IN (73945,73958));
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2) VALUES
(15,11240,0,9,25260,0),(15,11239,0,9,25260,0),(18,39464,73950,9,25236,0),(18,39464,73950,2,52574,1),
(13,1,73945,31,3,39464),(13,3,73958,31,4,0),
(15,11229,0,9,25257,0),(15,11230,0,9,25259,0),(15,11231,0,9,25258,0);
