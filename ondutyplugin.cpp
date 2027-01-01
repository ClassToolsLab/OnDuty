/**
 * @file ondutyplugin.cpp
 * @brief OnDuty 插件入口实现：初始化插件数据目录并注册值日页面。
 *
 * @author ClassToolsLab
 *
 * Copyright 2025-2026 ClassToolsLab
 *
 * This file is part of ClassSuite.
 *
 * ClassSuite is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * ClassSuite is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with ClassSuite. If not, see <https://www.gnu.org/licenses/>.
 */
#include "ondutyplugin.h"

#include "ondutypage.h"

#include "WECore/def/wedef.h"
#include "WECore/metadata/WEvent.h"
#include "WECore/plugin/wplugin.h"
#include "WECore/plugin/wplugindata.h"
#include "WECore/plugin/wpluginmessage.h"
#include "WECore/service/wserviceregistry.h"
#include "WECore/service/wuipageservice.h"
#include "WECore/utils/wpath.h"
#include "WECore/we/webase.h"
#include "WECore/we/weclass.h"
#include "WECore/widget/wwidgetmanager.h"

#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QMainWindow>
#include <QUuid>
#include <QVariantMap>

using namespace we;
using namespace we::Consts;

namespace {
constexpr auto kFallbackPageId = "dd9ee94a-7496-4851-833b-97ac0f73d81b";
} // namespace

OnDutyPlugin::OnDutyPlugin() = default;
OnDutyPlugin::~OnDutyPlugin() = default;

OnDutyPage *OnDutyPlugin::createPage() {
    const QDir configDir = PPlugin ? PPlugin->configDir() : QDir();
    const QString configPath =
        configDir.path().isEmpty() ? m_dataDir : configDir.absolutePath();
    return new OnDutyPage(m_dataDir, configPath);
}

bool OnDutyPlugin::init(WMessage &msg) {
    if (m_inited)
        return false;
    m_inited = true;

    auto *weBase = qvariant_cast<WEBase *>(msg.map.value(Data::WEBase));
    auto *self = qvariant_cast<WPlugin *>(msg.map.value(Data::Plugin));
    PluginData::setData(weBase);
    PluginData::setPlugin(self);
    PluginData::setWidget(msg.object);

    if (self)
        m_dataDir = self->dataDir().absolutePath();
    if (m_dataDir.isEmpty()) {
        const QString root = we::WPath(weBase).ensureDataFolder(
            self ? self->localUuid() : QUuid());
        if (!root.isEmpty())
            m_dataDir = QDir(root).filePath(we::Consts::Package::DirData);
    }
    QDir().mkpath(m_dataDir);

    if (self && self->initArg() == QStringLiteral("start"))
        showStandaloneWindow();

    WWidgetManager *widgetManager =
        weBase ? weBase->getWEClass()->widgetManager() : nullptr;
    WServiceRegistry *serviceRegistry =
        weBase ? weBase->getWEClass()->serviceRegistry() : nullptr;
    if (widgetManager && serviceRegistry) {
        const QString serviceName =
            QString::fromLatin1(uipages::kServiceNamePrefix) +
            (self ? self->localUuid().toString()
                  : QString::fromLatin1(kFallbackPageId));
        const QString topic =
            QString::fromLatin1(uipages::kTopicPrefix) + serviceName;
        const QString readmePath =
            self ? QFileInfo(self->path()).dir().filePath("README.md")
                 : QString();

        widgetManager->subscribe(
            QString::fromLatin1(uipages::kTopicCollect), this,
            SubscribeFunc([this, serviceRegistry, serviceName, topic,
                           readmePath](const WEvent &) {
                if (m_page)
                    return;
                m_page = createPage();
                QVariantMap metadata;
                metadata.insert(QString::fromLatin1(uipages::kMetaTitle),
                                QStringLiteral("值日"));
                QIcon appIcon(QStringLiteral(":/onduty/icons/app.svg"));
                metadata.insert(QString::fromLatin1(uipages::kMetaIcon), appIcon);
                metadata.insert(QString::fromLatin1(uipages::kMetaDesc),
                                QStringLiteral("值日排班与每日值日内容管理"));
                metadata.insert(QString::fromLatin1(uipages::kMetaReadme),
                                readmePath);
                serviceRegistry->registerService(
                    serviceName, topic, m_page, QStringLiteral("1.0"),
                    QString::fromLatin1(uipages::kIfaceId), metadata);
            }));
    }
    return true;
}

void OnDutyPlugin::showStandaloneWindow() {
    if (m_window)
        return;
    if (!m_page)
        m_page = createPage();
    m_window = new QMainWindow;
    m_window->setWindowTitle(QStringLiteral("OnDuty"));
    m_window->resize(1280, 820);
    m_window->setCentralWidget(m_page);
    m_window->show();
}

void OnDutyPlugin::recMsg(WMessage &msg) { Q_UNUSED(msg); }

bool OnDutyPlugin::deinit(WMessage &msg) {
    Q_UNUSED(msg);
    if (m_window) {
        delete m_window;
        m_window = nullptr;
        m_page = nullptr;
    } else if (m_page) {
        delete m_page;
        m_page = nullptr;
    }
    return true;
}
