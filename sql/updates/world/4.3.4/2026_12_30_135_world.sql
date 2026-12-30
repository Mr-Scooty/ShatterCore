-- Anraphet unlocks the glass above the lift. Earthrager Ptah is optional.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=12646
  AND SourceEntry=1 AND SourceId=0 AND ElseGroup=1 AND
  (ConditionTypeOrReference,ConditionValue1,ConditionValue2,ConditionValue3) IN ((19,2,0,0),(13,1,3,2));
