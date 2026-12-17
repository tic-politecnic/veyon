// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QSettings>
#include <QSpinBox>

#include "ClusterSshFeaturePlugin.h"
#include "ClusterSshWindow.h"
#include "ComputerControlInterface.h"
#include "TranslationLoader.h"
#include "VeyonMasterInterface.h"


ClusterSshFeaturePlugin::ClusterSshFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_translationsLoaded(TranslationLoader::load(QStringLiteral("clusterssh"))),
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

	// connection settings, remembered for the next time (the user name is empty the first time)
	QSettings settings;

	QDialog dialog(master.mainWindow());
	dialog.setWindowTitle(m_clusterSshFeature.displayName());

	auto userNameEdit = new QLineEdit(settings.value(QStringLiteral("ClusterSsh/UserName")).toString(), &dialog);
	auto portSpinBox = new QSpinBox(&dialog);
	portSpinBox->setRange(1, 65535);
	portSpinBox->setValue(settings.value(QStringLiteral("ClusterSsh/Port"), DefaultSshPort).toInt());

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

	auto layout = new QFormLayout(&dialog);
	layout->addRow(new QLabel(tr("SSH terminals for %n computer(s).", "", static_cast<int>(computers.size())), &dialog));
	layout->addRow(tr("SSH user name:"), userNameEdit);
	layout->addRow(tr("SSH port:"), portSpinBox);
	layout->addRow(buttonBox);

	if (dialog.exec() != QDialog::Accepted || userNameEdit->text().trimmed().isEmpty())
	{
		return false;
	}

	const auto userName = userNameEdit->text().trimmed();
	const auto port = portSpinBox->value();
	settings.setValue(QStringLiteral("ClusterSsh/UserName"), userName);
	settings.setValue(QStringLiteral("ClusterSsh/Port"), port);

	QList<ClusterSshWindow::Host> hosts;
	hosts.reserve(computers.size());
	for (const auto& computerControlInterface : std::as_const(computers))
	{
		const auto& computer = computerControlInterface->computer();
		hosts.append({computer.displayName(), computer.hostName(), computer.networkObjectUid(), computer.macAddress()});
	}

	auto window = new ClusterSshWindow(hosts, userName, port);
	m_windows.append(window);
	window->show();

	return true;
}
