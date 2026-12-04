// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QHostInfo>
#include <QProcessEnvironment>

#include "MacOSSessionFunctions.h"


MacOSSessionFunctions::SessionId MacOSSessionFunctions::currentSessionId()
{
	return DefaultSessionId;
}



MacOSSessionFunctions::SessionUptime MacOSSessionFunctions::currentSessionUptime() const
{
	return InvalidSessionUptime;
}



QString MacOSSessionFunctions::currentSessionClientAddress() const
{
	return {};
}



QString MacOSSessionFunctions::currentSessionClientName() const
{
	return {};
}



QString MacOSSessionFunctions::currentSessionHostName() const
{
	return QHostInfo::localHostName();
}



QString MacOSSessionFunctions::currentSessionType() const
{
	return QStringLiteral("aqua");
}



bool MacOSSessionFunctions::currentSessionHasUser() const
{
	return true;
}



MacOSSessionFunctions::EnvironmentVariables MacOSSessionFunctions::currentSessionEnvironmentVariables() const
{
	EnvironmentVariables environmentVariables;

	const auto environment = QProcessEnvironment::systemEnvironment();
	for (const auto& key : environment.keys())
	{
		environmentVariables[key] = environment.value(key);
	}

	return environmentVariables;
}



QVariant MacOSSessionFunctions::querySettingsValueInCurrentSession(const QString& key) const
{
	Q_UNUSED(key)

	return {};
}
