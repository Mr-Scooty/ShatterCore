-- Nahom Battle Camera Death Tracker belongs to the current skirmish.
-- Do not restore it after a disconnect when its caster no longer exists.
INSERT INTO `spell_custom_attr` (`entry`,`attributes`) VALUES (95182,0x01000000)
ON DUPLICATE KEY UPDATE `attributes`=`attributes`|0x01000000;
