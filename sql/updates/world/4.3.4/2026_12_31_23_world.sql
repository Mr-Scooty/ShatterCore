-- The detected player taunts Peroth'arn once his camouflage ends.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=105509;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment)
VALUES (13,3,105509,31,3,55085,'Attack Me Peroth''arn - both threat and taunt target Peroth''arn');
UPDATE creature_template SET unit_flags=unit_flags | 33554432 WHERE entry=56308;
UPDATE creature_template_addon SET auras='105760' WHERE entry=56308;

-- The sentry's grip holds and silences the detected player for its duration.
DELETE FROM spell_linked_spell WHERE spell_trigger=102561 AND spell_effect=102937 AND type=2;
INSERT INTO spell_linked_spell (spell_trigger,spell_effect,type,comment)
VALUES (102561,102937,2,'Well of Eternity - Demon Grip applies Demon Grip Root');
