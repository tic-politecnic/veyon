// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCoreApplication>

#include "MacOSKeyboardLayout.h"
#include "MacOSPlatformPlugin.h"

#include <csignal>

MacOSPlatformPlugin::MacOSPlatformPlugin(QObject* parent) :
	QObject(parent)
{
	// don't abort with SIGPIPE when writing to closed sockets e.g. while shutting down VncConnection
	::signal(SIGPIPE, SIG_IGN);

	// apply the user's keyboard layout passed by MacOSCoreFunctions::runProgramAsAdmin()
	const auto arguments = QCoreApplication::arguments();
	const auto layoutOptionIndex = arguments.indexOf(QString::fromLatin1(MacOSKeyboardLayout::CommandLineOption));
	if (layoutOptionIndex >= 0 && layoutOptionIndex + 1 < arguments.size())
	{
		MacOSKeyboardLayout::selectLayout(arguments.at(layoutOptionIndex + 1));
	}
}
