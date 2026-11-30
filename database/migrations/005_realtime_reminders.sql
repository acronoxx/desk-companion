-- 005 — Live updates of the reminders in the app (Supabase Realtime).
-- Run once in the SQL Editor on a database created before this migration.
--
-- Realtime only sends the changes of the tables in the supabase_realtime publication.
-- RLS still applies: each user only receives their own reminders.
-- Not the devices table: last_seen_at changes every 30 s per device, that would be a lot
-- of messages for nothing (the app reloads the devices when it comes back to the foreground).

alter publication supabase_realtime add table public.reminders;
