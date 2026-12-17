// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QAction>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtMath>

#include "ClusterSshInputBox.h"
#include "ClusterSshTerminal.h"
#include "ClusterSshWindow.h"


ClusterSshWindow::ClusterSshWindow(const QList<Host>& hosts, const QString& userName, QWidget* parent) :
	QWidget(parent)
{
	setAttribute(Qt::WA_DeleteOnClose);
	setWindowTitle(tr("Cluster SSH – %1 computers").arg(hosts.size()));

	// input field for all terminals
	m_inputBox = new ClusterSshInputBox(this);
	connect(m_inputBox, &ClusterSshInputBox::keyPressed, this, &ClusterSshWindow::sendKeyEventToAll);

	auto checkAllButton = new QPushButton(tr("Check all"), this);
	auto uncheckAllButton = new QPushButton(tr("Uncheck all"), this);
	checkAllButton->setFocusPolicy(Qt::NoFocus);
	uncheckAllButton->setFocusPolicy(Qt::NoFocus);
	connect(checkAllButton, &QPushButton::clicked, this, [this]() { setAllIncluded(true); });
	connect(uncheckAllButton, &QPushButton::clicked, this, [this]() { setAllIncluded(false); });

	auto toolBarLayout = new QHBoxLayout;
	toolBarLayout->addWidget(m_inputBox, 1);
	toolBarLayout->addSpacing(12);
	toolBarLayout->addWidget(checkAllButton);
	toolBarLayout->addWidget(uncheckAllButton);

	// terminals: same order as in Veyon Master, as square as possible
	const auto columns = qMax(1, qCeil(qSqrt(hosts.size())));

	auto gridLayout = new QGridLayout;
	gridLayout->setSpacing(4);

	for (int i = 0; i < hosts.size(); ++i)
	{
		auto terminal = new ClusterSshTerminal(hosts[i].displayName, hosts[i].hostName, userName, this);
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
			for (auto terminal : std::as_const(m_terminals))
			{
				if (terminal->isIncluded())
				{
					terminal->pasteClipboard();
				}
			}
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
