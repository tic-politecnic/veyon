// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QVector>

#include "MacOSUserFunctions.h"

#include <grp.h>
#include <pwd.h>
#include <unistd.h>


QString MacOSUserFunctions::queryCurrentUserProperty(UserProperty property)
{
	switch (property)
	{
	case UserProperty::LoginName: return currentUserLoginName();
	case UserProperty::FullName: return currentUserFullName();
	default:
		break;
	}

	return {};
}



QStringList MacOSUserFunctions::userGroups(bool queryDomainGroups)
{
	Q_UNUSED(queryDomainGroups)

	QStringList groups;

	setgrent();
	while (const auto group = getgrent())
	{
		const auto name = QString::fromUtf8(group->gr_name);
		// skip macOS internal groups (prefixed with underscore)
		if (name.startsWith(QLatin1Char('_')) == false)
		{
			groups.append(name);
		}
	}
	endgrent();

	groups.removeDuplicates();
	groups.sort();

	return groups;
}



QStringList MacOSUserFunctions::groupsOfUser(const QString& username, bool queryDomainGroups)
{
	Q_UNUSED(queryDomainGroups)

	const auto user = username.toUtf8();
	const auto pw = getpwnam(user.constData());
	if (pw == nullptr)
	{
		return {};
	}

	int groupCount = 64;
	QVector<int> groupIds(groupCount);
	while (getgrouplist(user.constData(), static_cast<int>(pw->pw_gid), groupIds.data(), &groupCount) == -1)
	{
		groupCount *= 2;
		groupIds.resize(groupCount);
	}

	QStringList groups;
	for (int i = 0; i < groupCount; ++i)
	{
		const auto group = getgrgid(static_cast<gid_t>(groupIds[i]));
		if (group)
		{
			groups.append(QString::fromUtf8(group->gr_name));
		}
	}

	groups.removeDuplicates();

	return groups;
}



QString MacOSUserFunctions::userGroupSecurityIdentifier(const QString& groupName)
{
	Q_UNUSED(groupName)

	return {};
}



bool MacOSUserFunctions::isAnyUserLoggedOn()
{
	return true;
}



bool MacOSUserFunctions::prepareLogon(const QString& username, const Password& password)
{
	Q_UNUSED(username)
	Q_UNUSED(password)

	return false;
}



bool MacOSUserFunctions::performLogon(const QString& username, const Password& password)
{
	Q_UNUSED(username)
	Q_UNUSED(password)

	return false;
}



void MacOSUserFunctions::logoff()
{
}



bool MacOSUserFunctions::authenticate(const QString& username, const Password& password)
{
	Q_UNUSED(username)
	Q_UNUSED(password)

	// logon authentication is only needed on student computers
	return false;
}



QString MacOSUserFunctions::currentUserLoginName()
{
	if (const auto pw = getpwuid(getuid()))
	{
		return QString::fromUtf8(pw->pw_name);
	}

	return qEnvironmentVariable("USER");
}



QString MacOSUserFunctions::currentUserFullName()
{
	if (const auto pw = getpwuid(getuid()); pw && pw->pw_gecos)
	{
		return QString::fromUtf8(pw->pw_gecos).section(QLatin1Char(','), 0, 0);
	}

	return {};
}
