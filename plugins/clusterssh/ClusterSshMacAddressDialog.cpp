// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QTableWidget>
#include <QTemporaryFile>
#include <QVBoxLayout>

#include "ClusterSshMacAddressDialog.h"
#include "PlatformCoreFunctions.h"
#include "PlatformPluginInterface.h"
#include "VeyonConfiguration.h"
#include "VeyonCore.h"


ClusterSshMacAddressDialog::ClusterSshMacAddressDialog(const QList<Entry>& entries, QWidget* parent) :
	QDialog(parent),
	m_entries(entries)
{
	setWindowTitle(tr("Update MAC addresses"));

	auto infoLabel = new QLabel(tr("MAC addresses reported by the computers you are logged in to. The checked "
								   "entries are saved to the Veyon configuration, which requires administrator "
								   "privileges."), this);
	infoLabel->setWordWrap(true);

	m_table = new QTableWidget(static_cast<int>(entries.size()), ColumnCount, this);
	m_table->setHorizontalHeaderLabels({tr("Computer"), tr("Address"), tr("MAC address in configuration"),
										tr("Detected MAC address"), tr("Status")});
	m_table->verticalHeader()->hide();
	m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
	m_table->setSelectionMode(QAbstractItemView::NoSelection);

	for (int row = 0; row < entries.size(); ++row)
	{
		const auto& entry = entries[row];

		const auto configured = normalizedMacAddress(entry.configuredMacAddress);
		const auto detected = normalizedMacAddress(entry.detectedMacAddress);

		QString status;
		bool canBeSaved = false;
		if (detected.isEmpty())
		{
			status = tr("not detected (not logged in?)");
		}
		else if (configured.isEmpty())
		{
			status = tr("new");
			canBeSaved = true;
		}
		else if (configured != detected)
		{
			status = tr("changed");
			canBeSaved = true;
		}
		else
		{
			status = tr("unchanged");
		}

		auto computerItem = new QTableWidgetItem(entry.displayName);
		if (canBeSaved)
		{
			computerItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
			computerItem->setCheckState(Qt::Checked);
		}
		else
		{
			computerItem->setFlags(Qt::ItemIsEnabled);
		}

		m_table->setItem(row, ColumnComputer, computerItem);
		m_table->setItem(row, ColumnHost, new QTableWidgetItem(entry.hostName));
		m_table->setItem(row, ColumnConfiguredMacAddress, new QTableWidgetItem(entry.configuredMacAddress));
		m_table->setItem(row, ColumnDetectedMacAddress, new QTableWidgetItem(detected));

		auto statusItem = new QTableWidgetItem(status);
		if (canBeSaved)
		{
			auto font = statusItem->font();
			font.setBold(true);
			statusItem->setFont(font);
		}
		m_table->setItem(row, ColumnStatus, statusItem);
	}

	m_table->resizeColumnsToContents();
	m_table->horizontalHeader()->setStretchLastSection(true);
	connect(m_table, &QTableWidget::itemChanged, this, &ClusterSshMacAddressDialog::updateSaveButton);

	m_buttonBox = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
	connect(m_buttonBox, &QDialogButtonBox::accepted, this, &ClusterSshMacAddressDialog::accept);
	connect(m_buttonBox, &QDialogButtonBox::rejected, this, &ClusterSshMacAddressDialog::reject);

	auto layout = new QVBoxLayout(this);
	layout->addWidget(infoLabel);
	layout->addWidget(m_table, 1);
	layout->addWidget(m_buttonBox);

	resize(900, 500);
	updateSaveButton();
}



void ClusterSshMacAddressDialog::accept()
{
	QMap<QUuid, QString> macAddresses;
	for (int row = 0; row < m_entries.size(); ++row)
	{
		const auto item = m_table->item(row, ColumnComputer);
		if (item->flags().testFlag(Qt::ItemIsUserCheckable) && item->checkState() == Qt::Checked)
		{
			macAddresses[m_entries[row].networkObjectUid] = normalizedMacAddress(m_entries[row].detectedMacAddress);
		}
	}

	if (macAddresses.isEmpty() || saveMacAddresses(macAddresses))
	{
		QDialog::accept();
	}
}



QString ClusterSshMacAddressDialog::normalizedMacAddress(const QString& macAddress)
{
	// 34-5A-60-E9-F0-93, 345a.60e9.f093 etc. -> 34:5a:60:e9:f0:93
	static const QRegularExpression nonHexDigits(QStringLiteral("[^0-9a-f]"));
	const auto digits = macAddress.toLower().remove(nonHexDigits);
	if (digits.size() != 12)
	{
		return {};
	}

	QStringList parts;
	for (int i = 0; i < digits.size(); i += 2)
	{
		parts.append(digits.mid(i, 2));
	}
	return parts.join(QLatin1Char(':'));
}



void ClusterSshMacAddressDialog::updateSaveButton()
{
	bool anyChecked = false;
	for (int row = 0; row < m_table->rowCount(); ++row)
	{
		const auto item = m_table->item(row, ColumnComputer);
		if (item && item->flags().testFlag(Qt::ItemIsUserCheckable) && item->checkState() == Qt::Checked)
		{
			anyChecked = true;
			break;
		}
	}

	m_buttonBox->button(QDialogButtonBox::Save)->setEnabled(anyChecked);
}



bool ClusterSshMacAddressDialog::saveMacAddresses(const QMap<QUuid, QString>& macAddresses)
{
	static const auto networkObjectsKey = QStringLiteral("NetworkObjects");
	static const auto builtinDirectoryKey = QStringLiteral("BuiltinDirectory");

	// update the computers in the built-in directory
	auto networkObjects = VeyonCore::config().value(networkObjectsKey, builtinDirectoryKey, QJsonArray{}).toJsonArray();

	int updatedCount = 0;
	for (int i = 0; i < networkObjects.size(); ++i)
	{
		auto object = networkObjects[i].toObject();
		const auto uid = QUuid(object.value(QStringLiteral("Uid")).toString());
		if (macAddresses.contains(uid))
		{
			object[QStringLiteral("MacAddress")] = macAddresses.value(uid);
			networkObjects[i] = object;
			++updatedCount;
		}
	}

	if (updatedCount != macAddresses.size())
	{
		QMessageBox::warning(this, windowTitle(),
							 tr("Some of the computers aren't part of the built-in directory "
								"(Locations & computers), so their MAC addresses can't be saved here."));
		if (updatedCount == 0)
		{
			return false;
		}
	}

	// import the changed setting into the system configuration with veyon-cli, which has
	// to run with administrator privileges
	const QString cli = QCoreApplication::applicationDirPath() + QStringLiteral("/veyon-cli");
	if (QFileInfo(cli).isExecutable() == false)
	{
		QMessageBox::critical(this, windowTitle(),
							  tr("The program %1 required for saving the configuration was not found.").arg(cli));
		return false;
	}

	QJsonObject jsonArrayWrapper;
	jsonArrayWrapper[QStringLiteral("JsonStoreArray")] = networkObjects;
	QJsonObject builtinDirectory;
	builtinDirectory[networkObjectsKey] = jsonArrayWrapper;
	QJsonObject configuration;
	configuration[builtinDirectoryKey] = builtinDirectory;

	QTemporaryFile configurationFile(QDir::tempPath() + QStringLiteral("/veyon-mac-addresses-XXXXXX.json"));
	if (configurationFile.open() == false ||
		configurationFile.write(QJsonDocument(configuration).toJson()) < 0 ||
		configurationFile.flush() == false)
	{
		QMessageBox::critical(this, windowTitle(), tr("The MAC addresses could not be saved."));
		return false;
	}
	configurationFile.close();

	if (VeyonCore::platform().coreFunctions().runProgramAsAdmin(
			cli, {QStringLiteral("config"), QStringLiteral("import"), configurationFile.fileName()}) == false)
	{
		QMessageBox::critical(this, windowTitle(), tr("The MAC addresses could not be saved."));
		return false;
	}

	// also use the new MAC addresses in this Veyon Master instance
	VeyonCore::config().setValue(networkObjectsKey, networkObjects, builtinDirectoryKey);

	QMessageBox::information(this, windowTitle(),
							 tr("%n MAC address(es) saved. Restart Veyon Master if Wake-on-LAN still uses "
								"the old ones.", "", updatedCount));

	return true;
}
