-- Inoculation should resolve on successful expiry of the aura. A fixed
-- delay also ran after cancellation and credited only the first player.
DELETE FROM smart_scripts WHERE (source_type=0 AND entryorguid=16518 AND event_type=8 AND event_param1=29528)
 OR (source_type=9 AND entryorguid=1651800);
UPDATE creature_template SET AIName='' WHERE entry=16518 AND AIName='SmartAI';
DELETE FROM spell_script_names WHERE spell_id=29528 AND ScriptName='spell_inoculate_nestlewood_owlkin';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (29528,'spell_inoculate_nestlewood_owlkin');

-- Bristlelimb cages. One release per prisoner, with nearby group credit.
DELETE FROM smart_scripts WHERE (source_type=0 AND entryorguid=17375) OR (source_type=1 AND entryorguid=181714)
 OR (source_type=9 AND entryorguid IN (1737500,18171400));
UPDATE creature_template SET AIName='',ScriptName='npc_stillpine_captive' WHERE entry=17375;
UPDATE gameobject_template SET AIName='',ScriptName='go_bristlelimb_cage' WHERE entry=181714;
