/**
 * @file ondutyconfigpage.cpp
 * @brief 值日配置页实现：配置与独立名单的增删改、复制及成员次序调整。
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
#include "ondutyconfigpage.h"

#include "ondutystore.h"

#include "RosterCore/RosterStore.h"
#include "RosterCore/RosterTableWidget.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

OnDutyConfigPage::OnDutyConfigPage(OnDutyStore *store, QWidget *parent)
    : QWidget(parent), m_store(store) {
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(12);

    auto *left = new QWidget(this);
    auto *leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    auto *leftTitle = new QLabel(QStringLiteral("值日配置"), left);
    QFont titleFont = leftTitle->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    leftTitle->setFont(titleFont);
    leftLayout->addWidget(leftTitle);
    m_configList = new QListWidget(left);
    leftLayout->addWidget(m_configList, 1);

    auto *right = new QWidget(this);
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(10);

    auto *metaBox = new QGroupBox(QStringLiteral("配置信息"), right);
    auto *form = new QFormLayout(metaBox);
    m_nameEdit = new QLineEdit(metaBox);
    m_rosterCombo = new QComboBox(metaBox);
    m_enabledCheck = new QCheckBox(QStringLiteral("在「主界面」显示该配置"), metaBox);
    auto *newBtn = new QPushButton(QStringLiteral("新建配置"), metaBox);
    auto *delBtn = new QPushButton(QStringLiteral("删除配置"), metaBox);
    auto *dupConfigBtn = new QPushButton(QStringLiteral("复制配置"), metaBox);
    auto *newRosterBtn = new QPushButton(QStringLiteral("新建名单"), metaBox);
    auto *delRosterBtn = new QPushButton(QStringLiteral("删除名单"), metaBox);
    auto *dupRosterBtn = new QPushButton(QStringLiteral("复制名单"), metaBox);
    auto *renameRosterBtn = new QPushButton(QStringLiteral("重命名名单"), metaBox);

    auto *nameRow = new QWidget(metaBox);
    auto *nameLayout = new QHBoxLayout(nameRow);
    nameLayout->setContentsMargins(0, 0, 0, 0);
    nameLayout->setSpacing(6);
    nameLayout->addWidget(m_nameEdit, 1);
    nameLayout->addWidget(newBtn);
    nameLayout->addWidget(delBtn);
    nameLayout->addWidget(dupConfigBtn);

    auto *rosterRow = new QWidget(metaBox);
    auto *rosterRowLayout = new QHBoxLayout(rosterRow);
    rosterRowLayout->setContentsMargins(0, 0, 0, 0);
    rosterRowLayout->setSpacing(6);
    rosterRowLayout->addWidget(m_rosterCombo, 1);
    rosterRowLayout->addWidget(newRosterBtn);
    rosterRowLayout->addWidget(delRosterBtn);
    rosterRowLayout->addWidget(dupRosterBtn);
    rosterRowLayout->addWidget(renameRosterBtn);

    form->addRow(QStringLiteral("名称："), nameRow);
    form->addRow(QStringLiteral("关联名单："), rosterRow);
    form->addRow(QString(), m_enabledCheck);
    rightLayout->addWidget(metaBox);

    auto *rosterBox = new QGroupBox(QStringLiteral("名单编辑"), right);
    auto *rosterLayout = new QVBoxLayout(rosterBox);
    m_rosterInfo = new QLabel(rosterBox);
    m_rosterInfo->setStyleSheet(QStringLiteral("color: #666;"));
    rosterLayout->addWidget(m_rosterInfo);
    m_rosterTable = new rt::RosterTableWidget(rosterBox);
    m_rosterTable->setColumns({
        rt::RosterColumn{QStringLiteral("姓名"), rt::RosterColumn::Type::Text,
                         QString(), QHeaderView::Stretch, true, nullptr},
        rt::RosterColumn{QStringLiteral("简写"), rt::RosterColumn::Type::Text,
                         QString(), QHeaderView::ResizeToContents, false, nullptr},
        rt::RosterColumn{QStringLiteral("次序"), rt::RosterColumn::Type::Text,
                         QString(), QHeaderView::ResizeToContents, false, nullptr},
    });
    m_rosterTable->setToolTip(QStringLiteral(
        "双击表头整列批量编辑；双击单元格编辑单个格子；按住行上下拖动可调整次序"));
    m_rosterTable->viewport()->installEventFilter(this);
    m_rosterTable->horizontalHeader()->installEventFilter(this);
    m_rosterTable->horizontalHeader()->viewport()->installEventFilter(this);
    rosterLayout->addWidget(m_rosterTable, 1);
    auto *rosterBtns = new QHBoxLayout;
    auto *importRosterBtn = new QPushButton(QStringLiteral("从统一名单导入"), rosterBox);
    auto *exportRosterBtn = new QPushButton(QStringLiteral("导出到统一名单"), rosterBox);
    auto *addMemberBtn = new QPushButton(QStringLiteral("添加成员"), rosterBox);
    auto *removeMemberBtn = new QPushButton(QStringLiteral("删除选中"), rosterBox);
    auto *saveRosterBtn = new QPushButton(QStringLiteral("保存名单"), rosterBox);
    rosterBtns->addWidget(importRosterBtn);
    rosterBtns->addWidget(exportRosterBtn);
    rosterBtns->addWidget(addMemberBtn);
    rosterBtns->addWidget(removeMemberBtn);
    rosterBtns->addStretch();
    rosterBtns->addWidget(saveRosterBtn);
    rosterLayout->addLayout(rosterBtns);
    rightLayout->addWidget(rosterBox, 1);

    auto *splitter = new QSplitter(this);
    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes({240, 760});
    root->addWidget(splitter);

    connect(m_configList, &QListWidget::currentRowChanged, this,
            &OnDutyConfigPage::onConfigSelected);
    connect(newBtn, &QPushButton::clicked, this, &OnDutyConfigPage::onCreateConfig);
    connect(delBtn, &QPushButton::clicked, this, &OnDutyConfigPage::onDeleteConfig);
    connect(dupConfigBtn, &QPushButton::clicked, this,
            &OnDutyConfigPage::onDuplicateConfig);
    connect(m_nameEdit, &QLineEdit::editingFinished, this,
            &OnDutyConfigPage::onConfigMetaChanged);
    connect(m_enabledCheck, &QCheckBox::toggled, this,
            &OnDutyConfigPage::onConfigMetaChanged);
    connect(m_rosterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &OnDutyConfigPage::onRosterSelected);
    connect(newRosterBtn, &QPushButton::clicked, this, &OnDutyConfigPage::onNewRoster);
    connect(delRosterBtn, &QPushButton::clicked, this, &OnDutyConfigPage::onDeleteRoster);
    connect(dupRosterBtn, &QPushButton::clicked, this,
            &OnDutyConfigPage::onDuplicateRoster);
    connect(renameRosterBtn, &QPushButton::clicked, this,
            &OnDutyConfigPage::onRenameRoster);
    connect(importRosterBtn, &QPushButton::clicked, this,
            &OnDutyConfigPage::onImportFromUnified);
    connect(exportRosterBtn, &QPushButton::clicked, this,
            &OnDutyConfigPage::onExportToUnified);
    connect(addMemberBtn, &QPushButton::clicked, this, &OnDutyConfigPage::onAddMember);
    connect(removeMemberBtn, &QPushButton::clicked, this, &OnDutyConfigPage::onRemoveMembers);
    connect(saveRosterBtn, &QPushButton::clicked, this, &OnDutyConfigPage::onSaveRoster);
    connect(m_rosterTable, &rt::RosterTableWidget::cellEdited, this,
            [this](int, int) { onRosterTableEdited(); });
    connect(m_rosterTable, &rt::RosterTableWidget::batchEditFinished, this,
            [this](int) { onRosterTableEdited(); });

    refresh();
}

QString OnDutyConfigPage::selectedConfigId() const {
    const QListWidgetItem *item = m_configList->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void OnDutyConfigPage::refresh() {
    refreshConfigList();
    refreshRosterCombo();
    loadConfigFields();
    loadRosterEditor();
}

void OnDutyConfigPage::refreshConfigList() {
    m_updating = true;
    if (m_currentConfigId.isEmpty() || !m_store->config(m_currentConfigId)) {
        const QList<DutyConfig> all = m_store->configs();
        m_currentConfigId = all.isEmpty() ? QString() : all.first().id;
    }
    m_configList->clear();
    int selectRow = -1;
    const QList<DutyConfig> all = m_store->configs();
    for (int i = 0; i < all.size(); ++i) {
        const DutyConfig &c = all.at(i);
        auto *item = new QListWidgetItem(c.enabled ? c.name : QStringLiteral("%1（未启用）").arg(c.name));
        item->setData(Qt::UserRole, c.id);
        m_configList->addItem(item);
        if (c.id == m_currentConfigId)
            selectRow = i;
    }
    if (selectRow >= 0)
        m_configList->setCurrentRow(selectRow);
    m_updating = false;
}

void OnDutyConfigPage::refreshRosterCombo() {
    m_updating = true;
    const QString oldRosterId =
        m_rosterCombo->currentIndex() >= 0
            ? m_rosterCombo->currentData().toString()
            : QString();
    m_rosterCombo->clear();
    m_rosterCombo->addItem(QStringLiteral("（未选择名单）"), QString());
    const QList<rt::Roster> rosters = m_store->rosters();
    int restoreIndex = 0;
    for (int i = 0; i < rosters.size(); ++i) {
        const rt::Roster &r = rosters.at(i);
        m_rosterCombo->addItem(
            QStringLiteral("%1（%2人）").arg(r.name).arg(r.members.size()), r.id);
        if (r.id == oldRosterId)
            restoreIndex = i + 1;
    }
    m_rosterCombo->setCurrentIndex(restoreIndex);
    m_updating = false;
}

void OnDutyConfigPage::loadConfigFields() {
    const DutyConfig *c = m_store->config(m_currentConfigId);
    const bool has = c != nullptr;
    m_nameEdit->setEnabled(has);
    m_rosterCombo->setEnabled(has);
    m_enabledCheck->setEnabled(has);
    if (!has) {
        m_nameEdit->clear();
        m_enabledCheck->setChecked(false);
        return;
    }
    m_updating = true;
    m_nameEdit->setText(c->name);
    const int idx = m_rosterCombo->findData(c->rosterId);
    m_rosterCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    m_enabledCheck->setChecked(c->enabled);
    m_updating = false;
}

void OnDutyConfigPage::loadRosterEditor() {
    const DutyConfig *c = m_store->config(m_currentConfigId);
    const QString rosterId = c ? c->rosterId : QString();
    m_roster = m_store->roster(rosterId);
    m_loadingRoster = true;
    QSignalBlocker blocker(m_rosterTable);
    if (m_roster.id.isEmpty()) {
        m_rosterInfo->setText(
            QStringLiteral("当前配置未关联有效名单，请先选择或新建一份 OnDuty 独立名单，也可从统一名单导入。"));
        m_rosterTable->setRowCount(0);
        m_loadingRoster = false;
        return;
    }
    m_rosterInfo->setText(
        QStringLiteral("正在编辑 OnDuty 独立名单「%1」（%2 人）；修改会单独保存在本插件数据中，按住行上下拖动可调整次序。")
            .arg(m_roster.name).arg(m_roster.members.size()));
    rebuildRosterTable();
    m_loadingRoster = false;
}

void OnDutyConfigPage::rebuildRosterTable() {
    const bool prevLoading = m_loadingRoster;
    m_loadingRoster = true;
    QSignalBlocker blocker(m_rosterTable);
    m_rosterTable->setRowCount(0);
    for (const rt::RosterMember &m : m_roster.members) {
        const int row = m_rosterTable->appendRow();
        m_rosterTable->setRowId(row, m.id);
        m_rosterTable->setCellText(row, 0, m.zhName);
        m_rosterTable->setCellText(row, 1, m.enName);
    }
    updateOrderColumn();
    m_loadingRoster = prevLoading;
}

void OnDutyConfigPage::updateOrderColumn() {
    QSignalBlocker blocker(m_rosterTable);
    for (int row = 0; row < m_rosterTable->rowCount(); ++row) {
        if (!m_rosterTable->item(row, 2))
            m_rosterTable->setCellText(row, 2, QString::number(row + 1));
        QTableWidgetItem *item = m_rosterTable->item(row, 2);
        if (!item)
            continue;
        item->setText(QString::number(row + 1));
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        item->setTextAlignment(Qt::AlignCenter);
        item->setToolTip(QStringLiteral("按住行上下拖动可调整次序"));
    }
}

bool OnDutyConfigPage::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_rosterTable->horizontalHeader() ||
        watched == m_rosterTable->horizontalHeader()->viewport()) {
        if (event->type() == QEvent::MouseButtonDblClick) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (m_rosterTable->horizontalHeader()->logicalIndexAt(me->position().toPoint()) == 2)
                return true;
        }
        return QWidget::eventFilter(watched, event);
    }
    if (watched == m_rosterTable->viewport()) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton && !m_loadingRoster && !m_roster.id.isEmpty()) {
                const QModelIndex idx = m_rosterTable->indexAt(me->position().toPoint());
                if (idx.isValid()) {
                    m_dragPressRow = idx.row();
                    m_dragRow = idx.row();
                    m_dragPressPos = me->position().toPoint();
                    m_rowDragging = false;
                } else {
                    m_dragPressRow = -1;
                    m_rowDragging = false;
                }
            }
        } else if (event->type() == QEvent::MouseMove && m_dragPressRow >= 0) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (!(me->buttons() & Qt::LeftButton))
                return false;
            if (!m_rowDragging &&
                (me->position().toPoint() - m_dragPressPos).manhattanLength() >=
                    QApplication::startDragDistance()) {
                m_rowDragging = true;
                m_rosterTable->finishColumnEdit(true);
                m_rosterTable->viewport()->setCursor(Qt::ClosedHandCursor);
            }
            if (m_rowDragging) {
                const QModelIndex idx = m_rosterTable->indexAt(me->position().toPoint());
                if (idx.isValid() && idx.row() >= 0 && idx.row() != m_dragRow &&
                    idx.row() < m_roster.members.size()) {
                    m_roster.members.move(m_dragRow, idx.row());
                    m_dragRow = idx.row();
                    rebuildRosterTable();
                    m_rosterTable->setCurrentCell(m_dragRow, 0);
                }
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease && m_dragPressRow >= 0) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                const bool wasDragging = m_rowDragging;
                m_dragPressRow = -1;
                m_dragRow = -1;
                m_rowDragging = false;
                m_rosterTable->viewport()->unsetCursor();
                if (wasDragging) {
                    saveRosterFromTable();
                    m_rosterInfo->setText(
                        QStringLiteral("正在编辑 OnDuty 独立名单「%1」（%2 人）；已更新次序并保存。")
                            .arg(m_roster.name).arg(m_roster.members.size()));
                    return true;
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void OnDutyConfigPage::onConfigSelected(int row) {
    if (m_updating || row < 0)
        return;
    m_currentConfigId = m_configList->item(row)->data(Qt::UserRole).toString();
    loadConfigFields();
    loadRosterEditor();
}

void OnDutyConfigPage::onCreateConfig() {
    const QString id = m_store->addConfig();
    m_currentConfigId = id;
    refresh();
}

void OnDutyConfigPage::onDeleteConfig() {
    const DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c)
        return;
    if (QMessageBox::question(this, QStringLiteral("删除值日配置"),
                              QStringLiteral("确定删除配置「%1」及其全部值日内容吗？").arg(c->name))
        != QMessageBox::Yes)
        return;
    const QString deleted = m_currentConfigId;
    m_currentConfigId.clear();
    m_store->removeConfig(deleted);
    refresh();
}

void OnDutyConfigPage::onDuplicateConfig() {
    if (!m_store->config(m_currentConfigId))
        return;
    const QString newId = m_store->duplicateConfig(m_currentConfigId);
    if (newId.isEmpty())
        return;
    m_currentConfigId = newId;
    refresh();
}

void OnDutyConfigPage::onConfigMetaChanged() {
    if (m_updating)
        return;
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c)
        return;
    const QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty())
        return;
    const QString rosterId = m_rosterCombo->currentData().toString();
    const bool enabled = m_enabledCheck->isChecked();
    if (c->name == name && c->rosterId == rosterId && c->enabled == enabled)
        return;
    c->name = name;
    c->rosterId = rosterId;
    c->enabled = enabled;
    m_store->commit();
}

void OnDutyConfigPage::onRosterSelected(int index) {
    if (m_updating || index < 0)
        return;
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c)
        return;
    const QString rosterId = m_rosterCombo->currentData().toString();
    if (c->rosterId == rosterId)
        return;
    c->rosterId = rosterId;
    m_store->commit();
}

void OnDutyConfigPage::onNewRoster() {
    rt::Roster roster;
    roster.id = m_store->newRosterId();
    roster.name = QStringLiteral("值日名单 %1").arg(m_store->rosters().size() + 1);
    m_store->addRoster(roster);
    if (DutyConfig *c = m_store->config(m_currentConfigId)) {
        c->rosterId = roster.id;
        m_store->commit();
    } else {
        refresh();
    }
    emit rosterEdited();
}

void OnDutyConfigPage::onDeleteRoster() {
    if (m_roster.id.isEmpty())
        return;
    if (QMessageBox::question(this, QStringLiteral("删除名单"),
                              QStringLiteral("确定删除 OnDuty 独立名单「%1」吗？").arg(m_roster.name))
        != QMessageBox::Yes)
        return;
    m_store->removeRoster(m_roster.id);
    emit rosterEdited();
}

void OnDutyConfigPage::onDuplicateRoster() {
    if (m_roster.id.isEmpty())
        return;
    const QString newId = m_store->duplicateRoster(m_roster.id);
    if (newId.isEmpty())
        return;
    if (DutyConfig *c = m_store->config(m_currentConfigId)) {
        c->rosterId = newId;
        m_store->commit();
    } else {
        refresh();
    }
    emit rosterEdited();
}

void OnDutyConfigPage::onRenameRoster() {
    if (m_roster.id.isEmpty())
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(
                             this, QStringLiteral("重命名名单"),
                             QStringLiteral("请输入新的名单名称："), QLineEdit::Normal,
                             m_roster.name, &ok)
                             .trimmed();
    if (!ok || name.isEmpty() || name == m_roster.name)
        return;
    m_roster.name = name;
    m_store->saveRoster(m_roster);
    refresh();
    emit rosterEdited();
}

void OnDutyConfigPage::onImportFromUnified() {
    QList<rt::Roster> unified;
    if (!rt::RosterStore::loadAll(unified) || unified.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("从统一名单导入"),
                                 QStringLiteral("统一名单为空或尚未创建，请先在「名单」插件中维护。"));
        return;
    }
    QStringList names;
    for (const rt::Roster &r : unified)
        names.append(r.name.isEmpty() ? r.id : r.name);
    bool ok = false;
    const QString choice = QInputDialog::getItem(
        this, QStringLiteral("从统一名单导入"), QStringLiteral("选择要导入的统一名单："),
        names, 0, false, &ok);
    if (!ok || choice.isEmpty())
        return;
    const int index = names.indexOf(choice);
    if (index < 0)
        return;
    const rt::Roster &source = unified.at(index);

    rt::Roster local;
    local.id = m_store->newRosterId();
    QString base = source.name.isEmpty() ? QStringLiteral("导入名单") : source.name;
    QString name = base;
    int suffix = 2;
    const QList<rt::Roster> existing = m_store->rosters();
    for (;;) {
        bool conflict = false;
        for (const rt::Roster &r : existing) {
            if (r.name == name) {
                conflict = true;
                break;
            }
        }
        if (!conflict)
            break;
        name = QStringLiteral("%1 (%2)").arg(base).arg(suffix++);
    }
    local.name = name;
    for (const rt::RosterMember &m : source.members) {
        rt::RosterMember copy;
        copy.id = m_store->newMemberId(local);
        copy.zhName = m.zhName;
        copy.enName = m.enName;
        local.members.append(copy);
    }
    m_store->addRoster(local);
    if (DutyConfig *c = m_store->config(m_currentConfigId)) {
        c->rosterId = local.id;
        m_store->commit();
    } else {
        refresh();
    }
    emit rosterEdited();
    QMessageBox::information(this, QStringLiteral("从统一名单导入"),
                             QStringLiteral("已导入为 OnDuty 独立名单「%1」（%2 人）。")
                                 .arg(local.name).arg(local.members.size()));
}

void OnDutyConfigPage::onExportToUnified() {
    if (m_roster.id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导出到统一名单"),
                                 QStringLiteral("当前配置没有可导出的名单。"));
        return;
    }
    QList<rt::Roster> unified;
    rt::RosterStore::loadAll(unified);
    QStringList options;
    for (const rt::Roster &r : unified)
        options.append(r.name.isEmpty() ? r.id : r.name);
    const QString newOption = QStringLiteral("新建统一名单...");
    options.append(newOption);
    bool ok = false;
    const QString targetName = QInputDialog::getItem(
        this, QStringLiteral("导出到统一名单"), QStringLiteral("请选择目标统一名单："),
        options, 0, false, &ok);
    if (!ok || targetName.isEmpty())
        return;

    rt::Roster target;
    bool isNew = false;
    if (targetName == newOption) {
        const QString name = QInputDialog::getText(
            this, QStringLiteral("新建统一名单"), QStringLiteral("统一名单名称："),
            QLineEdit::Normal, m_roster.name, &ok);
        if (!ok || name.trimmed().isEmpty())
            return;
        target.id = rt::RosterStore::newRosterId(unified);
        target.name = name.trimmed();
        isNew = true;
    } else {
        for (const rt::Roster &r : unified) {
            if ((r.name.isEmpty() ? r.id : r.name) == targetName) {
                target = r;
                break;
            }
        }
        if (target.id.isEmpty())
            return;
    }

    for (const rt::RosterMember &local : m_roster.members) {
        rt::RosterMember *hit = nullptr;
        for (rt::RosterMember &m : target.members) {
            if (!local.enName.trimmed().isEmpty() &&
                m.enName.trimmed() == local.enName.trimmed()) {
                hit = &m;
                break;
            }
            if (!local.zhName.trimmed().isEmpty() &&
                m.zhName.trimmed() == local.zhName.trimmed()) {
                hit = &m;
                break;
            }
        }
        if (hit) {
            if (!local.zhName.trimmed().isEmpty())
                hit->zhName = local.zhName.trimmed();
            if (!local.enName.trimmed().isEmpty())
                hit->enName = local.enName.trimmed();
        } else {
            rt::RosterMember m;
            m.id = rt::RosterStore::newMemberId(target);
            m.zhName = local.zhName.trimmed();
            m.enName = local.enName.trimmed();
            target.members.append(m);
        }
    }
    if (isNew) {
        unified.append(target);
    } else {
        for (int i = 0; i < unified.size(); ++i) {
            if (unified.at(i).id == target.id) {
                unified[i] = target;
                break;
            }
        }
    }
    if (!rt::RosterStore::saveAll(unified)) {
        QMessageBox::warning(this, QStringLiteral("导出到统一名单"),
                             QStringLiteral("无法写入统一名单文件：%1")
                                 .arg(rt::RosterStore::sharedRostersFilePath()));
        return;
    }
    QMessageBox::information(this, QStringLiteral("导出到统一名单"),
                             QStringLiteral("已将 OnDuty 独立名单「%1」导出到统一名单「%2」。")
                                 .arg(m_roster.name, target.name));
}

void OnDutyConfigPage::onAddMember() {
    if (m_roster.id.isEmpty())
        return;
    m_rosterTable->finishColumnEdit(true);
    const int row = m_rosterTable->appendRow();
    m_rosterTable->setCellText(row, 0, QStringLiteral("新成员"));
    m_rosterTable->setRowId(row, QString());
    updateOrderColumn();
    m_rosterTable->setCurrentCell(row, 0);
    saveRosterFromTable();
}

void OnDutyConfigPage::onRemoveMembers() {
    if (m_roster.id.isEmpty())
        return;
    QList<int> rows;
    for (const QModelIndex &idx : m_rosterTable->selectionModel()->selectedIndexes())
        if (!rows.contains(idx.row()))
            rows.append(idx.row());
    if (rows.isEmpty() && m_rosterTable->currentRow() >= 0)
        rows.append(m_rosterTable->currentRow());
    if (rows.isEmpty())
        return;
    std::sort(rows.begin(), rows.end(), std::greater<int>());
    for (int row : rows)
        m_rosterTable->removeRow(row);
    updateOrderColumn();
    saveRosterFromTable();
}

void OnDutyConfigPage::onSaveRoster() {
    m_rosterTable->finishColumnEdit(true);
    saveRosterFromTable();
}

void OnDutyConfigPage::onRosterTableEdited() {
    if (m_loadingRoster)
        return;
    saveRosterFromTable();
}

void OnDutyConfigPage::saveRosterFromTable() {
    if (m_roster.id.isEmpty())
        return;
    QList<rt::RosterMember> updated;
    for (int row = 0; row < m_rosterTable->rowCount(); ++row) {
        const QString name = m_rosterTable->cellText(row, 0).trimmed();
        const QString en = m_rosterTable->cellText(row, 1).trimmed();
        if (name.isEmpty() && en.isEmpty())
            continue;
        const QString id = m_rosterTable->rowId(row);
        rt::RosterMember member;
        if (const rt::RosterMember *old = rt::findMember(m_roster, id))
            member = *old;
        else
            member.id = m_store->newMemberId(m_roster);
        member.zhName = name;
        member.enName = en;
        updated.append(member);
        if (id.isEmpty())
            m_rosterTable->setRowId(row, member.id);
    }
    m_roster.members = updated;
    m_store->saveRoster(m_roster);
    updateOrderColumn();
    m_rosterInfo->setText(
        QStringLiteral("正在编辑 OnDuty 独立名单「%1」（%2 人）；修改会单独保存在本插件数据中，按住行上下拖动可调整次序。")
            .arg(m_roster.name).arg(m_roster.members.size()));
    emit rosterEdited();
}
