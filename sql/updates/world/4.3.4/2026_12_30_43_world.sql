-- The Wolf and The Kodo. Seat zero gives the player control and hides
-- the passenger. Dash is the only action on the wolf's vehicle bar.
UPDATE creature_template SET ScriptName='npc_shin_stonepillar' WHERE entry=39380;
UPDATE creature_template SET VehicleId=696, spell1=73851, ScriptName='npc_shins_wolf' WHERE entry=39364;
UPDATE gossip_menu_option SET OptionType=1, OptionNpcflag=1 WHERE MenuID=11209 AND OptionID=0;
DELETE FROM conditions WHERE (SourceTypeOrReferenceId=15 AND SourceGroup=11209 AND SourceEntry=0) OR (SourceTypeOrReferenceId=13 AND SourceEntry=73866);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2) VALUES
(15,11209,0,9,25205,0),(13,1,73866,31,3,39364);
