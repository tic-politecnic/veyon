// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QFileInfo>
#include <QLocale>
#include <QProcess>
#include <QScreen>
#include <QSocketNotifier>
#include <QTextStream>
#include <QWidget>

#include <libproc.h>
#include <syslog.h>
#include <unistd.h>

#include "MacOSCoreFunctions.h"
#include "MacOSKeyboardLayout.h"
#include "MacOSUserFunctions.h"
#include "StandardInputReader.h"


bool MacOSCoreFunctions::applyConfiguration()
{
	return true;
}



bool MacOSCoreFunctions::prepareSessionBusAccess()
{
	return true;
}



void MacOSCoreFunctions::initNativeLoggingSystem(const QString& appName)
{
	// openlog() keeps the pointer, so the identifier has to stay alive
	m_logIdentifier = appName.toUtf8();
	openlog(m_logIdentifier.constData(), LOG_PID, LOG_USER);
}



void MacOSCoreFunctions::writeToNativeLoggingSystem(const QString& message, Logger::LogLevel loglevel)
{
	int prio = LOG_INFO;

	switch (loglevel)
	{
	case Logger::LogLevel::Critical: prio = LOG_CRIT; break;
	case Logger::LogLevel::Error: prio = LOG_ERR; break;
	case Logger::LogLevel::Warning: prio = LOG_WARNING; break;
	case Logger::LogLevel::Debug: prio = LOG_DEBUG; break;
	default: break;
	}

	syslog(prio, "%s", message.toUtf8().constData());
}



StandardInputReader* MacOSCoreFunctions::createStandardInputReader(QObject* parent)
{
	auto reader = new StandardInputReader(parent);

	auto notifier = new QSocketNotifier(STDIN_FILENO, QSocketNotifier::Read, reader);
	QObject::connect(notifier, &QSocketNotifier::activated,
					 reader, [reader]() {
		Q_EMIT reader->lineRead(QTextStream(stdin).readLine());
	});

	return reader;
}



void MacOSCoreFunctions::reboot()
{
	runAppleScript(QStringLiteral("tell application \"System Events\" to restart"));
}



void MacOSCoreFunctions::powerDown(bool installUpdates)
{
	Q_UNUSED(installUpdates)

	runAppleScript(QStringLiteral("tell application \"System Events\" to shut down"));
}



void MacOSCoreFunctions::raiseWindow(QWidget* widget, bool stayOnTop)
{
	if (widget == nullptr)
	{
		return;
	}

	if (stayOnTop)
	{
		widget->setWindowFlags(widget->windowFlags() | Qt::WindowStaysOnTopHint);
		widget->show();
	}

	widget->raise();
	widget->activateWindow();
}



void MacOSCoreFunctions::disableScreenSaver()
{
	// not required for teacher side
}



void MacOSCoreFunctions::restoreScreenSaverSettings()
{
	// not required for teacher side
}



void MacOSCoreFunctions::setSystemUiState(bool enabled)
{
	Q_UNUSED(enabled)
}



QString MacOSCoreFunctions::activeDesktopName()
{
	return {};
}



bool MacOSCoreFunctions::isRunningAsAdmin() const
{
	return getuid() == 0 || geteuid() == 0;
}



bool MacOSCoreFunctions::runProgramAsAdmin(const QString& program, const QStringList& parameters)
{
	QStringList quotedCommandLine{shellQuote(program)};
	for (const auto& parameter : parameters)
	{
		quotedCommandLine.append(shellQuote(parameter));
	}

	// the elevated process runs with root's preferences, so pass the user's languages and
	// locale as argument domain settings - otherwise the UI would always be in English
	const auto systemLocale = QLocale::system(); // Flawfinder: ignore
	quotedCommandLine.append(QStringLiteral("-AppleLanguages"));
	quotedCommandLine.append(shellQuote(QStringLiteral("(%1)").arg(systemLocale.uiLanguages().join(QStringLiteral(", ")))));
	quotedCommandLine.append(QStringLiteral("-AppleLocale"));
	quotedCommandLine.append(shellQuote(systemLocale.name()));

	// same for the keyboard layout, which is applied by MacOSPlatformPlugin in the elevated process
	const auto keyboardLayout = MacOSKeyboardLayout::currentLayoutId();
	if (keyboardLayout.isEmpty() == false)
	{
		quotedCommandLine.append(QString::fromLatin1(MacOSKeyboardLayout::CommandLineOption));
		quotedCommandLine.append(shellQuote(keyboardLayout));
	}

	// Run the elevated program in the Mach bootstrap namespace of the user's login session
	// (it still runs as root) - otherwise it can't reach per-session services like the
	// pasteboard, i.e. copy & paste between it and other applications wouldn't work
	quotedCommandLine.prepend(QString::number(::getuid()));
	quotedCommandLine.prepend(QStringLiteral("asuser"));
	quotedCommandLine.prepend(QStringLiteral("/bin/launchctl"));

	// "do shell script" returns when the elevated program has finished - running it in
	// background instead doesn't work as the process gets terminated together with the script
	const QString shellCommand = quotedCommandLine.join(QLatin1Char(' ')) + QStringLiteral(" >/dev/null 2>&1");

	QString escapedShellCommand = shellCommand;
	escapedShellCommand.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
	escapedShellCommand.replace(QLatin1Char('"'), QStringLiteral("\\\""));

	return runAppleScript(QStringLiteral("do shell script \"%1\" with administrator privileges").arg(escapedShellCommand));
}



bool MacOSCoreFunctions::runProgramAsUser(const QString& program, const QStringList& parameters,
										  const QString& username, const QString& desktop,
										  const QByteArray& stdInData)
{
	Q_UNUSED(desktop)

	// only running programs as the current user is supported
	if (username.isEmpty() == false &&
		username != MacOSUserFunctions::currentUserLoginName())
	{
		vWarning() << "running programs as different user is not supported on macOS";
		return false;
	}

	if (stdInData.isEmpty())
	{
		return QProcess::startDetached(program, parameters);
	}

	auto process = new QProcess;
	QObject::connect(process, &QProcess::finished, process, &QObject::deleteLater);
	process->start(program, parameters);
	if (process->waitForStarted() == false)
	{
		process->deleteLater();
		return false;
	}
	process->write(stdInData);
	process->closeWriteChannel();

	return true;
}



QString MacOSCoreFunctions::genericUrlHandler() const
{
	return QStringLiteral("open");
}



QString MacOSCoreFunctions::queryDisplayDeviceName(const QScreen& screen) const
{
	return screen.name();
}



QString MacOSCoreFunctions::getApplicationName(ProcessId processId) const
{
	char path[PROC_PIDPATHINFO_MAXSIZE]{};
	if (proc_pidpath(static_cast<int>(processId), path, sizeof(path)) > 0)
	{
		return QFileInfo(QString::fromUtf8(path)).fileName();
	}

	return {};
}



QString MacOSCoreFunctions::shellQuote(const QString& argument)
{
	auto quoted = argument;
	quoted.replace(QLatin1Char('\''), QStringLiteral("'\\''"));
	return QLatin1Char('\'') + quoted + QLatin1Char('\'');
}



bool MacOSCoreFunctions::runAppleScript(const QString& script)
{
	return QProcess::execute(QStringLiteral("/usr/bin/osascript"), {QStringLiteral("-e"), script}) == 0;
}
