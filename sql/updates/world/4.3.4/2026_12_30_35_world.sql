-- Trolling for Information uses spell_area to maintain the listening aura
-- (69991) only while the quest is incomplete. The redundant cleanup spell
-- 70071 requires area group 2183, which excludes the turn-in at Whitebeard's
-- Encampment (4837) and produces SPELL_FAILED_INCORRECT_AREA there.
UPDATE `quest_template` SET `RewardSpell`=0 WHERE `ID`=24489 AND `RewardSpell`=70071;
