// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QGridLayout>
#include <QtMath>

#include "ClusterSshTerminal.h"
#include "ClusterSshWindow.h"


ClusterSshWindow::ClusterSshWindow(const QList<Host>& hosts, const QString& userName, QWidget* parent) :
	QWidget(parent)
{
	setAttribute(Qt::WA_DeleteOnClose);
	setWindowTitle(tr("Cluster SSH – %1 computers").arg(hosts.size()));

	// same order as in Veyon Master, as square as possible
	const auto columns = qMax(1, qCeil(qSqrt(hosts.size())));

	auto layout = new QGridLayout(this);
	layout->setContentsMargins(4, 4, 4, 4);
	layout->setSpacing(4);

	for (int i = 0; i < hosts.size(); ++i)
	{
		auto terminal = new ClusterSshTerminal(hosts[i].displayName, hosts[i].hostName, userName, this);
		layout->addWidget(terminal, i / columns, i % columns);
		m_terminals.append(terminal);
	}

	resize(1200, 800);

	for (auto terminal : std::as_const(m_terminals))
	{
		terminal->connectToHost();
	}
}
