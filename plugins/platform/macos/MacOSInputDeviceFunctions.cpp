// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include "MacOSInputDeviceFunctions.h"


void MacOSInputDeviceFunctions::enableInputDevices()
{
	// input locking is only relevant on student computers
}



void MacOSInputDeviceFunctions::disableInputDevices()
{
	// input locking is only relevant on student computers
}



KeyboardShortcutTrapper* MacOSInputDeviceFunctions::createKeyboardShortcutTrapper(QObject* parent)
{
	return new MacOSKeyboardShortcutTrapper(parent);
}
