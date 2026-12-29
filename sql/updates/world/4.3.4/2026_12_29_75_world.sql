-- Normal boss equipment in The Vortex Pinnacle and Halls of Origination (4.3.4 JournalEncounterItem).
-- Roll one item per boss and two on Asaad. Leave mounts, quests and artifacts on their own rolls.

DELETE FROM creature_loot_template WHERE Entry=43878 AND Item IN (55830,55831,55832,55833,55834,56356,56357,56358,56359,56360);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(43878,55830,0,1,1,1),
(43878,55831,0,1,1,1),
(43878,55832,0,1,1,1),
(43878,55833,0,1,1,1),
(43878,55834,0,1,1,1);

DELETE FROM creature_loot_template WHERE Entry=43873 AND Item IN (55835,55838,55839,55840,55841,56361,56362,56363,56364,56365);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(43873,55835,0,1,1,1),
(43873,55838,0,1,1,1),
(43873,55839,0,1,1,1),
(43873,55840,0,1,1,1),
(43873,55841,0,1,1,1);

DELETE FROM creature_loot_template WHERE Entry=43875 AND (Item IN (52078,55842,55844,55845,55846,55847,55848,55849,55850,55851,55852,55853,56366,56367,56368,56369,56370,56371,56372,56373,56374,56375,56376) OR Reference=438750);
DELETE FROM reference_loot_template WHERE Entry=438750;
INSERT INTO reference_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(438750,55842,0,1,1,1),
(438750,55844,0,1,1,1),
(438750,55845,0,1,1,1),
(438750,55846,0,1,1,1),
(438750,55847,0,1,1,1),
(438750,55848,0,1,1,1),
(438750,55849,0,1,1,1),
(438750,55850,0,1,1,1),
(438750,55851,0,1,1,1),
(438750,55852,0,1,1,1),
(438750,55853,0,1,1,1);
INSERT INTO creature_loot_template (Entry,Item,Reference,Chance,GroupId,MinCount,MaxCount) VALUES
(43875,0,438750,100,0,2,2);

DELETE FROM creature_loot_template WHERE Entry=39425 AND Item IN (55886,55887,55888,55889,55890,56407,56408,56409,56410,56411);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(39425,55886,0,1,1,1),
(39425,55887,0,1,1,1),
(39425,55888,0,1,1,1),
(39425,55889,0,1,1,1),
(39425,55890,0,1,1,1);

DELETE FROM creature_loot_template WHERE Entry=39428 AND Item IN (56093,56094,56095,56096,56097,56422,56423,56424,56425,56426);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(39428,56093,0,1,1,1),
(39428,56094,0,1,1,1),
(39428,56095,0,1,1,1),
(39428,56096,0,1,1,1),
(39428,56097,0,1,1,1);

DELETE FROM creature_loot_template WHERE Entry=39788 AND Item IN (57855,57856,57857,57858,57860,57866,57867,57868,57869,57870);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(39788,57855,0,1,1,1),
(39788,57856,0,1,1,1),
(39788,57857,0,1,1,1),
(39788,57858,0,1,1,1),
(39788,57860,0,1,1,1);

DELETE FROM creature_loot_template WHERE Entry=39587 AND Item IN (55992,55993,55994,55995,55996,56412,56413,56414,56415,56416);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(39587,55992,0,1,1,1),
(39587,55993,0,1,1,1),
(39587,55994,0,1,1,1),
(39587,55995,0,1,1,1),
(39587,55996,0,1,1,1);

DELETE FROM creature_loot_template WHERE Entry=39731 AND Item IN (55997,55998,55999,56000,56001,56417,56418,56419,56420,56421);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(39731,55997,0,1,1,1),
(39731,55998,0,1,1,1),
(39731,55999,0,1,1,1),
(39731,56000,0,1,1,1),
(39731,56001,0,1,1,1);

DELETE FROM creature_loot_template WHERE Entry=39732 AND Item IN (57861,57862,57863,57864,57865,57871,57872,57873,57874,57875);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(39732,57861,0,1,1,1),
(39732,57862,0,1,1,1),
(39732,57863,0,1,1,1),
(39732,57864,0,1,1,1),
(39732,57865,0,1,1,1);

-- Adventurers must be carrying the Darkmoon Adventurer's Guide to find these artifacts.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=1 AND (SourceGroup,SourceEntry) IN
((43878,71715),(43875,71635),(39732,71635),(39425,71637)) AND ConditionTypeOrReference=2 AND ConditionValue1=71634;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(1,43878,71715,2,71634,1,'Ertan - A Treatise on Strategy requires the Darkmoon guide'),
(1,43875,71635,2,71634,1,'Asaad - Imbued Crystal requires the Darkmoon guide'),
(1,39732,71635,2,71634,1,'Setesh - Imbued Crystal requires the Darkmoon guide'),
(1,39425,71637,2,71634,1,'Anhuur - Mysterious Grimoire requires the Darkmoon guide');

-- General Umbriss was the only normal Grim Batol boss missing the level 84-85 dungeon rewards.
DELETE FROM creature_onkill_reward WHERE creature_id=39625;
INSERT INTO creature_onkill_reward (creature_id,RewOnKillRepFaction1,MaxStanding1,RewOnKillRepValue1,CurrencyId1,CurrencyCount1) VALUES
(39625,1162,7,150,395,3500);
