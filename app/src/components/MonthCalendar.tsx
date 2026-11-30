import { useState } from 'react';
import { Pressable, StyleSheet, Text, View } from 'react-native';
import Feather from '@expo/vector-icons/Feather';
import { Colors } from '@/constants/Colors';
import { Fonts } from '@/constants/Fonts';
import { useLanguage } from '@/hooks/useLanguage';

type MonthCalendarProps = {
  /** Any date in the month to show. */
  month: Date;
  /** The selected day, highlighted in yellow. */
  selected: Date;
  onSelect: (day: Date) => void;
  /** Called with -1 or +1 when the arrows are pressed. */
  onChangeMonth: (delta: -1 | 1) => void;
  /** Called with the 1st of the month picked in the month / year picker (title pressed). */
  onPickMonth: (month: Date) => void;
  /** Days with reminders to do (coral dot), as `Date.toDateString()` keys. */
  markedDays: Set<string>;
  /** Days with events of outside calendars (teal dot), same keys. */
  eventDays?: Set<string>;
};

/**
 * The weeks of the month, Monday first: 7 cells each, null before the 1st and after the last day.
 * Rendered as real rows (not one wrapping list of 1/7 % cells, which rounding can push to 8 per
 * line on a phone).
 */
function monthWeeks(month: Date): (Date | null)[][] {
  const year = month.getFullYear();
  const monthIndex = month.getMonth();
  const offset = (new Date(year, monthIndex, 1).getDay() + 6) % 7; // getDay() starts on Sunday
  const dayCount = new Date(year, monthIndex + 1, 0).getDate();

  const cells: (Date | null)[] = Array.from({ length: offset }, () => null);
  for (let day = 1; day <= dayCount; day++) {
    cells.push(new Date(year, monthIndex, day));
  }
  while (cells.length % 7 !== 0) cells.push(null);

  const weeks: (Date | null)[][] = [];
  for (let i = 0; i < cells.length; i += 7) weeks.push(cells.slice(i, i + 7));
  return weeks;
}

/** The 12 months, as rows of 3 (Jan Feb Mar / Apr May Jun...). */
const MONTH_ROWS = [0, 3, 6, 9].map((start) => [start, start + 1, start + 2]);

/**
 * A month grid: arrows to change month, dots under the days that have reminders or events.
 * Pressing the title opens a month / year picker in place of the grid: the arrows then
 * change the year, a month closes it.
 */
export default function MonthCalendar({
  month,
  selected,
  onSelect,
  onChangeMonth,
  onPickMonth,
  markedDays,
  eventDays,
}: MonthCalendarProps) {
  const { t, locale } = useLanguage();
  /** The year shown in the picker. null = picker closed, the days are shown. */
  const [pickerYear, setPickerYear] = useState<number | null>(null);
  const isPicking = pickerYear !== null;
  const today = new Date();
  const todayKey = today.toDateString();
  const selectedKey = selected.toDateString();
  const title = isPicking
    ? String(pickerYear)
    : month.toLocaleDateString(locale, { month: 'long', year: 'numeric' });

  const handleArrow = (delta: -1 | 1) => {
    if (isPicking) setPickerYear(pickerYear + delta);
    else onChangeMonth(delta);
  };

  const pickMonth = (monthIndex: number) => {
    if (pickerYear === null) return;
    onPickMonth(new Date(pickerYear, monthIndex, 1));
    setPickerYear(null);
  };

  return (
    <View>
      {/* ----- Month switcher ----- */}
      <View style={styles.toolbar}>
        <ArrowButton
          icon="chevron-left"
          label={isPicking ? t.calendar.previousYear : t.calendar.previousMonth}
          onPress={() => handleArrow(-1)}
        />
        <Pressable
          onPress={() => setPickerYear(isPicking ? null : month.getFullYear())}
          accessibilityRole="button"
          accessibilityLabel={isPicking ? t.calendar.closePicker : t.calendar.openPicker}
          accessibilityState={{ expanded: isPicking }}
          hitSlop={6}
          style={({ pressed }) => [styles.titleButton, pressed && styles.titleButtonPressed]}>
          <Text style={styles.title}>{title}</Text>
          <Feather name={isPicking ? 'chevron-up' : 'chevron-down'} size={18} color={Colors.ink} />
        </Pressable>
        <ArrowButton
          icon="chevron-right"
          label={isPicking ? t.calendar.nextYear : t.calendar.nextMonth}
          onPress={() => handleArrow(1)}
        />
      </View>

      {/* ----- Month / year picker, in place of the days ----- */}
      {isPicking &&
        MONTH_ROWS.map((row) => (
          <View key={row[0]} style={styles.monthRow}>
            {row.map((monthIndex) => {
              const isShown = monthIndex === month.getMonth() && pickerYear === month.getFullYear();
              const isCurrent =
                monthIndex === today.getMonth() && pickerYear === today.getFullYear();
              const label = new Date(pickerYear, monthIndex, 1).toLocaleDateString(locale, {
                month: 'short',
              });
              return (
                <Pressable
                  key={monthIndex}
                  onPress={() => pickMonth(monthIndex)}
                  accessibilityRole="button"
                  accessibilityLabel={new Date(pickerYear, monthIndex, 1).toLocaleDateString(
                    locale,
                    { month: 'long', year: 'numeric' },
                  )}
                  accessibilityState={{ selected: isShown }}
                  style={({ pressed }) => [
                    styles.monthCell,
                    isCurrent && styles.dayToday,
                    isShown && styles.daySelected,
                    pressed && !isShown && styles.monthCellPressed,
                  ]}>
                  <Text
                    style={[styles.dayText, isCurrent && !isShown && styles.dayTextToday]}
                    numberOfLines={1}>
                    {label}
                  </Text>
                </Pressable>
              );
            })}
          </View>
        ))}

      {/* ----- Weekday names ----- */}
      {!isPicking && (
        <View style={styles.week}>
          {t.recurrence.dayShort.map((weekday) => (
            <Text key={weekday} style={[styles.cell, styles.weekday]}>
              {weekday}
            </Text>
          ))}
        </View>
      )}

      {/* ----- Days, one row per week ----- */}
      {!isPicking &&
        monthWeeks(month).map((week, weekIndex) => (
          <View key={weekIndex} style={styles.week}>
            {week.map((day, index) => {
              if (day === null) return <View key={`empty-${index}`} style={styles.cell} />;

              const key = day.toDateString();
              const isSelected = key === selectedKey;
              const isToday = key === todayKey;

              return (
                <Pressable
                  key={key}
                  onPress={() => onSelect(day)}
                  accessibilityRole="button"
                  accessibilityLabel={day.toLocaleDateString(locale, {
                    weekday: 'long',
                    day: 'numeric',
                    month: 'long',
                  })}
                  accessibilityState={{ selected: isSelected }}
                  style={styles.cell}>
                  <View
                    style={[
                      styles.day,
                      isToday && styles.dayToday,
                      isSelected && styles.daySelected,
                    ]}>
                    <Text style={[styles.dayText, isToday && !isSelected && styles.dayTextToday]}>
                      {day.getDate()}
                    </Text>
                  </View>
                  {/* Fixed height, so days with and without dots line up. */}
                  <View style={styles.dots}>
                    {markedDays.has(key) && <View style={[styles.dot, styles.dotVisible]} />}
                    {eventDays?.has(key) && <View style={[styles.dot, styles.dotEvent]} />}
                  </View>
                </Pressable>
              );
            })}
          </View>
        ))}
    </View>
  );
}

type ArrowButtonProps = {
  icon: 'chevron-left' | 'chevron-right';
  label: string;
  onPress: () => void;
};

function ArrowButton({ icon, label, onPress }: ArrowButtonProps) {
  return (
    <Pressable
      onPress={onPress}
      accessibilityRole="button"
      accessibilityLabel={label}
      hitSlop={6}
      style={({ pressed }) => [styles.arrow, pressed && styles.arrowPressed]}>
      <Feather name={icon} size={20} color={Colors.ink} />
    </Pressable>
  );
}

const DAY_SIZE = 36;

const styles = StyleSheet.create({
  // ----- Month switcher -----
  toolbar: {
    flexDirection: 'row',
    alignItems: 'center',
    justifyContent: 'space-between',
    marginBottom: 14,
  },
  titleButton: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 4,
    paddingHorizontal: 10,
    paddingVertical: 4,
    borderRadius: 14,
  },
  titleButtonPressed: {
    backgroundColor: Colors.surfaceAlt,
  },
  title: {
    fontFamily: Fonts.title,
    fontSize: 22,
    color: Colors.ink,
  },

  // ----- Month / year picker -----
  monthRow: {
    flexDirection: 'row',
    gap: 10,
    marginBottom: 10,
  },
  monthCell: {
    flex: 1,
    height: 44,
    borderRadius: 22,
    borderWidth: 2,
    borderColor: 'transparent',
    alignItems: 'center',
    justifyContent: 'center',
  },
  monthCellPressed: {
    backgroundColor: Colors.surfaceAlt,
  },
  arrow: {
    width: 38,
    height: 38,
    borderRadius: 19,
    borderWidth: 2,
    borderColor: Colors.ink,
    backgroundColor: Colors.surface,
    alignItems: 'center',
    justifyContent: 'center',
  },
  arrowPressed: {
    backgroundColor: Colors.yellow,
  },

  // ----- Grid -----
  week: {
    flexDirection: 'row',
  },
  cell: {
    // 7 equal shares of the row, whatever the screen width.
    flex: 1,
    minWidth: 0,
    alignItems: 'center',
    paddingVertical: 4,
  },
  weekday: {
    fontFamily: Fonts.bodyBlack,
    fontSize: 11,
    textTransform: 'uppercase',
    textAlign: 'center',
    color: Colors.textMuted,
  },

  // ----- Day -----
  day: {
    width: DAY_SIZE,
    height: DAY_SIZE,
    borderRadius: DAY_SIZE / 2,
    borderWidth: 2,
    borderColor: 'transparent',
    alignItems: 'center',
    justifyContent: 'center',
  },
  dayToday: {
    borderColor: Colors.teal,
  },
  daySelected: {
    backgroundColor: Colors.yellow,
    borderColor: Colors.ink,
  },
  dayText: {
    fontFamily: Fonts.bodyBold,
    fontSize: 14,
    color: Colors.text,
  },
  dayTextToday: {
    color: Colors.teal,
    fontFamily: Fonts.bodyBlack,
  },
  dots: {
    flexDirection: 'row',
    gap: 3,
    height: 6,
    marginTop: 3,
  },
  dot: {
    width: 6,
    height: 6,
    borderRadius: 3,
    backgroundColor: 'transparent',
  },
  dotEvent: {
    backgroundColor: Colors.teal,
  },
  dotVisible: {
    backgroundColor: Colors.coral,
  },
});
