// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QLineEdit>

// Input field of the Cluster SSH window: every key typed into it is forwarded to all
// (checked) terminals, key by key like the console window of cluster-ssh. The field
// itself never contains any text, so passwords aren't displayed.
class ClusterSshInputBox : public QLineEdit
{
	Q_OBJECT
public:
	explicit ClusterSshInputBox(QWidget* parent = nullptr);
	~ClusterSshInputBox() override = default;

Q_SIGNALS:
	void keyPressed(QKeyEvent* event);
	void pasteRequested();

protected:
	bool event(QEvent* event) override;
	void keyPressEvent(QKeyEvent* event) override;
	void inputMethodEvent(QInputMethodEvent* event) override;

private:
	static bool isPasteKey(const QKeyEvent* event);
};
