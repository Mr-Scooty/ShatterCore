-- Five identical Bloodfang Worgen were imported on the same step below Stoneward Prison.
-- Keep 376517 and the separate patrol on the roof.
DELETE FROM creature WHERE map=654 AND id=35118 AND PhaseId=170 AND terrainSwapMap=638
    AND guid IN (376518,376519,376526,376528);
