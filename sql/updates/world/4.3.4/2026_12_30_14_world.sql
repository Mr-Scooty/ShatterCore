-- Stonecore's exit (6194) returns to Deepholm, also the corpse map in Map.dbc.
-- GetGoBackTrigger uses this parent to recover a character who cannot re-enter.
UPDATE `instance_template` SET `parent` = 646 WHERE `map` = 725 AND `parent` = 0;
