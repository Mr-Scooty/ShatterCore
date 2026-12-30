-- Both Water of Vision spells summon a vehicle and put the caster into
-- its hidden seat. The wolf's route runs from the tribal fire to Sungraze.
UPDATE creature_template SET VehicleId=550,ScriptName='npc_mulgore_spirit_guide' WHERE entry IN (36790,36834);
