// SPDX-License-Identifier: MIT
// QCA must not crash in QCA::deinit() when it unloads its provider plugins
// (haikuports#14741: Psi+ showed a crash report at every exit).
// Build: g++ unload-test.cpp -o unload-test -fPIC \
//     -I/boot/system/develop/headers/QtCrypto -I/boot/system/develop/headers/QtCore \
//     $(pkg-config --cflags --libs qca2-qt5 Qt5Core)
#include <QtCore/QCoreApplication>
#include <QtCrypto>
#include <cstdio>

int
main(int argc, char** argv)
{
	QCoreApplication app(argc, argv);
	{
		QCA::Initializer init;
		// Loads the plugins, as Psi+ does at start.
		QStringList providers;
		for (QCA::Provider* p : QCA::providers())
			providers << p->name();
		printf("providers: %s\n", qPrintable(providers.join(QStringLiteral(", "))));
		if (providers.isEmpty()) {
			printf("FAIL: no provider plugins found\n");
			return 1;
		}
	}
	// QCA::Initializer's destructor ran QCA::deinit(), which unloads them.
	printf("PASS: plugins unloaded\n");
	return 0;
}
