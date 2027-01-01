/**
 * @file ondutymainpage.h
 * @brief 值日主界面：按配置分列展示指定日期前后各三天的值日内容。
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
#ifndef ONDUTYMAINPAGE_H
#define ONDUTYMAINPAGE_H

#include <QDate>
#include <QWidget>

class OnDutyStore;
class QTableWidget;
class QDateEdit;
class QLabel;
class QTimer;

class OnDutyMainPage : public QWidget {
    Q_OBJECT
public:
    explicit OnDutyMainPage(OnDutyStore *store, QWidget *parent = nullptr);
    void refresh();

private:
    OnDutyStore *m_store = nullptr;
    QLabel *m_todayLabel = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_emptyLabel = nullptr;
    QDate m_lastDate;
    QDate m_baseDate;
    bool m_followToday = true;
};

#endif // ONDUTYMAINPAGE_H
