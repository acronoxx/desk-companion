#pragma once

// Template of secrets.h: copy this file to include/secrets.h and fill in the values.
// secrets.h is ignored by git, this template is not: never put real values here.

// Supabase project (same values as app/.env.local).
// The publishable key is not secret: it only proves the request comes from our clients.
constexpr const char *SUPABASE_URL             = "https://<project-ref>.supabase.co";
constexpr const char *SUPABASE_PUBLISHABLE_KEY = "sb_publishable_...";
