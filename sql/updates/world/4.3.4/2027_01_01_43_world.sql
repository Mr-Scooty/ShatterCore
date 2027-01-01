-- Heroic Blackhorn - resolve Consuming Shroud and Siphon Vitality once per cast.
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(110215, 'spell_goriona_consuming_shroud_damage'),
(110312, 'spell_blackhorn_siphon_vitality'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(110215, 'spell_goriona_consuming_shroud_damage'),
(110312, 'spell_blackhorn_siphon_vitality');
