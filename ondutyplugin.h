/**
 * @file ondutyplugin.h
 * @brief OnDuty 插件接口声明：向 Suite 外壳注册值日插件及主页面。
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
#ifndef ONDUTYPLUGIN_H
#define ONDUTYPLUGIN_H

#include "WECore/plugin/wplugininterface.h"

#include <QObject>
#include <QString>
#include <QtPlugin>

class OnDutyPage;
class QMainWindow;

class OnDutyPlugin : public QObject, public WPluginInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID WPluginInterface_iid FILE "metadata.json")
    Q_INTERFACES(WPluginInterface)

public:
    OnDutyPlugin();
    ~OnDutyPlugin() override;

    bool init(we::WMessage &msg) override;
    void recMsg(we::WMessage &msg) override;
    bool deinit(we::WMessage &msg) override;

private:
    void showStandaloneWindow();
    OnDutyPage *createPage();

    OnDutyPage *m_page = nullptr;
    QMainWindow *m_window = nullptr;
    QString m_dataDir;
    bool m_inited = false;
};

#endif // ONDUTYPLUGIN_H
