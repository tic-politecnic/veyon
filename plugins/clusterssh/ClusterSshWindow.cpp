// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QAction>
#include <QCloseEvent>
#include <QDebug>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QtMath>

#include "ClusterSshInputBox.h"
#include "ClusterSshMacAddressDialog.h"
#include "ClusterSshTerminal.h"
#include "ClusterSshWindow.h"


ClusterSshWindow::ClusterSshWindow(const QList<Host>& hosts, const QString& userName, int port, QWidget* parent) :
	QWidget(parent),
	m_hosts(hosts)
{
	setAttribute(Qt::WA_DeleteOnClose);
	setWindowTitle(tr("Cluster SSH – %n computer(s)", "", static_cast<int>(hosts.size())));

	// input field for all terminals
	m_inputBox = new ClusterSshInputBox(this);
	connect(m_inputBox, &ClusterSshInputBox::keyPressed, this, &ClusterSshWindow::sendKeyEventToAll);
	connect(m_inputBox, &ClusterSshInputBox::pasteRequested, this, &ClusterSshWindow::pasteToAll);

	auto checkAllButton = new QPushButton(tr("Check all"), this);
	auto uncheckAllButton = new QPushButton(tr("Uncheck all"), this);
	checkAllButton->setFocusPolicy(Qt::NoFocus);
	uncheckAllButton->setFocusPolicy(Qt::NoFocus);
	connect(checkAllButton, &QPushButton::clicked, this, [this]() { setAllIncluded(true); });
	connect(uncheckAllButton, &QPushButton::clicked, this, [this]() { setAllIncluded(false); });

	auto macAddressesButton = new QPushButton(tr("Update MAC addresses…"), this);
	macAddressesButton->setFocusPolicy(Qt::NoFocus);
	macAddressesButton->setToolTip(tr("Compare the MAC addresses reported by the computers with the ones in the "
									  "configuration and save new or changed ones"));
	connect(macAddressesButton, &QPushButton::clicked, this, &ClusterSshWindow::updateMacAddresses);

	auto toolBarLayout = new QHBoxLayout;
	toolBarLayout->addWidget(m_inputBox, 1);
	toolBarLayout->addSpacing(12);
	toolBarLayout->addWidget(checkAllButton);
	toolBarLayout->addWidget(uncheckAllButton);
	toolBarLayout->addSpacing(12);
	toolBarLayout->addWidget(macAddressesButton);

	// terminals: same order as in Veyon Master, as square as possible
	const auto columns = qMax(1, qCeil(qSqrt(hosts.size())));

	auto gridLayout = new QGridLayout;
	gridLayout->setSpacing(4);

	for (int i = 0; i < hosts.size(); ++i)
	{
		auto terminal = new ClusterSshTerminal(hosts[i].displayName, hosts[i].hostName, userName, port, this);
		gridLayout->addWidget(terminal, i / columns, i % columns);
		m_terminals.append(terminal);

		connect(terminal, &ClusterSshTerminal::focusReceived, this, [this](ClusterSshTerminal* t) {
			m_lastFocusedTerminal = t;
		});
		connect(terminal, &ClusterSshTerminal::maximizeToggled, this, &ClusterSshWindow::toggleMaximized);
	}

	auto mainLayout = new QVBoxLayout(this);
	mainLayout->setContentsMargins(4, 4, 4, 4);
	mainLayout->addLayout(toolBarLayout);
	mainLayout->addLayout(gridLayout, 1);

	// copy & paste (Cmd+C / Cmd+V on macOS, Ctrl+Shift+C / Ctrl+Shift+V elsewhere so that
	// Ctrl+C keeps interrupting the running program)
#ifdef Q_OS_MACOS
	const QKeySequence copySequence(QKeySequence::Copy);
	const QKeySequence pasteSequence(QKeySequence::Paste);
#else
	const QKeySequence copySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C);
	const QKeySequence pasteSequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V);
#endif
	auto copyAction = new QAction(this);
	copyAction->setShortcut(copySequence);
	connect(copyAction, &QAction::triggered, this, [this]() {
		if (auto terminal = focusedTerminal())
		{
			terminal->copyClipboard();
		}
	});
	addAction(copyAction);

	auto pasteAction = new QAction(this);
	pasteAction->setShortcut(pasteSequence);
	connect(pasteAction, &QAction::triggered, this, [this]() {
		if (m_inputBox->hasFocus())
		{
			pasteToAll();
		}
		else if (auto terminal = focusedTerminal())
		{
			terminal->pasteClipboard();
		}
	});
	addAction(pasteAction);

	resize(1200, 800);

	for (auto terminal : std::as_const(m_terminals))
	{
		terminal->connectToHost();
	}

	m_inputBox->setFocus();
}



ClusterSshWindow::~ClusterSshWindow()
{
	// fallback if the window gets destroyed without being closed first (e.g. when quitting
	// Veyon Master) - see closeEvent()
	for (auto terminal : std::as_const(m_terminals))
	{
		terminal->terminateConnection();
	}
}



void ClusterSshWindow::closeEvent(QCloseEvent* event)
{
	// When a terminal gets destroyed while its ssh process is still running, qtermwidget
	// sends SIGHUP and blocks up to 1-2 s per terminal, one terminal after the other.
	// Therefore hide the window, terminate all ssh processes at once and only close the
	// window for real once all of them have finished (or after a timeout).
	if (m_readyToClose || hasConnectedTerminals() == false)
	{
		event->accept();
		return;
	}

	event->ignore();

	if (m_closing)
	{
		return;
	}

	m_closing = true;
	hide();

	for (auto terminal : std::as_const(m_terminals))
	{
		connect(terminal, &ClusterSshTerminal::connectionClosed, this, &ClusterSshWindow::closeWhenDisconnected);
		terminal->terminateConnection();
	}

	QTimer::singleShot(CloseTimeout, this, [this]() {
		qWarning() << "ClusterSshWindow: not all ssh processes finished in time";
		m_readyToClose = true;
		close();
	});
}



bool ClusterSshWindow::hasConnectedTerminals() const
{
	for (auto terminal : std::as_const(m_terminals))
	{
		if (terminal->isConnected())
		{
			return true;
		}
	}

	return false;
}



void ClusterSshWindow::closeWhenDisconnected()
{
	if (hasConnectedTerminals() == false)
	{
		m_readyToClose = true;
		close();
	}
}



void ClusterSshWindow::sendKeyEventToAll(QKeyEvent* event)
{
	for (auto terminal : std::as_const(m_terminals))
	{
		if (terminal->isIncluded())
		{
			terminal->sendKeyEvent(event);
		}
	}
}



void ClusterSshWindow::pasteToAll()
{
	for (auto terminal : std::as_const(m_terminals))
	{
		if (terminal->isIncluded())
		{
			terminal->pasteClipboard();
		}
	}
}



ClusterSshTerminal* ClusterSshWindow::focusedTerminal() const
{
	for (auto terminal : std::as_const(m_terminals))
	{
		if (terminal->hasTerminalFocus())
		{
			return terminal;
		}
	}

	return m_lastFocusedTerminal;
}



void ClusterSshWindow::setAllIncluded(bool included)
{
	for (auto terminal : std::as_const(m_terminals))
	{
		terminal->setIncluded(included);
	}
}



void ClusterSshWindow::updateMacAddresses()
{
	// terminals have been created in the same order as the hosts
	QList<ClusterSshMacAddressDialog::Entry> entries;
	entries.reserve(m_hosts.size());
	for (int i = 0; i < m_hosts.size() && i < m_terminals.size(); ++i)
	{
		const auto& host = m_hosts[i];
		entries.append({host.networkObjectUid, host.displayName, host.hostName, host.macAddress,
						m_terminals[i]->detectedMacAddress()});
	}

	ClusterSshMacAddressDialog dialog(entries, this);
	dialog.exec();
}



void ClusterSshWindow::toggleMaximized(ClusterSshTerminal* terminal)
{
	const auto maximize = m_maximizedTerminal != terminal;
	m_maximizedTerminal = maximize ? terminal : nullptr;

	for (auto t : std::as_const(m_terminals))
	{
		t->setVisible(maximize == false || t == terminal);
		t->setMaximized(maximize && t == terminal);
	}

	terminal->terminal()->setFocus();
}
