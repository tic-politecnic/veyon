// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include "MacOSPlatformPlugin.h"

#include <csignal>

MacOSPlatformPlugin::MacOSPlatformPlugin(QObject* parent) :
	QObject(parent)
{
	// don't abort with SIGPIPE when writing to closed sockets e.g. while shutting down VncConnection
	::signal(SIGPIPE, SIG_IGN);
}
