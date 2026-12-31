-- Heroic Zul'Gurub. Roll the rare mounts separately from the guaranteed epics.
DELETE FROM `creature_loot_template` WHERE (`Entry`, `Item`) IN ((52151, 68823), (52059, 68824), (52148, 69774));
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Chance`, `QuestRequired`, `Comment`) VALUES
(52151, 68823, 1, 0, 'Bloodlord Mandokir - Armored Razzashi Raptor'),
(52059, 68824, 1, 0, 'High Priestess Kilnara - Swift Zulian Panther'),
(52148, 69774, 100, 1, 'Jin''do the Godbreaker - Zul''Gurub Stone (Booty Bay''s Interests)');

-- The quest item hint was only on the unused difficulty template.
DELETE FROM `creature_questitem` WHERE `CreatureEntry` = 52148 AND `ItemId` = 69774;
INSERT INTO `creature_questitem` (`CreatureEntry`, `Idx`, `ItemId`) VALUES (52148, 0, 69774);
