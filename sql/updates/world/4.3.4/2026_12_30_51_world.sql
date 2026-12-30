-- A negative exclusive group is checked by every follow-up, including Noth's Special Brew.
-- Require the Plaguebringer's Request independently for Behind Scarlet Lines.
UPDATE quest_template_addon SET NextQuestID=0, ExclusiveGroup=0 WHERE ID=12716;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceEntry=12723 AND ConditionTypeOrReference=8 AND ConditionValue1=12716;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment) VALUES
(19,12723,8,12716,'Behind Scarlet Lines - Require The Plaguebringer''s Request in addition to both Crypt assignments');

-- Garrosh receives the letter in Cataclysm. Retain the existing account of Tirion's rescue of Eitrigg
-- and the pledge, omitting the personal recollection that belongs to Thrall.
UPDATE quest_offer_reward SET RewardText=CONCAT(SUBSTRING_INDEX(RewardText,'$b$bTirion Fordring,',1),'$b$bYes. For Tirion Fordring',SUBSTRING_INDEX(RewardText,'Yes. For Tirion Fordring',-1))
WHERE ID=13189 AND RewardText LIKE '%$b$bTirion Fordring,%Thrall%Taretha%Yes. For Tirion Fordring%';

-- Where Kings Walk. Varian addresses Stormwind after accepting the Knights of the Ebon Blade.
DELETE FROM creature_text WHERE CreatureID=29611 AND GroupID BETWEEN 10 AND 13;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Probability,BroadcastTextId,TextRange,comment)
SELECT 29611,ID-31665,0,TRIM(TRAILING CHAR(10) FROM Text),14,100,ID,2,'King Varian Wrynn - Where Kings Walk'
FROM broadcast_text WHERE ID BETWEEN 31675 AND 31678;
