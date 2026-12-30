-- Heroic versions of the Halls trash spells. Squeeze also appears in
-- Throne of the Tides, so the vine script only loads on map 644.
DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
((89863,'spell_hoo_random_player'),(91484,'spell_hoo_squeeze'),(94971,'spell_hoo_charged_shot'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(89863,'spell_hoo_random_player'),(91484,'spell_hoo_squeeze'),(94971,'spell_hoo_charged_shot');

-- Let the trash beam use its endpoints on both difficulties, keeping
-- Isiset's own endpoint in the other condition group.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN (74043,82377)
    AND SourceGroup=1 AND SourceId=0 AND ElseGroup=1 AND ConditionTypeOrReference=19 AND ConditionValue1=1;

-- Creature addons are loaded by the active difficulty entry. These four
-- heroic templates have their own addon rows without the ambient auras.
UPDATE creature_template_addon SET auras='74780' WHERE entry=49292 AND COALESCE(auras,'')='';
UPDATE creature_template_addon SET auras='74869 74880 72242' WHERE entry=49293 AND COALESCE(auras,'')='';
UPDATE creature_template_addon SET auras='75864' WHERE entry=49299 AND COALESCE(auras,'')='';
UPDATE creature_template_addon SET auras='77458 77470 77591' WHERE entry=49303 AND COALESCE(auras,'')='';
