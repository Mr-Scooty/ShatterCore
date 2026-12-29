-- 2011 Winter Veil hats. The three Northrend bosses, Ripsnarl and Godfrey
-- wear them in heroic mode. The other Cataclysm bosses use both difficulties.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=1 AND SourceEntry IN (21524,21525)
  AND ConditionTypeOrReference=12 AND ConditionValue1=2;
DELETE FROM creature_loot_template WHERE (Entry IN (26731,29310,39679,39680,42333,49624,48943) AND Item=21524)
  OR (Entry IN (27655,40319,48784,49712) AND Item=21525);
INSERT INTO creature_loot_template (Entry,Item,Chance,Comment) VALUES
(39679,21524,100,'Corla, Herald of Twilight - Red Winter Hat'),
(39680,21524,100,'Corla, Herald of Twilight (Heroic) - Red Winter Hat'),
(42333,21524,100,'High Priestess Azil - Red Winter Hat'),
(49624,21524,100,'High Priestess Azil (Heroic) - Red Winter Hat'),
(48943,21524,100,'Admiral Ripsnarl (Heroic) - Red Winter Hat'),
(40319,21525,100,'Drahga Shadowburner - Green Winter Hat'),
(48784,21525,100,'Drahga Shadowburner (Heroic) - Green Winter Hat'),
(49712,21525,100,'Lord Godfrey (Heroic) - Green Winter Hat');

-- Also restrict the existing rare world drops to the event.
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment)
SELECT 1,Entry,Item,12,2,'Winter Hat - Feast of Winter Veil active'
FROM creature_loot_template WHERE Item IN (21524,21525) AND Reference=0;

-- The sweater is a permanent keepsake. Its use spell is seasonal.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=100343 AND ConditionTypeOrReference=12 AND ConditionValue1=2;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment)
VALUES (17,100343,12,2,'Festive Song - Feast of Winter Veil active');

-- Gaily Wrapped Present. Independent rolls for each of the four pets used to
-- produce empty gifts. Roll a guaranteed pet and a small chance of a second
-- distinct pet. Bonus pet and pattern weights are estimates.
UPDATE item_loot_template SET Chance=0,GroupId=1 WHERE Entry=21310 AND Item IN (21301,21305,21308,21309);
DELETE FROM reference_loot_template WHERE Entry=910120 AND Item IN (21301,21305,21308,21309);
INSERT INTO reference_loot_template (Entry,Item,Chance,GroupId,Comment)
SELECT 910120,Item,0,1,'Gaily Wrapped Present - bonus pet' FROM item_loot_template WHERE Entry=21310 AND Item IN (21301,21305,21308,21309);
DELETE FROM item_loot_template WHERE Entry=21310 AND Reference=910120;
INSERT INTO item_loot_template (Entry,Item,Reference,Chance,Comment)
VALUES (21310,910120,910120,1,'Gaily Wrapped Present - bonus pet');

-- A Ticking Present always contains a Mechanical Greench and may also
-- contain a crafting pattern from the Smokywood Pastures Special Gift.
UPDATE item_loot_template SET Chance=100 WHERE Entry=21327 AND Item=21325;
DELETE FROM item_loot_template WHERE Entry=21327 AND Item IN (17706,17709,17720,17722,17724,17725);
INSERT INTO item_loot_template (Entry,Item,Chance,GroupId,Comment)
SELECT 21327,Item,Chance/10,1,'Ticking Present - bonus pattern' FROM item_loot_template
WHERE Entry=17726 AND Item IN (17706,17709,17720,17722,17724,17725);
