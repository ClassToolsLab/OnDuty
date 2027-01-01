/**
 * @file ondutymainpage.cpp
 * @brief 值日主界面实现：每日值日表格展示与定时刷新。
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
#include "ondutymainpage.h"

#include "ondutystore.h"

#include <QDate>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {
QString weekdayName(const QDate &date) {
    static const QStringList names = {
        QStringLiteral("星期一"), QStringLiteral("星期二"), QStringLiteral("星期三"),
        QStringLiteral("星期四"), QStringLiteral("星期五"), QStringLiteral("星期六"),
        QStringLiteral("星期日")};
    return names.value(date.dayOfWeek() - 1);
}

} // namespace

OnDutyMainPage::OnDutyMainPage(OnDutyStore *store, QWidget *parent)
    : QWidget(parent), m_store(store) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(10);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("值日安排"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 4);
    titleFont.setBold(true);
    title->setFont(titleFont);
    header->addWidget(title);
    m_todayLabel = new QLabel(this);
    header->addWidget(m_todayLabel, 1);
    auto *refreshBtn = new QPushButton(QStringLiteral("刷新"), this);
    header->addWidget(refreshBtn);
    layout->addLayout(header);

    auto *queryRow = new QHBoxLayout;
    queryRow->addWidget(new QLabel(QStringLiteral("查看日期："), this));
    m_baseDate = QDate::currentDate();
    m_dateEdit = new QDateEdit(m_baseDate, this);
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dateEdit->setDateRange(QDate(2000, 1, 1), QDate(2100, 12, 31));
    m_dateEdit->setToolTip(QStringLiteral("选择任意日期，查看该日期前后各三天的值日安排"));
    queryRow->addWidget(m_dateEdit);
    auto *todayBtn = new QPushButton(QStringLiteral("回到今天"), this);
    queryRow->addWidget(todayBtn);
    queryRow->addStretch();
    layout->addLayout(queryRow);

    auto *tip = new QLabel(QStringLiteral("按配置分列合并显示所选日期前后各三天的值日内容，单元格格式为“成员 | 附加消息”；如需编辑请前往「编辑」页。"), this);
    tip->setStyleSheet(QStringLiteral("color: #666;"));
    layout->addWidget(tip);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(0);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setWordWrap(true);
    layout->addWidget(m_table, 1);

    m_emptyLabel = new QLabel(QStringLiteral("暂无已启用的值日配置，请先在「配置」页启用配置。"), this);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral("color: #888; padding: 24px;"));
    layout->addWidget(m_emptyLabel);

    connect(refreshBtn, &QPushButton::clicked, this, &OnDutyMainPage::refresh);
    connect(m_dateEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        m_baseDate = date;
        m_followToday = (date == QDate::currentDate());
        refresh();
    });
    connect(todayBtn, &QPushButton::clicked, this, [this]() {
        const QDate today = QDate::currentDate();
        m_followToday = true;
        m_baseDate = today;
        {
            const QSignalBlocker blocker(m_dateEdit);
            m_dateEdit->setDate(today);
        }
        refresh();
    });

    auto *timer = new QTimer(this);
    timer->setInterval(60000);
    connect(timer, &QTimer::timeout, this, [this]() {
        if (QDate::currentDate() != m_lastDate) {
            const QDate today = QDate::currentDate();
            if (m_followToday) {
                m_baseDate = today;
                const QSignalBlocker blocker(m_dateEdit);
                m_dateEdit->setDate(today);
            }
            refresh();
        }
    });
    timer->start();
    refresh();
}

void OnDutyMainPage::refresh() {
    const QDate today = QDate::currentDate();
    const QDate base = m_baseDate.isValid() ? m_baseDate : today;
    m_lastDate = today;
    m_todayLabel->setText(QStringLiteral("今天：%1  %2").arg(today.toString(QStringLiteral("yyyy-MM-dd")),
                                                           weekdayName(today)));
    if (m_dateEdit && m_dateEdit->date() != base) {
        const QSignalBlocker blocker(m_dateEdit);
        m_dateEdit->setDate(base);
    }

    m_table->setRowCount(0);
    int rowCount = 0;
    QList<DutyConfig> enabledConfigs;
    QStringList headers{QStringLiteral("日期")};
    for (const DutyConfig &config : m_store->configs()) {
        if (!config.enabled)
            continue;
        enabledConfigs.append(config);
        headers.append(config.name);
    }
    m_table->setColumnCount(headers.size());
    m_table->setHorizontalHeaderLabels(headers);
    if (m_table->columnCount() > 0) {
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        for (int col = 1; col < m_table->columnCount(); ++col)
            m_table->horizontalHeader()->setSectionResizeMode(col, QHeaderView::Stretch);
    }
    for (int offset = -3; offset <= 3; ++offset) {
        if (enabledConfigs.isEmpty())
            break;
        const QDate date = base.addDays(offset);
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        ++rowCount;
        const QString centerMark = offset == 0
                                       ? (base == today ? QStringLiteral("（今天）")
                                                        : QStringLiteral("（所选日期）"))
                                       : QString();
        const QString dateText = QStringLiteral("%1\n%2%3")
                                     .arg(date.toString(QStringLiteral("MM-dd")), weekdayName(date),
                                          centerMark);
        auto *dateItem = new QTableWidgetItem(dateText);
        dateItem->setTextAlignment(Qt::AlignCenter);
        if (offset == 0) {
            QFont f = dateItem->font();
            f.setBold(true);
            dateItem->setFont(f);
            dateItem->setBackground(QColor(0xE3, 0xF2, 0xFF));
        }
        m_table->setItem(row, 0, dateItem);

        for (int ci = 0; ci < enabledConfigs.size(); ++ci) {
            const DutyConfig &config = enabledConfigs.at(ci);
            const DutyDay day = config.days.value(date);
            QString content;
            if (day.disabled) {
                content = QStringLiteral("（已禁用）");
            } else if (!day.hasContent()) {
                content = QStringLiteral("（空）");
            } else {
                const QString memberText = day.members.join(QStringLiteral("、"));
                const QString note = day.note.trimmed();
                if (!memberText.isEmpty() && !note.isEmpty())
                    content = QStringLiteral("%1 | %2").arg(memberText, note);
                else if (!memberText.isEmpty())
                    content = memberText;
                else
                    content = note;
            }
            auto *item = new QTableWidgetItem(content);
            if (day.disabled)
                item->setForeground(QColor(0x99, 0x99, 0x99));
            m_table->setItem(row, 1 + ci, item);
        }
    }
    m_table->resizeRowsToContents();
    m_table->setVisible(rowCount > 0);
    m_emptyLabel->setVisible(rowCount == 0);
}
