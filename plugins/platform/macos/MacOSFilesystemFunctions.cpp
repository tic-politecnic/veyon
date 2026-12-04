// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDir>
#include <QFileInfo>

#include "MacOSFilesystemFunctions.h"

#include <fcntl.h>
#include <grp.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>


QString MacOSFilesystemFunctions::personalAppDataPath() const
{
	return QDir::homePath() + QStringLiteral("/Library/Application Support/Veyon");
}



QString MacOSFilesystemFunctions::globalAppDataPath() const
{
	return QStringLiteral("/Library/Application Support/Veyon");
}



QString MacOSFilesystemFunctions::globalTempPath() const
{
	return QStringLiteral("/tmp");
}



QString MacOSFilesystemFunctions::fileOwnerGroup(const QString& filePath)
{
	return QFileInfo(filePath).group();
}



bool MacOSFilesystemFunctions::setFileOwnerGroup(const QString& filePath, const QString& ownerGroup)
{
	struct stat statBuffer{};
	if (stat(filePath.toUtf8().constData(), &statBuffer) != 0)
	{
		vCritical() << "failed to stat file" << filePath;
		return false;
	}

	const auto grp = getgrnam(ownerGroup.toUtf8().constData());
	if (grp == nullptr)
	{
		vCritical() << "failed to get gid for" << ownerGroup;
		return false;
	}

	if (chown(filePath.toUtf8().constData(), statBuffer.st_uid, grp->gr_gid) != 0) // Flawfinder:ignore
	{
		vCritical() << "failed to change owner group of file" << filePath;
		return false;
	}

	return true;
}



bool MacOSFilesystemFunctions::setFileOwnerGroupPermissions(const QString& filePath, QFile::Permissions permissions)
{
	QFile file(filePath);

	auto currentPermissions = file.permissions();

	for (auto permissionFlag : {QFile::ReadGroup, QFile::WriteGroup, QFile::ExeGroup})
	{
		if (permissions & permissionFlag)
		{
			currentPermissions |= permissionFlag;
		}
		else
		{
			currentPermissions &= ~permissionFlag;
		}
	}

	return file.setPermissions(currentPermissions);
}



bool MacOSFilesystemFunctions::openFileSafely(QFile* file, QIODevice::OpenMode openMode, QFile::Permissions permissions)
{
	if (file == nullptr)
	{
		return false;
	}

	int flags = O_NOFOLLOW | O_CLOEXEC;
	if ((openMode & QFile::ReadWrite) == QFile::ReadWrite)
	{
		flags |= O_RDWR;
	}
	else if (openMode & QFile::WriteOnly)
	{
		flags |= O_WRONLY;
	}
	else
	{
		flags |= O_RDONLY;
	}

	if ((openMode & QFile::WriteOnly) && permissions)
	{
		flags |= O_CREAT;
	}

	if (openMode & QFile::Append)
	{
		flags |= O_APPEND;
	}

	const mode_t fileMode =
		(permissions.testFlag(QFile::ReadOwner) || permissions.testFlag(QFile::ReadUser) ? S_IRUSR : 0) |
		(permissions.testFlag(QFile::WriteOwner) || permissions.testFlag(QFile::WriteUser) ? S_IWUSR : 0) |
		(permissions.testFlag(QFile::ExeOwner) || permissions.testFlag(QFile::ExeUser) ? S_IXUSR : 0) |
		(permissions.testFlag(QFile::ReadGroup) ? S_IRGRP : 0) |
		(permissions.testFlag(QFile::WriteGroup) ? S_IWGRP : 0) |
		(permissions.testFlag(QFile::ExeGroup) ? S_IXGRP : 0) |
		(permissions.testFlag(QFile::ReadOther) ? S_IROTH : 0) |
		(permissions.testFlag(QFile::WriteOther) ? S_IWOTH : 0) |
		(permissions.testFlag(QFile::ExeOther) ? S_IXOTH : 0);

	const int fd = open(file->fileName().toUtf8().constData(), flags, fileMode);
	if (fd == -1)
	{
		return false;
	}

	struct stat s{};
	if (fstat(fd, &s) != 0 || S_ISREG(s.st_mode) == 0)
	{
		close(fd);
		return false;
	}

	if (openMode & QFile::Truncate)
	{
		if (ftruncate(fd, 0) != 0)
		{
			close(fd);
			return false;
		}
	}

	if (fileMode)
	{
		(void)fchmod(fd, fileMode);
	}

	return file->open(fd, openMode, QFileDevice::AutoCloseHandle);
}



PlatformCoreFunctions::ProcessId MacOSFilesystemFunctions::findFileLockingProcess(const QString& filePath) const
{
	Q_UNUSED(filePath)

	return PlatformCoreFunctions::InvalidProcessId;
}
