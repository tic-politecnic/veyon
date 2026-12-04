// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "PlatformSessionFunctions.h"

// clazy:excludeall=copyable-polymorphic

class MacOSSessionFunctions : public PlatformSessionFunctions
{
public:
	SessionId currentSessionId() override;

	SessionUptime currentSessionUptime() const override;
	QString currentSessionClientAddress() const override;
	QString currentSessionClientName() const override;
	QString currentSessionHostName() const override;

	QString currentSessionType() const override;
	bool currentSessionHasUser() const override;

	EnvironmentVariables currentSessionEnvironmentVariables() const override;
	QVariant querySettingsValueInCurrentSession(const QString& key) const override;
};
