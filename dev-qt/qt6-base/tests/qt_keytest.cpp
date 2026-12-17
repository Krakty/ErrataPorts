/*
 * SPDX-License-Identifier: MIT
 *
 * Reproducer for haikuports#14799: prints the Qt key code and text of every
 * key press, to compare with the character the keymap produces.
 *   g++ qt_keytest.cpp -o qt_keytest $(pkg-config --cflags --libs Qt6Widgets)
 *   ./qt_keytest > keys.txt   (quits on Escape)
 * With the French keymap, the key right of 0 types ')'. Qt must report
 * Qt::Key_ParenRight (0x29) for it, not Qt::Key_Minus (0x2d) from the key's
 * position on a US keyboard, or applications that look at key() (Qalculate)
 * insert a minus.
 */

#include <QApplication>
#include <QKeyEvent>
#include <QWidget>

#include <stdio.h>


class KeyWidget : public QWidget {
public:
	KeyWidget()
	{
		setFocusPolicy(Qt::StrongFocus);
		resize(300, 200);
		setWindowTitle("qt_keytest");
	}

protected:
	void keyPressEvent(QKeyEvent* event) override
	{
		if (event->key() == Qt::Key_Escape) {
			QApplication::quit();
			return;
		}
		printf("key=0x%x text='%s' modifiers=0x%x\n", event->key(),
			event->text().toUtf8().constData(), (int)event->modifiers());
		fflush(stdout);
	}
};


int
main(int argc, char** argv)
{
	QApplication app(argc, argv);
	KeyWidget widget;
	widget.show();
	widget.activateWindow();
	return app.exec();
}
