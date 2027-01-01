-- Baradin Hold - the battlefield manages the entrance door when enabled.
-- Leave it open on realms without the Tol Barad battle.
UPDATE `gameobject` SET `state`=0 WHERE `map`=732 AND `id`=206576;

DELETE FROM `areatrigger_scripts` WHERE `entry`=6664;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES (6664,'at_baradin_hold_entrance');
