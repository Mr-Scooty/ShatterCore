-- Fresh out of the Grave. The questgiver is hidden when Mordo hands
-- the player over to the personal Agatha from spell 91768 (effect 0).
UPDATE spell_target_position SET PositionY=1703.36,PositionZ=137.198,Orientation=1.67552
 WHERE ID=91768 AND EffectIndex=0 AND MapID=0 AND PositionY=0 AND PositionZ=0;
UPDATE spell_area SET quest_end=24959,quest_end_status=3
 WHERE area=5692 AND spell=65051 AND quest_end=28608 AND racemask=16;
UPDATE creature_template_addon SET AnimTier=3,VisFlags=1 WHERE entry=49213;
