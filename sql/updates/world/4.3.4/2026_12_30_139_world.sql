-- 91196 marks the phoenix or another patch, so a stationary phoenix does
-- not keep casting 91189 into the same fire. A target cannot be both entries.
UPDATE conditions SET ElseGroup=1
WHERE SourceTypeOrReferenceId=13 AND SourceGroup=2 AND SourceEntry=91196
  AND ElseGroup=0 AND ConditionTypeOrReference=31 AND ConditionTarget=0
  AND ConditionValue1=3 AND ConditionValue2=48907 AND NegativeCondition=0;
