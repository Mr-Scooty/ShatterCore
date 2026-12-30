-- Thonk's Spyglass and the four rescue spells. The server-side spells
-- 73750-73753 exist in spell_dbc but have no effects in client build 15595.
DELETE FROM spell_script_names WHERE spell_id=73817 AND ScriptName='spell_thonks_spyglass';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (73817,'spell_thonks_spyglass');
UPDATE creature_template SET ScriptName='npc_watershed_telescope' WHERE entry IN (39320,39345,39346,39347);
UPDATE creature_template SET ScriptName='npc_thonk' WHERE entry=39323;
INSERT INTO gameobject (id,map,zoneId,areaId,PhaseId,position_x,position_y,position_z,rotation3,spawntimesecs,animprogress,state)
SELECT 203084,1,14,362,169,392.245,-4584.6,76.7233,1,300,255,1
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE id=203084 AND map=1 AND position_x BETWEEN 388 AND 396 AND position_y BETWEEN -4589 AND -4580);
DELETE FROM spelleffect_dbc WHERE SpellID IN (73750,73751,73752,73753) AND EffectIndex=0;
INSERT INTO spelleffect_dbc (Id,Effect,EffectChainAmplitude,EffectMiscValue,EffectImplicitTargetA,SpellID,EffectIndex,Comment) VALUES
(160152,134,1,39331,1,73750,0,'Watershed Patrol - Tekla'),
(160153,134,1,39332,1,73751,0,'Watershed Patrol - Raggaran'),
(160154,134,1,39333,1,73752,0,'Watershed Patrol - Misha'),
(160155,134,1,39334,1,73753,0,'Watershed Patrol - Zen''Taji');

-- Tekla starts inside the flooded hut. The second spawn stood partway
-- along her route. Let each escort take its own path to Raggaran.
DELETE FROM creature WHERE guid=310152 AND id=39325;
UPDATE creature_template SET npcflag=npcflag | 1, ScriptName='npc_grandmatron_tekla' WHERE entry=39325;
UPDATE quest_template_addon SET SpecialFlags=SpecialFlags | 2 WHERE ID=25189;
UPDATE creature_template SET AIName='', ScriptName='npc_wayward_plainstrider' WHERE entry=39337;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=39337;
