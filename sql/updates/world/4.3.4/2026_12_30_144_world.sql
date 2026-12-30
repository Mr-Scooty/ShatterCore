-- General Umbriss summons the Dwellers himself. Static copies never jump or despawn.
DELETE FROM creature WHERE map=670 AND id=45467 AND guid IN (340012,340013,340014) AND spawnMask=2;
-- Creature addons use the literal aura ID rather than selecting a spell by difficulty.
UPDATE creature_template_addon SET auras='90169' WHERE entry=48350 AND auras='74699';
