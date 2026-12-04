// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QString>

// Helpers for passing the user's keyboard layout to programs running as root
// (they would use root's keyboard layout, i.e. US, otherwise)
namespace MacOSKeyboardLayout
{
	static constexpr auto CommandLineOption = "-veyon-keyboard-layout";

	QString currentLayoutId();
	bool selectLayout(const QString& layoutId);
}
