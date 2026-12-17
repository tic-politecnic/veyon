// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// Veyon builds its plugins with QT_NO_KEYWORDS, but qtermwidget's public headers
// use the signals/slots/emit keywords, so map them to the macros while including them
#ifdef QT_NO_KEYWORDS
#define signals Q_SIGNALS
#define slots Q_SLOTS
#define emit Q_EMIT
#include <qtermwidget.h>
#undef signals
#undef slots
#undef emit
#else
#include <qtermwidget.h>
#endif
