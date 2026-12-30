-- Shadowthread Cave crosses the boundary of area 257 several times.
-- Keep the summon aura for the quest chain and let it check the cave footprint.
UPDATE spell_area SET area=141, aura_spell=0
WHERE spell=92237 AND quest_start=28725 AND quest_end=28728;
DELETE FROM spell_script_names WHERE spell_id=92237 AND ScriptName='spell_teldrassil_summon_tarindrella';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (92237,'spell_teldrassil_summon_tarindrella');
DELETE FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=49480 AND SourceGroup=1 AND SourceId=0;
DELETE FROM smart_scripts WHERE entryorguid=49480 AND source_type=0 AND id=0 AND action_type=41;

-- Mist follows her escort until they reach Sentinel Arynia Cloudsbreak.
UPDATE creature_template SET AIName='', ScriptName='npc_teldrassil_mist' WHERE entry=3568;
DELETE FROM smart_scripts WHERE (source_type=0 AND entryorguid=3568)
 OR (source_type=9 AND entryorguid IN (356800,356801));

-- The guide is tied to The Relics of Wakening, including the walk out of
-- the den after collecting the fourth relic. Resident Danger is independent.
DELETE FROM spell_area WHERE spell=66130 AND area IN (262,4724);
INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,gender,flags,quest_start_status,quest_end_status) VALUES
(66130,262,483,0,0,0,2,3,10,0),
(66130,4724,483,0,0,0,2,3,10,0);
UPDATE creature_template SET AIName='', ScriptName='npc_teldrassil_sentinel_huntress' WHERE entry=34249;
DELETE FROM smart_scripts WHERE entryorguid=34249 AND source_type=0;

-- The rider charms the Nightsaber before the delayed path start. Both the
-- departure and the final dismount must be able to run while occupied.
UPDATE smart_scripts SET event_flags=event_flags | 512
WHERE (source_type=0 AND entryorguid=34760) OR (source_type=9 AND entryorguid=3476000);
