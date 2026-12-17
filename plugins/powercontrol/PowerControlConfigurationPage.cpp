// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QHBoxLayout>
#include <QHeaderView>
#include <QHostAddress>
#include <QIcon>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "PowerControlConfiguration.h"
#include "PowerControlConfigurationPage.h"


PowerControlConfigurationPage::PowerControlConfigurationPage(PowerControlConfiguration& configuration, QWidget* parent) :
	ConfigurationPage(parent),
	m_configuration(configuration)
{
	setWindowTitle(tr("Wake-on-LAN"));
	setWindowIcon(QIcon(QStringLiteral(":/powercontrol/preferences-system-power-management.png")));

	auto infoLabel = new QLabel(tr("Wake-on-LAN packets are normally only broadcast into the networks this computer "
								   "is connected to. To power on computers in other networks, enter the network "
								   "of the computers and a relay address in that network. Veyon Master additionally "
								   "sends the packets to the relay address, which the router has to forward into the "
								   "network as Ethernet broadcast (e.g. static ARP entry with the MAC address "
								   "FF:FF:FF:FF:FF:FF)."), this);
	infoLabel->setWordWrap(true);

	m_table = new QTableWidget(0, ColumnCount, this);
	m_table->setHorizontalHeaderLabels({tr("Network (e.g. 10.100.64.0/20)"), tr("Relay address (e.g. 10.100.79.254)")});
	m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
	m_table->verticalHeader()->hide();
	m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_table->setSelectionMode(QAbstractItemView::SingleSelection);
	connect(m_table, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* item) {
		if (m_loading == false)
		{
			// changing the colours emits itemChanged() again
			m_loading = true;
			updateRowValidity(item->row());
			m_loading = false;
			saveRelays();
		}
	});

	auto addButton = new QPushButton(tr("Add"), this);
	auto removeButton = new QPushButton(tr("Remove"), this);
	connect(addButton, &QPushButton::clicked, this, &PowerControlConfigurationPage::addRelay);
	connect(removeButton, &QPushButton::clicked, this, &PowerControlConfigurationPage::removeRelay);

	auto buttonLayout = new QHBoxLayout;
	buttonLayout->addWidget(addButton);
	buttonLayout->addWidget(removeButton);
	buttonLayout->addStretch(1);

	auto layout = new QVBoxLayout(this);
	layout->addWidget(infoLabel);
	layout->addWidget(m_table, 1);
	layout->addLayout(buttonLayout);
}



void PowerControlConfigurationPage::resetWidgets()
{
	m_loading = true;

	const auto relays = m_configuration.wakeOnLanRelays();
	m_table->setRowCount(0);
	for (const auto& relay : relays)
	{
		const auto relayObject = relay.toObject();
		const auto row = m_table->rowCount();
		m_table->insertRow(row);
		m_table->setItem(row, ColumnNetwork, new QTableWidgetItem(relayObject.value(QStringLiteral("Network")).toString()));
		m_table->setItem(row, ColumnRelayAddress, new QTableWidgetItem(relayObject.value(QStringLiteral("RelayAddress")).toString()));
		updateRowValidity(row);
	}

	m_loading = false;
}



void PowerControlConfigurationPage::connectWidgetsToProperties()
{
	// changes are written to the configuration directly (see saveRelays())
}



void PowerControlConfigurationPage::applyConfiguration()
{
}



void PowerControlConfigurationPage::addRelay()
{
	m_loading = true;
	const auto row = m_table->rowCount();
	m_table->insertRow(row);
	m_table->setItem(row, ColumnNetwork, new QTableWidgetItem);
	m_table->setItem(row, ColumnRelayAddress, new QTableWidgetItem);
	m_loading = false;

	m_table->setCurrentCell(row, ColumnNetwork);
	m_table->editItem(m_table->item(row, ColumnNetwork));
}



void PowerControlConfigurationPage::removeRelay()
{
	const auto row = m_table->currentRow();
	if (row >= 0)
	{
		m_table->removeRow(row);
		saveRelays();
	}
}



void PowerControlConfigurationPage::saveRelays()
{
	// only complete and valid entries are stored
	QJsonArray relays;
	for (int row = 0; row < m_table->rowCount(); ++row)
	{
		if (isRowValid(row))
		{
			QJsonObject relay;
			relay[QStringLiteral("Network")] = m_table->item(row, ColumnNetwork)->text().trimmed();
			relay[QStringLiteral("RelayAddress")] = m_table->item(row, ColumnRelayAddress)->text().trimmed();
			relays.append(relay);
		}
	}

	if (relays != m_configuration.wakeOnLanRelays())
	{
		m_configuration.setWakeOnLanRelays(relays);
	}
}



void PowerControlConfigurationPage::updateRowValidity(int row)
{
	const auto valid = isRowValid(row);
	for (int column = 0; column < ColumnCount; ++column)
	{
		auto item = m_table->item(row, column);
		if (item)
		{
			item->setForeground(valid ? palette().text() : QBrush(Qt::red));
			item->setToolTip(valid ? QString() : tr("Invalid or incomplete entry - it won't be saved"));
		}
	}
}



bool PowerControlConfigurationPage::isRowValid(int row) const
{
	const auto networkItem = m_table->item(row, ColumnNetwork);
	const auto relayItem = m_table->item(row, ColumnRelayAddress);
	if (networkItem == nullptr || relayItem == nullptr)
	{
		return false;
	}

	const auto network = QHostAddress::parseSubnet(networkItem->text().trimmed());
	const QHostAddress relayAddress(relayItem->text().trimmed());

	return network.first.isNull() == false && network.second >= 0 &&
		   relayAddress.isNull() == false && relayAddress.isInSubnet(network);
}
