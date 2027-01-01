/**
 * @file ondutyconfigpage.h
 * @brief 值日配置页：管理值日配置与 OnDuty 独立名单。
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
#ifndef ONDUTYCONFIGPAGE_H
#define ONDUTYCONFIGPAGE_H

#include "RosterCore/RosterDomain.h"

#include <QPoint>
#include <QWidget>

class OnDutyStore;
class QCheckBox;
class QComboBox;
class QEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace rt {
class RosterTableWidget;
}

class OnDutyConfigPage : public QWidget {
    Q_OBJECT
public:
    explicit OnDutyConfigPage(OnDutyStore *store, QWidget *parent = nullptr);
    void refresh();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void rosterEdited();

private slots:
    void onConfigSelected(int row);
    void onCreateConfig();
    void onDeleteConfig();
    void onDuplicateConfig();
    void onConfigMetaChanged();
    void onRosterSelected(int index);
    void onNewRoster();
    void onDeleteRoster();
    void onDuplicateRoster();
    void onRenameRoster();
    void onImportFromUnified();
    void onExportToUnified();
    void onAddMember();
    void onRemoveMembers();
    void onSaveRoster();
    void onRosterTableEdited();

private:
    void refreshConfigList();
    void refreshRosterCombo();
    void loadConfigFields();
    void loadRosterEditor();
    void rebuildRosterTable();
    void updateOrderColumn();
    void saveRosterFromTable();
    QString selectedConfigId() const;

    OnDutyStore *m_store = nullptr;
    QListWidget *m_configList = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_rosterCombo = nullptr;
    QCheckBox *m_enabledCheck = nullptr;
    QLabel *m_rosterInfo = nullptr;
    rt::RosterTableWidget *m_rosterTable = nullptr;
    QString m_currentConfigId;
    rt::Roster m_roster;
    bool m_updating = false;
    bool m_loadingRoster = false;
    int m_dragPressRow = -1;
    int m_dragRow = -1;
    QPoint m_dragPressPos;
    bool m_rowDragging = false;
};

#endif // ONDUTYCONFIGPAGE_H
