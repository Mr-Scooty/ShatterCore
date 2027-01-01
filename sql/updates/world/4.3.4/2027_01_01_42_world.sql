-- As on normal, Death Grip can bring an old Mana Void into diffusion range.
UPDATE `creature_template` SET `mechanic_immune_mask`=`mechanic_immune_mask` & ~32 WHERE `entry` IN (57438,57439);
