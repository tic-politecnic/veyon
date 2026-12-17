// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QInputDialog>
#include <QMessageBox>
#include <QSettings>

#include "ClusterSshFeaturePlugin.h"
#include "ClusterSshWindow.h"
#include "ComputerControlInterface.h"
#include "VeyonMasterInterface.h"


ClusterSshFeaturePlugin::ClusterSshFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_clusterSshFeature(QStringLiteral("ClusterSsh"),
						Feature::Flag::Action | Feature::Flag::Master,
						Feature::Uid("2f97d62a-0649-4c3f-8095-2e213fb06245"),
						Feature::Uid(),
						tr("Cluster SSH"), {},
						tr("Open SSH terminals to the selected computers and type commands into all of them at once."),
						QStringLiteral(":/clusterssh/terminal.png")),
	m_features({m_clusterSshFeature})
{
}



ClusterSshFeaturePlugin::~ClusterSshFeaturePlugin()
{
	for (const auto& window : std::as_const(m_windows))
	{
		delete window;
	}
}



bool ClusterSshFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
											 const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(featureUid)
	Q_UNUSED(operation)
	Q_UNUSED(arguments)
	Q_UNUSED(computerControlInterfaces)

	// master side only
	return false;
}



bool ClusterSshFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
										   const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature.uid() != m_clusterSshFeature.uid())
	{
		return false;
	}

	// Veyon Master passes all computers of the current view, so prefer the selected ones
	auto computers = master.selectedComputerControlInterfaces();
	if (computers.isEmpty())
	{
		computers = computerControlInterfaces;
	}

	if (computers.isEmpty())
	{
		QMessageBox::information(master.mainWindow(), m_clusterSshFeature.displayName(),
								 tr("Please select the computers to open SSH terminals to."));
		return false;
	}

	// TODO: move to a configuration page (phase 5)
	QSettings settings;
	bool ok = false;
	const auto userName = QInputDialog::getText(master.mainWindow(), m_clusterSshFeature.displayName(),
												tr("SSH user name:"), QLineEdit::Normal,
												// last used user name, empty the first time
												settings.value(QStringLiteral("ClusterSsh/UserName")).toString(),
												&ok);
	if (ok == false || userName.trimmed().isEmpty())
	{
		return false;
	}
	settings.setValue(QStringLiteral("ClusterSsh/UserName"), userName.trimmed());

	QList<ClusterSshWindow::Host> hosts;
	hosts.reserve(computers.size());
	for (const auto& computerControlInterface : std::as_const(computers))
	{
		const auto& computer = computerControlInterface->computer();
		hosts.append({computer.displayName(), computer.hostName()});
	}

	auto window = new ClusterSshWindow(hosts, userName.trimmed());
	m_windows.append(window);
	window->show();

	return true;
}
