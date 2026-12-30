-- Disguise spell 30298 already sends event 10675 to summon Geezle.
-- Only the summoned actor should arrange the meeting on Traitor's Cove.
UPDATE creature_template SET ScriptName='npc_geezle' WHERE entry=17318;
