// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QFrame>

class QLabel;
class QTermWidget;

// One tile of the Cluster SSH window: a header with the computer name and an SSH terminal
class ClusterSshTerminal : public QFrame
{
	Q_OBJECT
public:
	ClusterSshTerminal(const QString& displayName, const QString& hostName, const QString& userName,
					   QWidget* parent = nullptr);
	~ClusterSshTerminal() override = default;

	QTermWidget* terminal() const
	{
		return m_terminal;
	}

	void connectToHost();

private:
	void updateHeader();
	void setActive(bool active);

	const QString m_displayName;
	const QString m_hostName;
	const QString m_userName;

	QLabel* m_header{nullptr};
	QTermWidget* m_terminal{nullptr};
	bool m_connected{false};
};
