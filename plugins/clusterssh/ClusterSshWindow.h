// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QWidget>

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
	};

	ClusterSshWindow(const QList<Host>& hosts, const QString& userName, QWidget* parent = nullptr);
	~ClusterSshWindow() override = default;

private:
	void sendKeyEventToAll(QKeyEvent* event);
	ClusterSshTerminal* focusedTerminal() const;
	void setAllIncluded(bool included);
	void toggleMaximized(ClusterSshTerminal* terminal);

	ClusterSshInputBox* m_inputBox{nullptr};
	QList<ClusterSshTerminal*> m_terminals;
	ClusterSshTerminal* m_lastFocusedTerminal{nullptr};
	ClusterSshTerminal* m_maximizedTerminal{nullptr};
};
