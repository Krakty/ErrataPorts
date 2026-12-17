// SPDX-License-Identifier: MIT
// QStandardPaths::writableLocation(RuntimeLocation) must return an existing
// directory (haikuports#14337: KF6 applications could not start KIO workers
// until the directory had been created by something else).
// Build: g++ -fPIC runtime-location.cpp -o runtime-location \
//     -I/boot/system/develop/headers/Qt6 -lQt6Core
// Run after removing ~/config/settings/runtime-location.
#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <cstdio>

int
main(int argc, char** argv)
{
	QCoreApplication app(argc, argv);
	const QString path
		= QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
	const bool exists = !path.isEmpty() && QDir(path).exists();
	printf("%s: RuntimeLocation %s %s\n", exists ? "PASS" : "FAIL",
		qPrintable(path), exists ? "exists" : "does not exist");
	return exists ? 0 : 1;
}
