-- Ever So Lonely. The original leash restricts the wild target to 30% health.
-- Both captured entries must credit their summoner when delivered to Sedrick.
UPDATE creature_template SET AIName='',ScriptName='npc_tirisfal_captured_vile_fin' WHERE entry IN (38923,39078);
DELETE FROM smart_scripts WHERE (source_type=0 AND entryorguid IN (38923,39078))
 OR (source_type=9 AND entryorguid IN (3892300,3892301,3907800,3907801));

-- The gatherer is both caster and recipient of the Briny Sea Cucumber item.
UPDATE npc_spellclick_spells SET cast_flags=3 WHERE npc_entry=38933 AND spell_id=73123;

-- Planting the Seed of Fear. The periodic spell applies Frightened Tadpole
-- to nearby tadpoles every two seconds in the spawning grounds.
DELETE FROM spell_area WHERE spell=73134 AND quest_start=24999;
INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,gender,flags,quest_start_status,quest_end_status)
VALUES (73134,168,24999,0,0,0,2,3,8,0);
UPDATE creature_template SET AIName='',ScriptName='npc_tirisfal_vile_fin_tadpole' WHERE entry=38937;
DELETE FROM smart_scripts WHERE entryorguid=38937 AND source_type=0;
