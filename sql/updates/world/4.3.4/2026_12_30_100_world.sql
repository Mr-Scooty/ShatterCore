-- Restore options shipped as text with no handler.
-- Use the 4.3.4 paladin and mining curricula, shared with Delemm and Dulvi.
DELETE FROM creature_trainer WHERE (CreatureID=17844 AND MenuID=7517 AND OptionID=0) OR (CreatureID=18804 AND MenuID=7833 AND OptionID=0);
INSERT INTO creature_trainer (CreatureID,TrainerID,MenuID,OptionID) VALUES (17844,164,7517,0),(18804,49,7833,0);

UPDATE gossip_menu_option SET OptionType=3, OptionNpcFlag=128 WHERE (MenuID=7471 AND OptionID=1) OR (MenuID=8243 AND OptionID=0);
UPDATE gossip_menu_option SET OptionType=1, OptionNpcFlag=1, ActionMenuID=CASE OptionID WHEN 0 THEN 7453 WHEN 1 THEN 7454 WHEN 2 THEN 7456 WHEN 3 THEN 7457 END
WHERE MenuID=7452 AND OptionID BETWEEN 0 AND 3;
UPDATE gossip_menu_option SET OptionType=1, OptionNpcFlag=1, ActionMenuID=7501 WHERE MenuID=7465 AND OptionID=0;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=15 AND ((SourceGroup=7452 AND SourceEntry BETWEEN 0 AND 3) OR (SourceGroup=7465 AND SourceEntry=0));
DELETE FROM conditions WHERE SourceTypeOrReferenceId=14 AND SourceGroup=7465 AND SourceEntry=9076;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment) VALUES
(15,7452,0,9,9648,'Jessera - Aquatic stinkhorn directions during Mac''Aree Mushroom Menagerie'),
(15,7452,1,9,9648,'Jessera - Ruinous polyspore directions during Mac''Aree Mushroom Menagerie'),
(15,7452,2,9,9648,'Jessera - Fel cone fungus directions during Mac''Aree Mushroom Menagerie'),
(15,7452,3,9,9648,'Jessera - Blood mushroom directions during Mac''Aree Mushroom Menagerie'),
(15,7465,0,9,9700,'Boros - Direct the player to the Warp Piston during I Shoot Magic Into the Darkness'),
(14,7465,9076,8,9700,'Boros - Farewell after I Shoot Magic Into the Darkness');
