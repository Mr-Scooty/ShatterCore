-- Both introductions are optional breadcrumbs. Kessel's Crossing also
-- offers Alien Predators directly to travellers from Azuremyst.
UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=9634;
UPDATE quest_template_addon SET ExclusiveGroup=9625, BreadcrumbForQuestID=9634 WHERE ID IN (9625,28559);

-- Keep the independent Cataclysm route to What We Know... via Blood Watch.
UPDATE quest_template_addon SET PrevQuestID=9549 WHERE ID=9550;
UPDATE quest_template_addon SET PrevQuestID=9567 WHERE ID=9569;
-- Admiral Odesyus must have met the player in A Small Start.
UPDATE quest_template_addon SET PrevQuestID=9506 WHERE ID=9671;
UPDATE quest_template_addon SET PrevQuestID=9694 WHERE ID=9779;
UPDATE quest_template_addon SET PrevQuestID=9703 WHERE ID=9748;
UPDATE quest_template_addon SET PrevQuestID=9760 WHERE ID=9759;

-- Exarch's Enchantment works only in Blood Watch during the interrogation.
DELETE FROM spell_area WHERE spell=31609 AND area=3584 AND quest_start=9756;
INSERT INTO spell_area (spell,area,quest_start,flags,quest_start_status) VALUES (31609,3584,9756,3,10);
UPDATE conditions SET ElseGroup=0 WHERE SourceTypeOrReferenceId=15 AND SourceGroup=7531 AND SourceEntry=0 AND ConditionTypeOrReference=1 AND ConditionValue1=31609;

-- The high chief is in the same phase as the furbolgs. Hide him until a
-- Bristlelimb death wins the 20% roll, once per encounter.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=17702 AND SourceGroup=3 AND ConditionTypeOrReference=26;
UPDATE smart_scripts SET action_type=47,action_param1=0,comment='High Chief Bristlelimb - On reset - Hide' WHERE source_type=0 AND entryorguid=17702 AND id=0;
UPDATE smart_scripts SET action_type=47,action_param1=1,event_flags=event_flags|1,comment='High Chief Bristlelimb - On Bristlelimb death - Appear' WHERE source_type=0 AND entryorguid=17702 AND id=2;
