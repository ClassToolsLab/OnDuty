/**
 * @file ondutypage.h
 * @brief 值日插件主容器：以侧边栏切换主界面、编辑、配置与设置页面。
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
#ifndef ONDUTYPAGE_H
#define ONDUTYPAGE_H

#include <QWidget>

class OnDutyStore;
class OnDutyMainPage;
class OnDutyConfigPage;
class OnDutyEditPage;
class NavSideBar;
class QStackedWidget;

class OnDutyPage : public QWidget {
    Q_OBJECT
public:
    explicit OnDutyPage(const QString &dataDir, const QString &configDir,
                        QWidget *parent = nullptr);

    OnDutyStore *store() const { return m_store; }

private:
    QWidget *buildSettingsPage();

    OnDutyStore *m_store = nullptr;
    NavSideBar *m_sidebar = nullptr;
    QStackedWidget *m_stack = nullptr;
    OnDutyMainPage *m_mainPage = nullptr;
    OnDutyConfigPage *m_configPage = nullptr;
    OnDutyEditPage *m_editPage = nullptr;
};

#endif // ONDUTYPAGE_H
