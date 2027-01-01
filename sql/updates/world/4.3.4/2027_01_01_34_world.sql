-- Assault on the Eye of Eternity. The Iris starts the waves, ending with Lieutenant Shara.
UPDATE `gameobject_template` SET `ScriptName`='go_ds_focusing_iris' WHERE `entry`=210132;
UPDATE `gameobject_template_addon` SET `flags`=`flags` & ~1 WHERE `entry`=210132;
UPDATE `creature_template` SET `faction`=14, `AIName`='', `ScriptName`='npc_hagara_intro_add' WHERE `entry` IN (57821,57822);
