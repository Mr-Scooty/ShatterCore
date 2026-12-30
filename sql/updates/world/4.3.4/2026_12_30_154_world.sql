-- Vanessa's Shadowguard uses Evasion at 30%. Only the Enforcer waits for 20%.
UPDATE `smart_scripts` SET `event_param2` = 30, `comment` = 'Defias Shadowguard - Below 30% health - Cast Evasion'
WHERE `entryorguid` = 49852 AND `source_type` = 0 AND `id` = 4 AND `event_type` = 2 AND `action_type` = 11 AND `action_param1` = 90958;

-- The summoned Blood Wizard needs mana for heroic Bloodbolt (800 per cast).
-- Use the level 87 mana class with the same base health as the other two reinforcements.
UPDATE `creature_template` SET `unit_class` = 2 WHERE `entry` IN (49854, 49855);
