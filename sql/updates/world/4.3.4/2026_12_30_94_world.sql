-- A Hearty Thanks! Follow the youngling's actual opponent through the
-- rescue. Keep SmartAI's battle cries and responses to healing (11-15).
-- Exodar faction 1639 fights hostile wildlife. Civilian 1638 ignores it.
-- Allow helpful player spells, including Gift of the Naaru, during combat.
UPDATE creature_template SET faction=1639,type_flags=type_flags | 4096,ScriptName='npc_azuremyst_draenei_youngling' WHERE entry=17587;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=17587 AND (id BETWEEN 0 AND 10 OR id=16);
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=17372 AND id=0 AND action_type=45 AND target_param1=17587;
UPDATE creature_template SET AIName='' WHERE entry=17372 AND AIName='SmartAI'
AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE source_type=0 AND entryorguid=17372);
