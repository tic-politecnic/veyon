// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCoreApplication>

#include "MacOSKeyboardLayout.h"
#include "MacOSPlatformPlugin.h"

#include <algorithm>
#include <csignal>
#include <sys/resource.h>
#include <sys/syslimits.h>

MacOSPlatformPlugin::MacOSPlatformPlugin(QObject* parent) :
	QObject(parent)
{
	// don't abort with SIGPIPE when writing to closed sockets e.g. while shutting down VncConnection
	::signal(SIGPIPE, SIG_IGN);

	// the default limit of open files on macOS (256) is too low for monitoring several classrooms:
	// each computer needs sockets plus pipes for ping processes
	struct rlimit openFilesLimit{};
	if (getrlimit(RLIMIT_NOFILE, &openFilesLimit) == 0)
	{
		const auto wantedLimit = std::min<rlim_t>(openFilesLimit.rlim_max, OPEN_MAX);
		if (openFilesLimit.rlim_cur < wantedLimit)
		{
			openFilesLimit.rlim_cur = wantedLimit;
			setrlimit(RLIMIT_NOFILE, &openFilesLimit);
		}
	}

	// apply the user's keyboard layout passed by MacOSCoreFunctions::runProgramAsAdmin()
	const auto arguments = QCoreApplication::arguments();
	const auto layoutOptionIndex = arguments.indexOf(QString::fromLatin1(MacOSKeyboardLayout::CommandLineOption));
	if (layoutOptionIndex >= 0 && layoutOptionIndex + 1 < arguments.size())
	{
		MacOSKeyboardLayout::selectLayout(arguments.at(layoutOptionIndex + 1));
	}
}
