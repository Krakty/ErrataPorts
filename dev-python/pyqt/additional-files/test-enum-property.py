# SPDX-License-Identifier: MIT
#
# haikuports#3717 (calibre first-run crash) reproducer.
#
# Set an enum-typed Qt property from a constructor keyword argument, as
# calibre's QuickviewSplitter does (QSplitter(parent=..., orientation=...)),
# once Qt::Orientation is a registered meta type. The Haiku platform plugin
# registers it (for its queued wheel event signal) as soon as a window
# exists; calibre's first-run wizard is such a window. PyQt5's Chimera then
# handed the enum's sip type to sipForceConvertToType(), which treats it as a
# mapped type and calls a garbage convertor: segfault.
import sys

from PyQt5.QtCore import QMetaType, Qt
from PyQt5.QtWidgets import QApplication, QSplitter, QWidget

app = QApplication(sys.argv)
print("Qt::Orientation meta type before:", QMetaType.type("Qt::Orientation"),
      flush=True)
s = QSplitter(parent=None, orientation=Qt.Orientation.Vertical)
assert s.orientation() == Qt.Orientation.Vertical

w = QWidget()
w.show()
app.processEvents()
print("Qt::Orientation meta type with a window:",
      QMetaType.type("Qt::Orientation"), flush=True)

s = QSplitter(parent=None, orientation=Qt.Orientation.Vertical)
assert s.orientation() == Qt.Orientation.Vertical
s = QSplitter(parent=None, orientation=Qt.Orientation.Horizontal)
assert s.orientation() == Qt.Orientation.Horizontal
print("PASS", flush=True)
