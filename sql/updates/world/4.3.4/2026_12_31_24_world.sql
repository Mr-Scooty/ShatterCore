-- The client's second chest spell (95387) is 25 normal and the third
-- (95388) is 10 heroic. The two loot references were transposed.
UPDATE `gameobject_template` SET `Data1` = 36330 WHERE `entry` = 207893 AND `Data1` = 35880;
UPDATE `gameobject_template` SET `Data1` = 35880 WHERE `entry` = 207892 AND `Data1` = 36330;
