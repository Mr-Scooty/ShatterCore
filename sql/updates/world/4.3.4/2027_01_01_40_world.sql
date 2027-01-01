-- Normal Mana Voids can be pulled back into the raid for Mana Diffusion.
UPDATE `creature_template` SET `mechanic_immune_mask`=`mechanic_immune_mask` & ~32 WHERE `entry` IN (56231,57437);
DELETE FROM `spell_script_names` WHERE `spell_id`=105530 AND `ScriptName`='spell_yorsahj_mana_void_drain';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (105530,'spell_yorsahj_mana_void_drain');
