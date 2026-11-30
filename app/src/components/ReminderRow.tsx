import { Pressable, StyleSheet, Text, View } from 'react-native';
import Feather from '@expo/vector-icons/Feather';
import { Colors } from '@/constants/Colors';
import { Fonts } from '@/constants/Fonts';
import { useLanguage } from '@/hooks/useLanguage';
import { recurrenceLabel } from '@/lib/recurrence';
import type { Reminder } from '@/types/models';

type ReminderRowProps = {
  reminder: Reminder;
  /** Called when the empty circle is pressed (reminder not done yet). */
  onComplete: (reminderId: string) => void;
  /** Called when the checked circle of a done reminder is pressed. Left out: it can't be unchecked. */
  onUncomplete?: (reminderId: string) => void;
  /** Called when the rest of the row is pressed (e.g. to open the edit screen). */
  onPress?: (reminderId: string) => void;
  /** Shows the day next to the time (for lists that mix several days). */
  showDate?: boolean;
  /** Hides the bottom separator (for the last row of a list). */
  isLast?: boolean;
};

function formatTime(iso: string, locale: string): string {
  return new Date(iso).toLocaleTimeString(locale, { hour: '2-digit', minute: '2-digit' });
}

function formatDay(iso: string, locale: string): string {
  return new Date(iso).toLocaleDateString(locale, { day: 'numeric', month: 'short' });
}

/** One reminder in a list: a check circle, the title and the due time. */
export default function ReminderRow({
  reminder,
  onComplete,
  onUncomplete,
  onPress,
  showDate = false,
  isLast = false,
}: ReminderRowProps) {
  const { t, locale } = useLanguage();
  const isDone = reminder.completed_at !== null;
  const isOverdue = !isDone && new Date(reminder.due_at) < new Date();
  const repeat = recurrenceLabel(t.recurrence, reminder.recurrence, reminder.recurrence_days);
  const isLocked = isDone && !onUncomplete;

  return (
    <View style={[styles.row, !isLast && styles.separator]}>
      <Pressable
        onPress={() => (isDone ? onUncomplete?.(reminder.id) : onComplete(reminder.id))}
        disabled={isLocked}
        hitSlop={10}
        accessibilityRole="checkbox"
        accessibilityLabel={
          isDone ? t.reminders.markNotDone(reminder.title) : t.reminders.markDone(reminder.title)
        }
        accessibilityState={{ checked: isDone, disabled: isLocked }}>
        {({ pressed }) => (
          // Pressing shows the state it will switch to.
          <Feather
            name={isDone !== pressed ? 'check-circle' : 'circle'}
            size={24}
            color={Colors.teal}
            style={isDone ? styles.done : undefined}
          />
        )}
      </Pressable>

      <Pressable
        onPress={onPress ? () => onPress(reminder.id) : undefined}
        disabled={!onPress}
        accessibilityRole={onPress ? 'button' : undefined}
        accessibilityHint={onPress ? t.reminders.opensReminder : undefined}
        style={({ pressed }) => [
          styles.body,
          isDone && styles.done,
          pressed && styles.bodyPressed,
        ]}>
        <View style={styles.texts}>
          <Text style={[styles.title, isDone && styles.titleDone]} numberOfLines={2}>
            {reminder.title}
          </Text>

          {(repeat || reminder.details) && (
            <View style={styles.meta}>
              {repeat && (
                <View style={styles.metaItem}>
                  <Feather name="repeat" size={11} color={Colors.teal} />
                  <Text style={styles.recurrence}>{repeat}</Text>
                </View>
              )}
              {reminder.details && (
                <Text style={styles.details} numberOfLines={1}>
                  {reminder.details}
                </Text>
              )}
            </View>
          )}
        </View>

        <View style={styles.when}>
          <Text style={[styles.time, isOverdue && styles.overdue]}>
            {formatTime(reminder.due_at, locale)}
          </Text>
          {isOverdue ? (
            <Text style={[styles.day, styles.overdue]}>{t.common.overdue}</Text>
          ) : (
            showDate && <Text style={styles.day}>{formatDay(reminder.due_at, locale)}</Text>
          )}
        </View>
      </Pressable>
    </View>
  );
}

const styles = StyleSheet.create({
  // ----- Row -----
  row: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 12,
    paddingVertical: 14,
  },
  separator: {
    borderBottomWidth: 1,
    borderBottomColor: Colors.line,
  },
  // Not on the whole row: a dimmed checkbox would look disabled.
  done: {
    opacity: 0.55,
  },

  // ----- Title and meta -----
  body: {
    flex: 1,
    flexDirection: 'row',
    alignItems: 'center',
    gap: 12,
  },
  bodyPressed: {
    opacity: 0.6,
  },
  texts: {
    flex: 1,
    gap: 4,
  },
  title: {
    fontFamily: Fonts.bodyBold,
    fontSize: 15,
    color: Colors.text,
  },
  titleDone: {
    textDecorationLine: 'line-through',
    color: Colors.textMuted,
  },
  meta: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 10,
  },
  metaItem: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 4,
  },
  recurrence: {
    fontFamily: Fonts.bodyBlack,
    fontSize: 11,
    color: Colors.teal,
  },
  details: {
    flexShrink: 1,
    fontFamily: Fonts.body,
    fontSize: 12,
    color: Colors.textMuted,
  },

  // ----- Time -----
  when: {
    alignItems: 'flex-end',
    gap: 2,
  },
  time: {
    fontFamily: Fonts.bodyBold,
    fontSize: 13,
    color: Colors.textMuted,
  },
  day: {
    fontFamily: Fonts.body,
    fontSize: 11,
    color: Colors.textMuted,
  },
  overdue: {
    color: Colors.coral,
    fontFamily: Fonts.bodyBlack,
  },
});
