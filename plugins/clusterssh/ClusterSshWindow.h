// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QWidget>

class ClusterSshTerminal;

// Window with one SSH terminal per computer, arranged in a grid
class ClusterSshWindow : public QWidget
{
	Q_OBJECT
public:
	struct Host
	{
		QString displayName;
		QString hostName;
	};

	ClusterSshWindow(const QList<Host>& hosts, const QString& userName, QWidget* parent = nullptr);
	~ClusterSshWindow() override = default;

private:
	QList<ClusterSshTerminal*> m_terminals;
};
