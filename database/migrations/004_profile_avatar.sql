-- 004 — Profile photo.
-- Run once in the SQL Editor on a database created before this migration.
--
-- The photo is stored in Supabase Storage, bucket "avatars", at "<user id>/<timestamp>.<ext>".
-- profiles.avatar_path keeps that path (null = no photo, the app shows the initials).
-- A new name for every upload: the old URL can't stay in a cache showing the old photo.

alter table public.profiles add column if not exists avatar_path text;

-- Public bucket: the app shows the photo with a plain URL, no signed URL to renew.
-- Anyone with the exact URL can see the photo (the path contains the user id + a timestamp),
-- nobody can list the bucket. Max 5 MB, images only.
insert into storage.buckets (id, name, public, file_size_limit, allowed_mime_types)
values ('avatars', 'avatars', true, 5242880, array['image/jpeg', 'image/png', 'image/webp', 'image/heic'])
on conflict (id) do nothing;

-- Each user only writes in their own folder (first part of the path = their id).
create policy "Read own avatars" on storage.objects
  for select using (bucket_id = 'avatars' and (storage.foldername(name))[1] = (select auth.uid())::text);
create policy "Upload own avatars" on storage.objects
  for insert with check (bucket_id = 'avatars' and (storage.foldername(name))[1] = (select auth.uid())::text);
create policy "Delete own avatars" on storage.objects
  for delete using (bucket_id = 'avatars' and (storage.foldername(name))[1] = (select auth.uid())::text);
