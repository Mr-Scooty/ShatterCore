-- Total Obedience's companion stun selects nearby players.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=110096;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment)
VALUES (13,1,110096,31,4,'Total Obedience - players');
DELETE FROM spell_script_names WHERE spell_id=103241 AND ScriptName='spell_azshara_total_obedience';
INSERT INTO spell_script_names VALUES (103241,'spell_azshara_total_obedience');

-- RequiredWorldStateID in Achievement_Criteria.dbc (18363 and 18618).
DELETE FROM world_state WHERE ID IN (6112,6241);
INSERT INTO world_state (ID,DefaultValue,MapIDs,Comment) VALUES
(6112,0,'939','Well of Eternity - Fel Drain triggered'),
(6241,0,'939','Well of Eternity - A player was detected by an Eye of Peroth''arn');
