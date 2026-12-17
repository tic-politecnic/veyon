// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCheckBox>
#include <QEvent>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <csignal>

#include "ClusterSshTerminal.h"
#include "QTermWidgetWrapper.h"


ClusterSshTerminal::ClusterSshTerminal(const QString& displayName, const QString& hostName, const QString& userName,
									   int port, QWidget* parent) :
	QFrame(parent),
	m_displayName(displayName),
	m_hostName(hostName),
	m_userName(userName),
	m_port(port)
{
	setObjectName(QStringLiteral("ClusterSshTerminal"));

	m_header = new QWidget(this);
	m_header->setObjectName(QStringLiteral("ClusterSshTerminalHeader"));
	// paint the background colour set via style sheet for alerts
	m_header->setAttribute(Qt::WA_StyledBackground);
	m_header->installEventFilter(this);
	m_header->setToolTip(tr("Double-click to enlarge or shrink this terminal"));

	m_includeCheckBox = new QCheckBox(m_header);
	m_includeCheckBox->setChecked(true);
	m_includeCheckBox->setFocusPolicy(Qt::NoFocus);
	m_includeCheckBox->setToolTip(tr("Send the input typed into the field at the top to this terminal too"));
	connect(m_includeCheckBox, &QCheckBox::toggled, this, &ClusterSshTerminal::updateFrame);

	m_stateLabel = new QLabel(m_header);

	// reconnecting after the connection has been closed or the host key has changed
	m_actionButton = new QPushButton(m_header);
	m_actionButton->setFocusPolicy(Qt::NoFocus);
	m_actionButton->hide();
	connect(m_actionButton, &QPushButton::clicked, this, &ClusterSshTerminal::handleActionButton);

	m_maximizeButton = new QToolButton(m_header);
	m_maximizeButton->setAutoRaise(true);
	m_maximizeButton->setFocusPolicy(Qt::NoFocus);
	connect(m_maximizeButton, &QToolButton::clicked, this, [this]() { Q_EMIT maximizeToggled(this); });

	auto headerLayout = new QHBoxLayout(m_header);
	headerLayout->setContentsMargins(6, 0, 2, 0);
	headerLayout->addWidget(m_includeCheckBox);
	headerLayout->addWidget(m_stateLabel, 1);
	headerLayout->addWidget(m_actionButton);
	headerLayout->addWidget(m_maximizeButton);

	auto layout = new QVBoxLayout(this);
	layout->setContentsMargins(2, 2, 2, 2);
	layout->setSpacing(0);
	layout->addWidget(m_header);

	createTerminal();

	setMaximized(false);
	updateHeader();
	updateFrame();
}



void ClusterSshTerminal::createTerminal()
{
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

	static_cast<QVBoxLayout*>(layout())->addWidget(m_terminal, 1);

	connect(m_terminal, &QTermWidget::termGetFocus, this, [this]() {
		m_hasFocus = true;
		updateFrame();
		Q_EMIT focusReceived(this);
	});
	connect(m_terminal, &QTermWidget::termLostFocus, this, [this]() {
		m_hasFocus = false;
		updateFrame();
	});
	connect(m_terminal, &QTermWidget::sessionAttributeReceived, this, &ClusterSshTerminal::handleSessionAttribute);
	connect(m_terminal, &QTermWidget::receivedData, this, &ClusterSshTerminal::handleReceivedData);
	connect(m_terminal, &QTermWidget::shellProcessFinished, this, [this]() {
		m_connected = false;
		updateHeader();
		Q_EMIT connectionClosed();
	});
}



void ClusterSshTerminal::connectToHost()
{
	m_terminal->setShellProgram(QStringLiteral("/usr/bin/ssh"));
	m_terminal->setArgs({
		// a terminal is required as a remote command is passed
		QStringLiteral("-t"),
		QStringLiteral("-o"), QStringLiteral("ServerAliveInterval=30"),
		// accept the keys of computers never connected to before without asking, but
		// never a key which has changed (see handleReceivedData())
		QStringLiteral("-o"), QStringLiteral("StrictHostKeyChecking=accept-new"),
		QStringLiteral("-p"), QString::number(m_port),
		QStringLiteral("-l"), m_userName,
		m_hostName,
		remoteShellCommand()
	});
	m_terminal->startShellProgram();

	m_connected = true;
	updateHeader();
}



void ClusterSshTerminal::reconnect()
{
	if (m_connected)
	{
		return;
	}

	// the shell of a QTermWidget can't be restarted, so replace the whole widget
	// (its process has finished already, so destroying it doesn't block)
	const auto hadFocus = m_hasFocus;
	m_terminal->disconnect(this);
	layout()->removeWidget(m_terminal);
	m_terminal->deleteLater();
	m_hasFocus = false;

	m_lastExitStatus = 0;
	m_hostKeyChanged = false;
	m_outputTail.clear();

	createTerminal();
	connectToHost();
	updateFrame();

	if (hadFocus || m_maximized)
	{
		m_terminal->setFocus();
	}
}



void ClusterSshTerminal::terminateConnection()
{
	const auto pid = m_terminal->getShellPID();
	if (m_connected && pid > 0)
	{
		::kill(static_cast<pid_t>(pid), SIGTERM);
	}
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



QString ClusterSshTerminal::remoteShellCommand()
{
	// Start an interactive bash on the remote computer which reports the exit status of each
	// command via an (invisible) OSC sequence. Once after logging in, it also reports the MAC
	// address of the network interface which has the IP address the SSH connection has been
	// established to (third field of $SSH_CONNECTION). The additional settings are appended
	// to the user's ~/.bashrc on the fly, so nothing gets stored on the remote computer.
	// Note: the code must not contain single quotes.
	const auto shellIntegration = QStringLiteral(
		"__veyon_exit_status() { printf \"\\033]%1;%s\\007\" \"$?\"; }; "
		"PROMPT_COMMAND=\"__veyon_exit_status${PROMPT_COMMAND:+;$PROMPT_COMMAND}\"; "
		"__veyon_mac_address() { local c=($SSH_CONNECTION); local n; "
		"for n in /sys/class/net/*; do "
		"if ip -o addr show dev \"${n##*/}\" 2>/dev/null | grep -qF \" ${c[2]}/\"; then "
		"printf \"\\033]%2;%s\\007\" \"$(cat \"$n/address\")\"; return; fi; "
		"done; }; "
		"__veyon_mac_address").arg(ExitStatusAttribute).arg(MacAddressAttribute);

	return QStringLiteral("exec bash --rcfile <(cat ~/.bashrc 2>/dev/null; echo '%1')").arg(shellIntegration);
}



void ClusterSshTerminal::handleSessionAttribute(int attribute, const QString& value)
{
	if (attribute == MacAddressAttribute)
	{
		m_detectedMacAddress = value.trimmed().toLower();
		return;
	}

	if (attribute != ExitStatusAttribute)
	{
		return;
	}

	bool ok = false;
	const auto exitStatus = value.trimmed().toInt(&ok);
	if (ok && exitStatus != m_lastExitStatus)
	{
		m_lastExitStatus = exitStatus;
		updateHeader();
		updateFrame();
	}
}



void ClusterSshTerminal::handleReceivedData(const QString& text)
{
	if (m_hostKeyChanged)
	{
		return;
	}

	// include the end of the previous output as the message may be split into several chunks
	const QString output = m_outputTail + text;
	m_outputTail = output.right(256);

	if (output.contains(QLatin1String("REMOTE HOST IDENTIFICATION HAS CHANGED")) ||
		output.contains(QLatin1String("has changed and you have requested strict checking")))
	{
		m_hostKeyChanged = true;
		m_outputTail.clear();
		updateHeader();
		updateFrame();
	}
}



void ClusterSshTerminal::handleActionButton()
{
	if (m_hostKeyChanged)
	{
		removeKnownHostKey();
	}

	reconnect();
}



void ClusterSshTerminal::removeKnownHostKey()
{
	// same notation as used by ssh in ~/.ssh/known_hosts
	const auto knownHost = m_port == StandardSshPort ? m_hostName
													 : QStringLiteral("[%1]:%2").arg(m_hostName).arg(m_port);

	QProcess::execute(QStringLiteral("/usr/bin/ssh-keygen"), {QStringLiteral("-R"), knownHost});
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
	if (m_hostKeyChanged)
	{
		text += QStringLiteral(" &nbsp; <b>%1</b>").arg(tr("the computer's SSH key has changed"));
	}
	else if (m_connected == false)
	{
		text += QStringLiteral(" &nbsp; <i>(%1)</i>").arg(tr("disconnected"));
	}
	else if (m_lastExitStatus != 0)
	{
		text += QStringLiteral(" &nbsp; <b>%1</b>").arg(tr("Error %1").arg(m_lastExitStatus));
	}
	m_stateLabel->setText(text);

	if (m_hostKeyChanged)
	{
		m_actionButton->setText(tr("Accept the new key and reconnect"));
		m_actionButton->setToolTip(tr("This computer identifies itself with a different key than before "
									  "(e.g. because it has been replaced). Only accept the new key if "
									  "you know why it has changed."));
		m_actionButton->show();
	}
	else if (m_connected == false)
	{
		m_actionButton->setText(tr("Reconnect"));
		m_actionButton->setToolTip({});
		m_actionButton->show();
	}
	else
	{
		m_actionButton->hide();
	}
}



void ClusterSshTerminal::updateFrame()
{
	// host key changed: orange; last command failed: red; focused terminal: highlight
	// colour; excluded from the common input: dashed frame
	QString alertColor;
	if (m_hostKeyChanged)
	{
		alertColor = QStringLiteral("#e07b00");
	}
	else if (m_lastExitStatus != 0)
	{
		alertColor = QStringLiteral("#d0342c");
	}

	const auto alert = alertColor.isEmpty() == false;
	const auto color = alert ? alertColor
							 : (m_hasFocus ? QStringLiteral("palette(highlight)") : QStringLiteral("palette(mid)"));
	const auto style = isIncluded() ? QStringLiteral("solid") : QStringLiteral("dashed");

	setStyleSheet(QStringLiteral("#ClusterSshTerminal { border: %1px %2 %3; }")
					  .arg(alert ? 3 : 2).arg(style, color));
	m_header->setStyleSheet(alert ? QStringLiteral("#%1 { background-color: %2; } QLabel, QCheckBox { color: white; }")
										.arg(m_header->objectName(), alertColor)
								  : QString());
}
