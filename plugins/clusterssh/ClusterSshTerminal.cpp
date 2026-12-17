// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCheckBox>
#include <QEvent>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

#include "ClusterSshTerminal.h"
#include "QTermWidgetWrapper.h"


ClusterSshTerminal::ClusterSshTerminal(const QString& displayName, const QString& hostName, const QString& userName,
									   QWidget* parent) :
	QFrame(parent),
	m_displayName(displayName),
	m_hostName(hostName),
	m_userName(userName)
{
	setObjectName(QStringLiteral("ClusterSshTerminal"));

	m_header = new QWidget(this);
	m_header->installEventFilter(this);
	m_header->setToolTip(tr("Double-click to enlarge or shrink this terminal"));

	m_includeCheckBox = new QCheckBox(m_header);
	m_includeCheckBox->setChecked(true);
	m_includeCheckBox->setFocusPolicy(Qt::NoFocus);
	m_includeCheckBox->setToolTip(tr("Send the input typed into the field at the top to this terminal too"));
	connect(m_includeCheckBox, &QCheckBox::toggled, this, &ClusterSshTerminal::updateFrame);

	m_stateLabel = new QLabel(m_header);

	m_maximizeButton = new QToolButton(m_header);
	m_maximizeButton->setAutoRaise(true);
	m_maximizeButton->setFocusPolicy(Qt::NoFocus);
	connect(m_maximizeButton, &QToolButton::clicked, this, [this]() { Q_EMIT maximizeToggled(this); });

	auto headerLayout = new QHBoxLayout(m_header);
	headerLayout->setContentsMargins(6, 0, 2, 0);
	headerLayout->addWidget(m_includeCheckBox);
	headerLayout->addWidget(m_stateLabel, 1);
	headerLayout->addWidget(m_maximizeButton);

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
	// pasting into all terminals at once must not open a confirmation dialog per terminal
	m_terminal->setConfirmMultilinePaste(false);

	auto layout = new QVBoxLayout(this);
	layout->setContentsMargins(2, 2, 2, 2);
	layout->setSpacing(0);
	layout->addWidget(m_header);
	layout->addWidget(m_terminal, 1);

	connect(m_terminal, &QTermWidget::termGetFocus, this, [this]() {
		m_hasFocus = true;
		updateFrame();
		Q_EMIT focusReceived(this);
	});
	connect(m_terminal, &QTermWidget::termLostFocus, this, [this]() {
		m_hasFocus = false;
		updateFrame();
	});
	connect(m_terminal, &QTermWidget::finished, this, [this]() {
		m_connected = false;
		updateHeader();
	});

	setMaximized(false);
	updateHeader();
	updateFrame();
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



bool ClusterSshTerminal::isIncluded() const
{
	return m_includeCheckBox->isChecked();
}



void ClusterSshTerminal::setIncluded(bool included)
{
	m_includeCheckBox->setChecked(included);
}



void ClusterSshTerminal::setMaximized(bool maximized)
{
	m_maximized = maximized;
	m_maximizeButton->setText(maximized ? QStringLiteral("⤡") : QStringLiteral("⤢"));
	m_maximizeButton->setToolTip(maximized ? tr("Show all terminals") : tr("Enlarge this terminal"));
}



void ClusterSshTerminal::sendKeyEvent(QKeyEvent* event)
{
	m_terminal->sendKeyEvent(event);
}



void ClusterSshTerminal::pasteClipboard()
{
	m_terminal->pasteClipboard();
}



void ClusterSshTerminal::copyClipboard()
{
	m_terminal->copyClipboard();
}



bool ClusterSshTerminal::eventFilter(QObject* object, QEvent* event)
{
	if (object == m_header && event->type() == QEvent::MouseButtonDblClick)
	{
		Q_EMIT maximizeToggled(this);
		return true;
	}

	return QFrame::eventFilter(object, event);
}



void ClusterSshTerminal::updateHeader()
{
	m_includeCheckBox->setText(m_displayName);

	auto text = m_hostName.toHtmlEscaped();
	if (m_connected == false)
	{
		text += QStringLiteral(" &nbsp; <i>(%1)</i>").arg(tr("disconnected"));
	}
	m_stateLabel->setText(text);
}



void ClusterSshTerminal::updateFrame()
{
	// focused terminal: highlight colour; excluded from the common input: dashed frame
	const auto color = m_hasFocus ? QStringLiteral("palette(highlight)") : QStringLiteral("palette(mid)");
	const auto style = isIncluded() ? QStringLiteral("solid") : QStringLiteral("dashed");

	setStyleSheet(QStringLiteral("#ClusterSshTerminal { border: 2px %1 %2; }").arg(style, color));
}
