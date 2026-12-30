-- Tidal Pull is for the three corrupted demons at the Pools of Arlithrien.
-- Leave the Bough of Corruption and nearby wildlife in place.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceGroup=1 AND SourceEntry=65984
 AND ConditionTypeOrReference=31 AND ConditionValue1=3 AND ConditionValue2 IN (34522,34524,34525);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(13,1,65984,0,31,3,34522,'Tidal Pull - Corrupted Servant'),
(13,1,65984,1,31,3,34524,'Tidal Pull - Corrupted Minion'),
(13,1,65984,2,31,3,34525,'Tidal Pull - Corrupted Gnarlpine');
