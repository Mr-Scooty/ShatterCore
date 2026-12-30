-- The wall walk's gargoyles wake in two groups when a player reaches their parapet.
UPDATE `creature_template` SET `ScriptName` = 'npc_sfk_gargoyle' WHERE `entry` IN (3869,3870);
