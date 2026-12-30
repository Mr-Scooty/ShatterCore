-- These accept spells use a destination at the caster. Let only the
-- questing player cast them, once, after the quest has been added.
UPDATE quest_template_addon SET SourceSpellID=0 WHERE ID IN (14465,24902,26706);
DELETE FROM smart_scripts WHERE source_type=0 AND ((entryorguid IN (36452,38611) AND id=2) OR (entryorguid=43727 AND id=1));
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,action_type,action_param1,action_param2,target_type,comment) VALUES
(36452,0,2,19,100,14465,85,69255,2,7,'Gwen Armstead - Accept To Greymane Manor - Player summons Swift Mountain Horse'),
(38611,0,2,19,100,24902,85,72470,2,7,'Lorna Crowley - Accept The Hunt For Sylvanas - Player summons Tobias'),
(43727,0,1,19,100,26706,85,81877,2,7,'Lorna Crowley - Accept Endgame - Player summons Hippogryph');

-- Alas, Gilneas! The activate-object effect needs the observatory telescope.
UPDATE gameobject SET PhaseId=186 WHERE guid=236518 AND id=197338 AND map=654;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceGroup=2 AND SourceEntry=69257;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(13,2,69257,31,5,197338,'Gilneas - Activate the telescope at the observatory');

-- The bat has a player-controlled flying seat. Enable flight on its template.
INSERT INTO creature_template_movement (CreatureId,Flight) VALUES (38540,2),(43751,2),(43713,2)
ON DUPLICATE KEY UPDATE Flight=2;

-- Iron Bomb uses TARGET_UNIT_DEST_AREA_ENTRY. Without this list the blast
-- can also kill the rider's own bat on a low pass.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceGroup=1 AND SourceEntry=72247;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(13,1,72247,0,31,3,38287,'Iron Bomb - Forsaken Catapult'),
(13,1,72247,1,31,3,38363,'Iron Bomb - Forsaken Invader');

-- The vehicle accessory loader requires a ride spell before it will install
-- the Wolfmaw Outrider in seat 0. Only the accessory should be able to board.
DELETE FROM npc_spellclick_spells WHERE npc_entry=37939 AND spell_id=46598;
INSERT INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type) VALUES (37939,46598,1,0);
DELETE FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=37939 AND SourceEntry=46598;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(18,37939,46598,31,3,37938,'Riding War Wolf - only Wolfmaw Outriders may board');
