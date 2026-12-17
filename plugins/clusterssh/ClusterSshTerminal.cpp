// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QFontDatabase>
#include <QLabel>
#include <QVBoxLayout>

#include "QTermWidgetWrapper.h"

#include "ClusterSshTerminal.h"


ClusterSshTerminal::ClusterSshTerminal(const QString& displayName, const QString& hostName, const QString& userName,
									   QWidget* parent) :
	QFrame(parent),
	m_displayName(displayName),
	m_hostName(hostName),
	m_userName(userName)
{
	setFrameShape(QFrame::Box);
	setLineWidth(2);
	setActive(false);

	m_header = new QLabel(this);
	m_header->setContentsMargins(6, 2, 6, 2);

	// 0 = don't start the shell program yet, it has to be configured first
	m_terminal = new QTermWidget(0, this);

#ifdef Q_OS_MACOS
	QFont font(QStringLiteral("Menlo"));
#else
	QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
#endif
	font.setStyleHint(QFont::Monospace);
	font.setFixedPitch(true);
	font.setPointSize(11);
	m_terminal->setTerminalFont(font);
	m_terminal->setColorScheme(QStringLiteral("Linux"));
	m_terminal->setKeyboardCursorShape(QTermWidget::KeyboardCursorShape::IBeamCursor);
	m_terminal->setBidiEnabled(false);
	m_terminal->setScrollBarPosition(QTermWidget::ScrollBarRight);
	m_terminal->setHistorySize(5000);
	m_terminal->setAutoClose(false);

	auto layout = new QVBoxLayout(this);
	layout->setContentsMargins(2, 2, 2, 2);
	layout->setSpacing(0);
	layout->addWidget(m_header);
	layout->addWidget(m_terminal, 1);

	connect(m_terminal, &QTermWidget::termGetFocus, this, [this]() { setActive(true); });
	connect(m_terminal, &QTermWidget::termLostFocus, this, [this]() { setActive(false); });
	connect(m_terminal, &QTermWidget::finished, this, [this]() {
		m_connected = false;
		updateHeader();
	});

	updateHeader();
}



void ClusterSshTerminal::connectToHost()
{
	m_terminal->setShellProgram(QStringLiteral("/usr/bin/ssh"));
	m_terminal->setArgs({
		QStringLiteral("-o"), QStringLiteral("ServerAliveInterval=30"),
		QStringLiteral("-l"), m_userName,
		m_hostName
	});
	m_terminal->startShellProgram();

	m_connected = true;
	updateHeader();
}



void ClusterSshTerminal::updateHeader()
{
	auto text = QStringLiteral("<b>%1</b> &nbsp; %2").arg(m_displayName.toHtmlEscaped(), m_hostName.toHtmlEscaped());
	if (m_connected == false)
	{
		text += QStringLiteral(" &nbsp; <i>(%1)</i>").arg(tr("disconnected"));
	}
	m_header->setText(text);
}



void ClusterSshTerminal::setActive(bool active)
{
	// highlight the terminal which currently receives the keyboard input
	setStyleSheet(active ? QStringLiteral("ClusterSshTerminal { border: 2px solid palette(highlight); }")
						 : QStringLiteral("ClusterSshTerminal { border: 2px solid palette(mid); }"));
}
