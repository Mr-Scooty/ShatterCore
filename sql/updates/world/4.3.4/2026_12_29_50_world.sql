-- Fight Fire With ... Anything. Trigger the ward on death, including pet kills.
-- Retain the no-loot and no-experience flags on all three bound elementals.
UPDATE `creature_template` SET `StaticFlags`=`StaticFlags` & 0xFFFFFFF7 WHERE `entry` IN (44885,44886,44887);
