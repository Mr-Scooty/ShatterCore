-- Both heroic Faceless Corruptors can be slowed, but not rooted or stunned.
-- Use the first runner's immunities on the second, including its difficulty template.
UPDATE creature_template SET mechanic_immune_mask=0x25CF3BFF WHERE entry IN (48844,48845);
