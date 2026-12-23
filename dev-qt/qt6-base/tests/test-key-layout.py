# SPDX-License-Identifier: MIT
"""HaikuPorts #15116: Qt key events and shortcuts must follow the keymap.

Manual/driven reproducer (needs PyQt6 and a desktop). Logs the Qt key of
every key press and whether the Ctrl+Z shortcut (Alt/Command+Z on Haiku)
fires, to the file given as the first argument.

  keymap -l /boot/system/data/Keymaps/Dvorak
  python3 test-key-layout.py /boot/home/keys.log
  # press, on the physical keyboard: Z, Alt+Z, /, Alt+/, Control+Z,
  # Control+/   (QEMU monitor: sendkey z, alt-z, slash, alt-slash, ctrl-z,
  # ctrl-slash)
  keymap -r

Expected with Dvorak, where the physical / key types "z" and the physical
Z key types ";": the / key gives Key_Z and Alt+/ fires the shortcut; the
Z key gives Key_Semicolon and Alt+Z does not fire it; Control+/ gives
Key_Z and Control+Z gives Key_Semicolon (Control combinations type a
control character: their key comes from the keymap's unmodified
character). Before the fix the Qt key came from the US scan code table:
Key_Question for /, Key_Z for Z, and the shortcut fired on the physical
Z key; with only the typed-character patch, Control+/ was still
Key_Question.
"""
import sys

from PyQt6.QtCore import Qt
from PyQt6.QtGui import QKeySequence, QShortcut
from PyQt6.QtWidgets import QApplication, QWidget

log = open(sys.argv[1], "w", buffering=1)


class Window(QWidget):
    def keyPressEvent(self, event):
        key = event.key()
        name = (Qt.Key(key).name if key in Qt.Key._value2member_map_
            else hex(key))
        log.write("key %s text %r modifiers %s\n"
            % (name, event.text(), event.modifiers()))


app = QApplication(sys.argv)
window = Window()
window.setWindowTitle("qtkeys")
window.resize(300, 100)
shortcut = QShortcut(QKeySequence("Ctrl+Z"), window)
shortcut.activated.connect(
    lambda: log.write("SHORTCUT Ctrl+Z (undo) activated\n"))
window.show()
window.activateWindow()
app.exec()
