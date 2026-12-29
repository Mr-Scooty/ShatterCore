-- Keep the Call of Duty staging area and ship visible when a zone update
-- rebuilds the player's phase shift. The Horde pier is in Bladefist Bay,
-- south of the quest giver's subzone (Skull Rock).
DELETE FROM conditions WHERE SourceTypeOrReferenceId=26 AND
    ((SourceGroup IN (170,171) AND SourceEntry=4411) OR (SourceGroup=170 AND SourceEntry=374));
DELETE FROM phase_area WHERE (AreaId=4411 AND PhaseId IN (170,171)) OR (AreaId=374 AND PhaseId=170);
INSERT INTO phase_area (AreaId,PhaseId,Comment) VALUES
(4411,171,'Stormwind Harbor - Call of Duty recruits'),
(4411,170,'Stormwind Harbor - Call of Duty pier and ship'),
(374,170,'Bladefist Bay - Call of Duty ship');
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(26,171,4411,47,14482,10,'Stormwind Harbor recruits - Call of Duty in quest log'),
(26,170,4411,47,14482,10,'Stormwind Harbor ship - Call of Duty in quest log'),
(26,170,374,47,25924,10,'Bladefist Bay ship - Call of Duty in quest log');
