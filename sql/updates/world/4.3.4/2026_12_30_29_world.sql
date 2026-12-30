-- The targeting device summons 42929 at the selected point. Let Mekkatorque
-- command the battle and restrict his area damage to Crushcog's mech.
UPDATE `creature_template` SET `ScriptName`='npc_iceflow_razlo_crushcog', `RegenHealth`=0 WHERE `entry`=42839;
UPDATE `creature_template` SET `ScriptName`='npc_iceflow_mekkatorque' WHERE `entry`=42849;
UPDATE `creature_template` SET `ScriptName`='npc_iceflow_orbital_target' WHERE `entry`=42929;
UPDATE `creature_template` SET `ScriptName`='npc_brewnall_jarvi_shadowstep' WHERE `entry`=42353;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=80220;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(13,1,80220,0,31,0,3,42839,0,'Mekkatorque damage targets the mech at Iceflow Lake');
