// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include "MacOSServiceFunctions.h"


QString MacOSServiceFunctions::veyonServiceName() const
{
	return QStringLiteral("io.veyon.service");
}



bool MacOSServiceFunctions::isRegistered(const QString& name)
{
	Q_UNUSED(name)
	return false;
}



bool MacOSServiceFunctions::isRunning(const QString& name)
{
	Q_UNUSED(name)
	return false;
}



bool MacOSServiceFunctions::start(const QString& name)
{
	Q_UNUSED(name)
	return false;
}



bool MacOSServiceFunctions::stop(const QString& name)
{
	Q_UNUSED(name)
	return false;
}



bool MacOSServiceFunctions::install(const QString& name, const QString& filePath,
									StartMode startMode, const QString& displayName)
{
	Q_UNUSED(name)
	Q_UNUSED(filePath)
	Q_UNUSED(startMode)
	Q_UNUSED(displayName)
	return false;
}



bool MacOSServiceFunctions::uninstall(const QString& name)
{
	Q_UNUSED(name)
	return false;
}



bool MacOSServiceFunctions::setStartMode(const QString& name, StartMode startMode)
{
	Q_UNUSED(name)
	Q_UNUSED(startMode)

	// there is no Veyon Service on macOS, so there is nothing to configure -
	// report success so that applying an imported configuration doesn't fail
	return true;
}



bool MacOSServiceFunctions::runAsService(const QString& name, const ServiceEntryPoint& serviceEntryPoint)
{
	Q_UNUSED(name)

	serviceEntryPoint();

	return true;
}



void MacOSServiceFunctions::manageServerInstances()
{
}
