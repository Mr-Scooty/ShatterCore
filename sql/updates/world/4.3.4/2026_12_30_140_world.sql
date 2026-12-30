-- Restore the four heroic wind-tunnel pads to the platform collision surface.
UPDATE creature SET position_z=CASE guid
    WHEN 339651 THEN 35.711
    WHEN 339652 THEN 35.409
    WHEN 339658 THEN 35.417
    WHEN 339660 THEN 35.588 END
WHERE map=755 AND id=48097 AND guid IN (339651,339652,339658,339660);
