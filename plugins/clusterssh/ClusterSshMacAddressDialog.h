// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QUuid>

class QDialogButtonBox;
class QTableWidget;

// Shows the MAC addresses reported by the computers next to the ones in the configuration
// and saves the selected ones to the built-in directory ("Locations & computers")
class ClusterSshMacAddressDialog : public QDialog
{
	Q_OBJECT
public:
	struct Entry
	{
		QUuid networkObjectUid;
		QString displayName;
		QString hostName;
		QString configuredMacAddress;
		QString detectedMacAddress;
	};

	explicit ClusterSshMacAddressDialog(const QList<Entry>& entries, QWidget* parent = nullptr);
	~ClusterSshMacAddressDialog() override = default;

	void accept() override;

private:
	enum Column {
		ColumnComputer,
		ColumnHost,
		ColumnConfiguredMacAddress,
		ColumnDetectedMacAddress,
		ColumnStatus,
		ColumnCount
	};

	static QString normalizedMacAddress(const QString& macAddress);

	void updateSaveButton();
	bool saveMacAddresses(const QMap<QUuid, QString>& macAddresses);

	const QList<Entry> m_entries;
	QTableWidget* m_table{nullptr};
	QDialogButtonBox* m_buttonBox{nullptr};
};
