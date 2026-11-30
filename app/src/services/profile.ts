import { supabase } from '../lib/supabase';
import type { Profile } from '../types/models';

/**
 * Gets the profile of a user.
 *
 * @param userId - The user's id (session.user.id).
 * @throws If the profile does not exist or the network fails.
 */
export async function getProfile(userId: string): Promise<Profile> {
  const { data, error } = await supabase.from('profiles').select('*').eq('id', userId).single();

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

/**
 * Updates the display name of a user.
 *
 * @param userId - The user's id (session.user.id).
 * @param updates - The new display name.
 * @returns The updated profile.
 * @throws If the network fails.
 */
export async function updateProfile(
  userId: string,
  updates: Pick<Profile, 'display_name'>,
): Promise<Profile> {
  const { data, error } = await supabase
    .from('profiles')
    .update(updates)
    .eq('id', userId)
    .select('*')
    .single();

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

/** Storage bucket of the profile photos (see database/schema.sql). */
const AVATAR_BUCKET = 'avatars';

/** A photo picked on the phone (expo-image-picker asset). */
export type PickedImage = { uri: string; mimeType?: string | null };

/**
 * Gives the URL to show a profile photo.
 *
 * @param avatarPath - profiles.avatar_path (not null).
 */
export function getAvatarUrl(avatarPath: string): string {
  return supabase.storage.from(AVATAR_BUCKET).getPublicUrl(avatarPath).data.publicUrl;
}

/**
 * Uploads a new profile photo and saves its path in the profile, then deletes the old one.
 * Every upload gets a new name ("<user id>/<timestamp>.jpg"), so no cache shows the old photo.
 *
 * @param userId - The user's id (session.user.id).
 * @param image - The picked photo.
 * @param oldPath - The current avatar_path, deleted once the new one is saved (null: none).
 * @returns The updated profile.
 * @throws If the upload or the network fails (the old photo is kept).
 */
export async function uploadAvatar(
  userId: string,
  image: PickedImage,
  oldPath: string | null,
): Promise<Profile> {
  const contentType = image.mimeType ?? 'image/jpeg';
  const extension = contentType === 'image/jpeg' ? 'jpg' : contentType.split('/')[1];
  const path = `${userId}/${Date.now()}.${extension}`;

  // fetch reads the local file (file://) into bytes, which supabase-js can upload.
  const body = await (await fetch(image.uri)).arrayBuffer();
  const { error: uploadError } = await supabase.storage
    .from(AVATAR_BUCKET)
    .upload(path, body, { contentType });

  if (uploadError) {
    throw new Error(uploadError.message);
  }

  const { data, error } = await supabase
    .from('profiles')
    .update({ avatar_path: path })
    .eq('id', userId)
    .select('*')
    .single();

  if (error) {
    await supabase.storage.from(AVATAR_BUCKET).remove([path]); // don't leave an unused file
    throw new Error(error.message);
  }

  if (oldPath) {
    // Not fatal: the profile already points to the new photo.
    await supabase.storage.from(AVATAR_BUCKET).remove([oldPath]);
  }

  return data;
}

/**
 * Removes the profile photo: the app shows the initials again.
 *
 * @param userId - The user's id (session.user.id).
 * @param avatarPath - The current avatar_path.
 * @returns The updated profile.
 * @throws If the network fails.
 */
export async function removeAvatar(userId: string, avatarPath: string): Promise<Profile> {
  const { data, error } = await supabase
    .from('profiles')
    .update({ avatar_path: null })
    .eq('id', userId)
    .select('*')
    .single();

  if (error) {
    throw new Error(error.message);
  }

  await supabase.storage.from(AVATAR_BUCKET).remove([avatarPath]);
  return data;
}
