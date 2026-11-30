import { Alert, Platform } from 'react-native';

type ConfirmOptions = {
  title: string;
  message?: string;
  /** Label of the button that does the action (shown in red on iOS). */
  confirmLabel: string;
  cancelLabel: string;
};

/**
 * Asks the user to confirm a destructive action (delete, remove...).
 * On the phone: a native dialog with the two buttons. On the web (PC): the browser's
 * confirm dialog, because Alert.alert with buttons does nothing in react-native-web.
 *
 * @returns True if the user confirmed.
 */
export function confirmAction({
  title,
  message,
  confirmLabel,
  cancelLabel,
}: ConfirmOptions): Promise<boolean> {
  if (Platform.OS === 'web') {
    return Promise.resolve(window.confirm(message ? `${title}\n\n${message}` : title));
  }

  return new Promise((resolve) => {
    Alert.alert(
      title,
      message,
      [
        { text: cancelLabel, style: 'cancel', onPress: () => resolve(false) },
        { text: confirmLabel, style: 'destructive', onPress: () => resolve(true) },
      ],
      // Android: tapping outside the dialog closes it, it counts as "cancel".
      { cancelable: true, onDismiss: () => resolve(false) },
    );
  });
}
