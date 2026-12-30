-- Scarlet Armies Approach... and the capital portals at liberated Acherus.
DELETE FROM spell_script_names WHERE spell_id=53099 AND ScriptName='spell_q12757_portal_to_acherus';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (53099,'spell_q12757_portal_to_acherus');

-- Arrive on the road between the entrance guards. Leave the mage teleport destinations alone.
DELETE FROM spell_target_position WHERE ID IN (58419,58421) AND EffectIndex=0;
INSERT INTO spell_target_position (ID,EffectIndex,MapID,PositionX,PositionY,PositionZ,Orientation) VALUES
(58419,0,1,1417.85,-4369.98,25.60,0.28),
(58421,0,0,-9012.38,474.64,96.95,0.70);
