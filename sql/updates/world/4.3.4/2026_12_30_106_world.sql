-- The two Duskwither orbs use a second, scripted spell to translocate
-- the player. Keep the player as the caster and target for both spells.
UPDATE gameobject_template SET Data23=1 WHERE entry IN (180911,180912);

-- Keep the existing walk-in teleports for ghosts.
DELETE FROM areatrigger_scripts WHERE entry IN (4233,4267);
INSERT INTO areatrigger_scripts (entry,ScriptName) VALUES
(4233,'at_duskwither_spire_orb'),
(4267,'at_duskwither_spire_orb');
