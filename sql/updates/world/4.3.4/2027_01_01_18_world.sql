-- Blackwing Descent uses the same vault and entrance trash in all four
-- difficulties. Keep the one-shot flag on the two Flash Bomb events.
UPDATE `smart_scripts` SET `event_flags` = `event_flags` | 24,
    `comment` = REPLACE(`comment`, ' (Normal)', '')
WHERE `source_type` = 0 AND (`entryorguid`,`id`,`action_type`,`action_param1`) IN
    ((42800,2,11,81056),(43361,0,11,81058),(43361,1,11,81060),
     (42802,0,11,80392),(42802,1,11,80390));

-- Mocking Shadows has a creature owner but only damages players.
DELETE FROM `spell_script_names` WHERE `spell_id` = 91307 AND `ScriptName` = 'spell_chimaeron_mocking_shadows';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (91307,'spell_chimaeron_mocking_shadows');

-- Apply the fiend's vehicle seat to its chosen player. A persistent area
-- under Nefarius on the balcony does not reach players on the floor.
UPDATE `spelleffect_dbc` SET `Effect` = 6, `EffectImplicitTargetA` = 1,
    `EffectImplicitTargetB` = 0, `EffectRadiusMaxIndex` = 0
WHERE `SpellID` = 92647 AND `EffectIndex` = 0 AND `EffectAura` = 296;
