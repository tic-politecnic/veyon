// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QFrame>

class QCheckBox;
class QKeyEvent;
class QLabel;
class QPushButton;
class QTermWidget;
class QToolButton;

// One tile of the Cluster SSH window: a header with the computer name, a checkbox for
// including the terminal in the common input, a maximize button and an SSH terminal
class ClusterSshTerminal : public QFrame
{
	Q_OBJECT
public:
	ClusterSshTerminal(const QString& displayName, const QString& hostName, const QString& userName,
					   int port, QWidget* parent = nullptr);
	~ClusterSshTerminal() override = default;

	QTermWidget* terminal() const
	{
		return m_terminal;
	}

	void connectToHost();
	void reconnect();
	void terminateConnection();

	bool isConnected() const
	{
		return m_connected;
	}

	const QString& displayName() const
	{
		return m_displayName;
	}

	const QString& hostName() const
	{
		return m_hostName;
	}

	// MAC address of the network interface the SSH connection has been established through,
	// as reported by the remote computer (empty if not logged in yet)
	const QString& detectedMacAddress() const
	{
		return m_detectedMacAddress;
	}

	bool isIncluded() const;
	void setIncluded(bool included);

	bool hasTerminalFocus() const
	{
		return m_hasFocus;
	}

	void setMaximized(bool maximized);

	void sendKeyEvent(QKeyEvent* event);
	void pasteClipboard();
	void copyClipboard();

Q_SIGNALS:
	void focusReceived(ClusterSshTerminal* terminal);
	void maximizeToggled(ClusterSshTerminal* terminal);
	void connectionClosed();

protected:
	bool eventFilter(QObject* object, QEvent* event) override;

private:
	// OSC attribute used by the remote shell to report the exit status of each command
	static constexpr int ExitStatusAttribute = 6731;
	// OSC attribute used by the remote shell to report the MAC address once after logging in
	static constexpr int MacAddressAttribute = 6732;

	static constexpr int StandardSshPort = 22;

	static QString remoteShellCommand();

	void createTerminal();
	void handleSessionAttribute(int attribute, const QString& value);
	void handleReceivedData(const QString& text);
	void handleActionButton();
	void removeKnownHostKey();
	void updateHeader();
	void updateFrame();

	const QString m_displayName;
	const QString m_hostName;
	const QString m_userName;
	const int m_port;

	QWidget* m_header{nullptr};
	QCheckBox* m_includeCheckBox{nullptr};
	QLabel* m_stateLabel{nullptr};
	QToolButton* m_maximizeButton{nullptr};
	QPushButton* m_actionButton{nullptr};
	QTermWidget* m_terminal{nullptr};
	QString m_outputTail;
	QString m_detectedMacAddress;
	bool m_connected{false};
	bool m_hostKeyChanged{false};
	bool m_hasFocus{false};
	bool m_maximized{false};
	int m_lastExitStatus{0};
};
