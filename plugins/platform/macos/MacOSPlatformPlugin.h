// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "MacOSCoreFunctions.h"
#include "MacOSFilesystemFunctions.h"
#include "MacOSInputDeviceFunctions.h"
#include "MacOSNetworkFunctions.h"
#include "MacOSServiceFunctions.h"
#include "MacOSSessionFunctions.h"
#include "MacOSUserFunctions.h"
#include "PlatformPluginInterface.h"
#include "PluginInterface.h"

// Minimal platform plugin for macOS. It is meant for running Veyon Master and
// Veyon Configurator (teacher side) only - the student side (service, VNC
// server, input locking) is not supported on macOS.
class MacOSPlatformPlugin : public QObject, PlatformPluginInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.MacOSPlatform")
	Q_INTERFACES(PluginInterface PlatformPluginInterface)
public:
	explicit MacOSPlatformPlugin(QObject* parent = nullptr);
	~MacOSPlatformPlugin() override = default;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("d807222b-ef49-4c7a-ad98-0d8c772c51a0")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(0, 1);
	}

	QString name() const override
	{
		return QStringLiteral("MacOSPlatformPlugin");
	}

	QString description() const override
	{
		return tr("Plugin implementing abstract functions for the macOS platform");
	}

	QString vendor() const override
	{
		return QStringLiteral("Veyon Community");
	}

	QString copyright() const override
	{
		return QStringLiteral("Jaume Ferrando");
	}

	Plugin::Flags flags() const override
	{
		return Plugin::ProvidesDefaultImplementation;
	}

	PlatformCoreFunctions& coreFunctions() override
	{
		return m_coreFunctions;
	}

	PlatformFilesystemFunctions& filesystemFunctions() override
	{
		return m_filesystemFunctions;
	}

	PlatformInputDeviceFunctions& inputDeviceFunctions() override
	{
		return m_inputDeviceFunctions;
	}

	PlatformNetworkFunctions& networkFunctions() override
	{
		return m_networkFunctions;
	}

	PlatformServiceFunctions& serviceFunctions() override
	{
		return m_serviceFunctions;
	}

	PlatformSessionFunctions& sessionFunctions() override
	{
		return m_sessionFunctions;
	}

	PlatformUserFunctions& userFunctions() override
	{
		return m_userFunctions;
	}

private:
	MacOSCoreFunctions m_coreFunctions{};
	MacOSFilesystemFunctions m_filesystemFunctions{};
	MacOSInputDeviceFunctions m_inputDeviceFunctions{};
	MacOSNetworkFunctions m_networkFunctions{};
	MacOSServiceFunctions m_serviceFunctions{};
	MacOSSessionFunctions m_sessionFunctions{};
	MacOSUserFunctions m_userFunctions{};
};
