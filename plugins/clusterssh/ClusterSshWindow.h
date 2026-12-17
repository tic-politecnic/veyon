// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QUuid>
#include <QWidget>

class QCloseEvent;
class QKeyEvent;
class ClusterSshInputBox;
class ClusterSshTerminal;

// Window with one SSH terminal per computer, arranged in a grid. Like cluster-ssh, input
// typed into the field at the top goes to all (checked) terminals, input typed into a
// terminal only goes to that terminal.
class ClusterSshWindow : public QWidget
{
	Q_OBJECT
public:
	struct Host
	{
		QString displayName;
		QString hostName;
		QUuid networkObjectUid;
		QString macAddress;
	};

	ClusterSshWindow(const QList<Host>& hosts, const QString& userName, int port, QWidget* parent = nullptr);
	~ClusterSshWindow() override;

protected:
	void closeEvent(QCloseEvent* event) override;

private:
	// maximum time to wait for the ssh processes to finish when closing the window
	static constexpr int CloseTimeout = 3000;

	bool hasConnectedTerminals() const;
	void closeWhenDisconnected();

	void sendKeyEventToAll(QKeyEvent* event);
	void pasteToAll();
	ClusterSshTerminal* focusedTerminal() const;
	void setAllIncluded(bool included);
	void toggleMaximized(ClusterSshTerminal* terminal);
	void updateMacAddresses();

	const QList<Host> m_hosts;
	ClusterSshInputBox* m_inputBox{nullptr};
	QList<ClusterSshTerminal*> m_terminals;
	ClusterSshTerminal* m_lastFocusedTerminal{nullptr};
	ClusterSshTerminal* m_maximizedTerminal{nullptr};
	bool m_closing{false};
	bool m_readyToClose{false};
};
