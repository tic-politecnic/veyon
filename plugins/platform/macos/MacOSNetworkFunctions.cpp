// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QProcess>
#include <QRegularExpression>

#include "MacOSNetworkFunctions.h"
#include "ProcessHelper.h"

#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>


MacOSNetworkFunctions::PingResult MacOSNetworkFunctions::ping(const QString& hostAddress)
{
	// macOS ping: -t sets the overall timeout in seconds
	QProcess pingProcess;
	pingProcess.start(QStringLiteral("/sbin/ping"), {QStringLiteral("-c"), QStringLiteral("1"),
													  QStringLiteral("-t"), QString::number(std::max(1, PingTimeout / 1000)),
													  hostAddress});
	if (pingProcess.waitForFinished(PingProcessTimeout))
	{
		switch (pingProcess.exitCode())
		{
		case 0: return PingResult::ReplyReceived;
		case 2: return PingResult::TimedOut;
		case 68: return PingResult::NameResolutionFailed; // EX_NOHOST
		default:
			break;
		}
	}

	return PingResult::Unknown;
}



bool MacOSNetworkFunctions::configureFirewallException(const QString& applicationPath, const QString& description, bool enabled)
{
	Q_UNUSED(applicationPath)
	Q_UNUSED(description)
	Q_UNUSED(enabled)

	return true;
}



bool MacOSNetworkFunctions::configureSocketKeepalive(Socket socket, bool enabled, int idleTime, int interval, int probes)
{
	int optval;
	socklen_t optlen = sizeof(optval);
	auto fd = static_cast<int>(socket);

	optval = enabled ? 1 : 0;
	if (setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &optval, optlen) < 0)
	{
		vWarning() << "could not set SO_KEEPALIVE";
		return false;
	}

	optval = std::max<int>(1, idleTime / 1000);
	if (setsockopt(fd, IPPROTO_TCP, TCP_KEEPALIVE, &optval, optlen) < 0)
	{
		vWarning() << "could not set TCP_KEEPALIVE";
		return false;
	}

	optval = std::max<int>(1, interval / 1000);
	if (setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &optval, optlen) < 0)
	{
		vWarning() << "could not set TCP_KEEPINTVL";
		return false;
	}

	optval = probes;
	if (setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &optval, optlen) < 0)
	{
		vWarning() << "could not set TCP_KEEPCNT";
		return false;
	}

	return true;
}



QNetworkInterface MacOSNetworkFunctions::defaultRouteNetworkInterface()
{
	const auto routeInfo = QString::fromUtf8(
		ProcessHelper(QStringLiteral("/sbin/route"), {QStringLiteral("-n"), QStringLiteral("get"), QStringLiteral("default")}).runAndReadAll());

	static const QRegularExpression interfaceRX(QStringLiteral("interface:\\s*(\\S+)"));
	const auto match = interfaceRX.match(routeInfo);
	if (match.hasMatch())
	{
		return QNetworkInterface::interfaceFromName(match.captured(1));
	}

	return {};
}



int MacOSNetworkFunctions::networkInterfaceSpeedInMBitPerSecond(const QNetworkInterface& networkInterface)
{
	if (networkInterface.isValid() == false)
	{
		return 0;
	}

	// e.g. "media: autoselect (1000baseT <full-duplex>)" or "(10Gbase-T <full-duplex>)"
	const auto interfaceInfo = QString::fromUtf8(
		ProcessHelper(QStringLiteral("/sbin/ifconfig"), {networkInterface.name()}).runAndReadAll());

	static const QRegularExpression mediaRX(QStringLiteral("media:.*\\((\\d+)(G?)base"));
	const auto match = mediaRX.match(interfaceInfo);
	if (match.hasMatch())
	{
		const auto speed = match.captured(1).toInt();
		return match.captured(2).isEmpty() ? speed : speed * 1000;
	}

	return 0;
}
