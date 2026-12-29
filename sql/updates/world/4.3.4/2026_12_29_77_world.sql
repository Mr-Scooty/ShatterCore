-- The two normal Skyfall Star templates can die. Keep the invisible
-- controller, heroic templates and the other static flags intact.
UPDATE creature_template SET StaticFlags=StaticFlags & ~8 WHERE entry IN (45932,52019);

-- Itesh's lead-in from Uldum is optional. A player already carrying it
-- hands it in first. Dungeon Finder groups may take the quest directly.
UPDATE quest_template_addon SET PrevQuestId=0 WHERE ID=28760 AND PrevQuestId=28845;
UPDATE quest_template_addon SET BreadcrumbForQuestId=28760 WHERE ID=28845 AND BreadcrumbForQuestId=0;

-- Allow the attackable stars to acquire a passing party and engage their
-- formation. The invisible Skyfall controller is a civilian trigger.
UPDATE creature_template SET flags_extra=flags_extra & ~8192 WHERE entry=45932;

-- The script handles the radius for both difficulties. The SQL distance
-- condition measures from the edge of each combat reach on normal.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceGroup=1 AND SourceEntry=86284
    AND ConditionTypeOrReference=35 AND ConditionValue1=1 AND ConditionValue2=25 AND ConditionValue3=3;
