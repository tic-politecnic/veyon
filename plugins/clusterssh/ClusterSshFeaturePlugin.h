// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QPointer>

#include "FeatureProviderInterface.h"
#include "PluginInterface.h"

class ClusterSshWindow;

// Opens interactive SSH terminals to the selected computers, similar to cluster-ssh.
// Teacher side only: nothing is required on the student computers except an SSH server.
class ClusterSshFeaturePlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.ClusterSsh")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	explicit ClusterSshFeaturePlugin(QObject* parent = nullptr);
	~ClusterSshFeaturePlugin() override;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("2d64ec80-e193-4ef0-8ed1-a05f239bcd94")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(0, 1);
	}

	QString name() const override
	{
		return QStringLiteral("ClusterSsh");
	}

	QString description() const override
	{
		return tr("Interactive SSH terminals to all selected computers at once");
	}

	QString vendor() const override
	{
		return QStringLiteral("Veyon Community");
	}

	QString copyright() const override
	{
		return QStringLiteral("Jaume Ferrando");
	}

	const FeatureList& featureList() const override
	{
		return m_features;
	}

	bool controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
						const ComputerControlInterfaceList& computerControlInterfaces) override;

	bool startFeature(VeyonMasterInterface& master, const Feature& feature,
					  const ComputerControlInterfaceList& computerControlInterfaces) override;

private:
	static constexpr int DefaultSshPort = 22;

	// has to be initialized before the features, which already use translated strings
	[[maybe_unused]] const bool m_translationsLoaded;
	const Feature m_clusterSshFeature;
	const FeatureList m_features;

	QList<QPointer<ClusterSshWindow>> m_windows;
};
