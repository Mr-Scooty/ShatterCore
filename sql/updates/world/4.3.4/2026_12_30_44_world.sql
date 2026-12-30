-- The War of Northwatch Aggression opens alongside Purge the Valley.
UPDATE quest_template_addon SET PrevQuestID=25167 WHERE ID=25169;

-- The two opponents are friendly to one another. Keep their hostility
-- towards players and use their creature_sparring_template health limits.
UPDATE creature_template SET AIName='', ScriptName='npc_durotar_warring_elemental' WHERE entry IN (39595,39596);
UPDATE creature_template_addon SET emote=0 WHERE entry IN (39595,39596) AND emote=35;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid IN (39595,39596);
