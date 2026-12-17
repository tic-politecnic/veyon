// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QJsonArray>

#include "Configuration/Proxy.h"
#include "VeyonConfiguration.h"

// WakeOnLanRelays: list of {"Network": "10.100.64.0/20", "RelayAddress": "10.100.79.254"} - for
// computers in one of these networks, Wake-on-LAN packets are additionally sent (unicast) to
// the relay address, which the router forwards as Ethernet broadcast into the network
// (static ARP entry with MAC address FF:FF:FF:FF:FF:FF). This way computers can be powered
// on from other networks as well.
#define FOREACH_POWER_CONTROL_CONFIG_PROPERTY(OP) \
	OP(PowerControlConfiguration, m_configuration, QJsonArray, wakeOnLanRelays, setWakeOnLanRelays, "WakeOnLanRelays", "PowerControl", QJsonArray(), Configuration::Property::Flag::Standard)

DECLARE_CONFIG_PROXY(PowerControlConfiguration, FOREACH_POWER_CONTROL_CONFIG_PROPERTY)
