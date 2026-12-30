-- Restore heroic passive auras and match the heroic spell IDs to their scripts.
UPDATE creature_template_addon SET auras='8876' WHERE entry=48676;
UPDATE creature_template_addon SET auras='79446' WHERE entry=48745;
UPDATE creature_template_addon SET auras='79446 90844' WHERE entry=48746;

DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
((90300,'spell_gb_warped_twilight'),(90665,'spell_gb_meat_grinder'),
 (90851,'spell_gb_flame_conduit'),(90859,'spell_gb_electric_blast'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(90300,'spell_gb_warped_twilight'),
(90665,'spell_gb_meat_grinder'),
(90851,'spell_gb_flame_conduit'),
(90859,'spell_gb_electric_blast');

-- Apply both Feed Pet effects to the caller's own Twilight Drake.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN (90850,90872);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,Comment) VALUES
(13,1,90850,31,0,4,0,'Flame Conduit (Heroic) targets nearby players'),
(13,3,90872,31,0,3,41095,'Feed Pet (Heroic) targets Twilight Drake'),
(13,3,90872,33,0,1,3,'Feed Pet (Heroic) targets the caster''s drake');
