// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QKeySequence>

#include "ClusterSshInputBox.h"


ClusterSshInputBox::ClusterSshInputBox(QWidget* parent) :
	QLineEdit(parent)
{
	setPlaceholderText(tr("Type here to send the input to all checked terminals"));
	setClearButtonEnabled(false);
	setContextMenuPolicy(Qt::NoContextMenu);
}



bool ClusterSshInputBox::event(QEvent* event)
{
	if (event->type() == QEvent::ShortcutOverride)
	{
		// all keys belong to the terminals except for the shortcuts of the window
		// (e.g. paste) and of the application
		auto keyEvent = static_cast<QKeyEvent*>(event);
		if (keyEvent->matches(QKeySequence::Paste) == false &&
			keyEvent->matches(QKeySequence::Copy) == false &&
			keyEvent->matches(QKeySequence::Quit) == false &&
			keyEvent->matches(QKeySequence::Close) == false)
		{
			event->accept();
			return true;
		}
	}
	else if (event->type() == QEvent::KeyPress)
	{
		// Tab/Backtab would move the keyboard focus otherwise
		auto keyEvent = static_cast<QKeyEvent*>(event);
		if (keyEvent->key() == Qt::Key_Tab || keyEvent->key() == Qt::Key_Backtab)
		{
			keyPressEvent(keyEvent);
			return true;
		}
	}

	return QLineEdit::event(event);
}



void ClusterSshInputBox::keyPressEvent(QKeyEvent* event)
{
	Q_EMIT keyPressed(event);
	event->accept();
}



void ClusterSshInputBox::inputMethodEvent(QInputMethodEvent* event)
{
	// composed characters (e.g. accents or Option+key on macOS)
	if (event->commitString().isEmpty() == false)
	{
		QKeyEvent keyEvent(QEvent::KeyPress, 0, Qt::NoModifier, event->commitString());
		Q_EMIT keyPressed(&keyEvent);
	}
	event->accept();
}
