-- Molten Feather is a self spell. Let the clickable summon consume itself
-- after a successful pickup, using the actual feather the player selected.
UPDATE `creature_template` SET `npcflag` = `npcflag` & ~16777216, `ScriptName` = 'npc_alysrazor_molten_feather' WHERE `entry` = 53089;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 53089 AND `spell_id` = 97128;

-- 98624 launches the player. The 30 second flight aura is 98619.
DELETE FROM `spell_script_names` WHERE (`spell_id` IN (98624,98619) AND `ScriptName` = 'spell_alysrazor_wings_of_flame')
    OR (`spell_id` = 97128 AND `ScriptName` = 'spell_alysrazor_molten_feather_pickup')
    OR (`spell_id` = 99465 AND `ScriptName` = 'spell_alysrazor_drop_feather');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(99465,'spell_alysrazor_drop_feather'),
(98619,'spell_alysrazor_wings_of_flame');

-- Use the Firelands boss control immunities. A stun such as Impact can
-- otherwise cancel the circular flight path for the entire phase.
UPDATE `creature_template` SET `mechanic_immune_mask` = `mechanic_immune_mask` | 650854271
WHERE `entry` IN (52530,54044,54045,54046);
