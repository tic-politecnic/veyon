// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "ConfigurationPage.h"

class QTableWidget;
class PowerControlConfiguration;

// Configuration of the Wake-on-LAN relay addresses (network -> relay address)
class PowerControlConfigurationPage : public ConfigurationPage
{
	Q_OBJECT
public:
	explicit PowerControlConfigurationPage(PowerControlConfiguration& configuration, QWidget* parent = nullptr);
	~PowerControlConfigurationPage() override = default;

	void resetWidgets() override;
	void connectWidgetsToProperties() override;
	void applyConfiguration() override;

private:
	enum Column {
		ColumnNetwork,
		ColumnRelayAddress,
		ColumnCount
	};

	void addRelay();
	void removeRelay();
	void saveRelays();
	void updateRowValidity(int row);
	bool isRowValid(int row) const;

	PowerControlConfiguration& m_configuration;
	QTableWidget* m_table{nullptr};
	bool m_loading{false};
};
