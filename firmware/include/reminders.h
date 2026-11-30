#pragma once
#include <Arduino.h>
#include "types.h"

// Refreshes the list from the device-sync JSON (fetchSyncJson).
// Returns false if the JSON is invalid (the old list is kept).
bool updateReminders(const String &json);

// Empties the list (the device was deleted in the app).
void clearReminders();

// True if at least one reminder is due (remindAt <= now), alerted or not:
// a task is waiting to be done, the LED must stay on.
bool hasDueReminder(time_t now);

// Returns the first reminder that is due (remindAt <= now) and not alerted yet,
// or nullptr if there is none.
const Reminder *getDueReminder(time_t now);

// Marks a reminder as alerted, so getDueReminder doesn't return it again.
void markAlerted(const char *id);

// True if the reminder `id` is still in the list and due (remindAt <= now).
// False once it was marked as done in the app: gone from the list (one-off),
// or moved to its next occurrence (recurring, remindAt is in the future).
bool isReminderDue(const char *id, time_t now);

// Debug: prints the whole list on Serial.
void printReminders();
