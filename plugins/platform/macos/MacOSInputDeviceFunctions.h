// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "KeyboardShortcutTrapper.h"
#include "PlatformInputDeviceFunctions.h"

// clazy:excludeall=copyable-polymorphic

class MacOSKeyboardShortcutTrapper : public KeyboardShortcutTrapper
{
	Q_OBJECT
public:
	explicit MacOSKeyboardShortcutTrapper(QObject* parent = nullptr) :
		KeyboardShortcutTrapper(parent)
	{
	}

	void setEnabled(bool on) override
	{
		Q_UNUSED(on)
	}
};


class MacOSInputDeviceFunctions : public PlatformInputDeviceFunctions
{
public:
	void enableInputDevices() override;
	void disableInputDevices() override;

	KeyboardShortcutTrapper* createKeyboardShortcutTrapper(QObject* parent) override;
};
