-- The Vengeance of Elune. The Bough is a kill objective. Preserve its no-XP
-- and no-loot flags while allowing lethal damage.
UPDATE creature_template SET StaticFlags=StaticFlags & ~8 WHERE entry=34521;

-- Make each Starfall impact a triggered cast. A normal cast interrupts the
-- eight-second channel on the first tick.
UPDATE spell_scripts SET dataint=dataint | 1 WHERE id=65797 AND effIndex=0 AND command=15 AND datalong=65822 AND datalong2=0;
