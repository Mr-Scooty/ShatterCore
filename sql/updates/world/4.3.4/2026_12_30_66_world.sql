-- The Emerald Dreamcatcher was still weekly in 4.3.4. Preserve the weekly
-- reset and let the first reward unlock Ferocitas the Dream Eater.
UPDATE quest_template_addon SET SpecialFlags=SpecialFlags | 1 WHERE ID=2438;
