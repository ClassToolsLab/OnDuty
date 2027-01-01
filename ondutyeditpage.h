/**
 * @file ondutyeditpage.h
 * @brief 值日编辑页：日历工作区选择、批量编辑、查找替换与成员值日统计。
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
#ifndef ONDUTYEDITPAGE_H
#define ONDUTYEDITPAGE_H

#include "RosterCore/RosterDomain.h"

#include <QDate>
#include <QMap>
#include <QSet>
#include <QStringList>
#include <QWidget>

class OnDutyStore;
class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTableWidget;

class OnDutyEditPage : public QWidget {
    Q_OBJECT
public:
    explicit OnDutyEditPage(OnDutyStore *store, QWidget *parent = nullptr);
    void refresh();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void applyRangeSelection(const QDate &anchor, const QDate &end);
    QDate dateAtCell(int row, int col) const;
    bool cellForDate(const QDate &date, int *row, int *col) const;
    QString keyOf(const QDate &date) const { return date.toString(Qt::ISODate); }
    QList<QDate> workspaceDates() const;
    QList<QDate> validWorkspaceDates() const;
    QList<QDate> selectedDatesSorted() const;
    bool inWorkspace(const QDate &date) const;
    QString currentConfigId() const;

    void rebuildConfigCombo();
    void rebuildCalendar();
    void updateCalendarAppearance();
    void updateRosterList();
    void updateStepUi();
    void updatePropertyPanel();
    void updateWorkspaceLabels();
    void loadCurrentRoster();

    void onConfigChanged(int index);
    void onCellClicked(int row, int col);
    void onCellDoubleClicked(int row, int col);
    void onApplyDisplayRange();
    void onEnterEdit();
    void onPrevStep();
    void onNextStep();
    void onClearWorkspace();
    void onShiftContent(bool forward);
    void onDisableSelected();
    void onClearSelectedContent();
    void onFillRoster();
    void applyBatchNote(int mode);
    void onFindNext();
    void onReplaceAll();
    void onExportSelected();
    void onImportSelected();
    void onMembersEditingFinished();
    void onNoteEditingFinished();
    void onStateComboChanged();
    void onClearSelection();

    void setStep(int step);

    OnDutyStore *m_store = nullptr;
    QComboBox *m_configCombo = nullptr;
    QDateEdit *m_startEdit = nullptr;
    QDateEdit *m_endEdit = nullptr;
    QPushButton *m_applyRangeBtn = nullptr;
    QPushButton *m_enterEditBtn = nullptr;
    QTableWidget *m_calendar = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_stepLabel = nullptr;
    QPushButton *m_prevBtn = nullptr;
    QPushButton *m_nextBtn = nullptr;
    QStackedWidget *m_stepStack = nullptr;
    QWidget *m_step1Panel = nullptr;
    QWidget *m_step2Panel = nullptr;
    QWidget *m_step3Panel = nullptr;

    QLabel *m_wsStartLabel = nullptr;
    QLabel *m_wsEndLabel = nullptr;
    QPushButton *m_clearWorkspaceBtn = nullptr;
    QLabel *m_selectedCountLabel = nullptr;
    QPushButton *m_clearSelectionBtn = nullptr;

    QPushButton *m_shiftBackBtn = nullptr;
    QPushButton *m_shiftForwardBtn = nullptr;
    QPushButton *m_disableBtn = nullptr;
    QPushButton *m_clearContentBtn = nullptr;
    QCheckBox *m_loopCheck = nullptr;
    QSpinBox *m_periodSpin = nullptr;
    QSpinBox *m_perDaySpin = nullptr;
    QPushButton *m_fillBtn = nullptr;
    QLineEdit *m_batchNoteEdit = nullptr;
    QPushButton *m_batchSetNoteBtn = nullptr;
    QPushButton *m_batchAppendNoteBtn = nullptr;
    QPushButton *m_batchClearNoteBtn = nullptr;
    QLineEdit *m_findEdit = nullptr;
    QLineEdit *m_replaceEdit = nullptr;
    QComboBox *m_findScopeCombo = nullptr;
    QPushButton *m_findNextBtn = nullptr;
    QPushButton *m_replaceAllBtn = nullptr;
    QDate m_lastFindDate;
    QPushButton *m_exportBtn = nullptr;
    QPushButton *m_importBtn = nullptr;

    QLabel *m_propDateLabel = nullptr;
    QLineEdit *m_propMembersEdit = nullptr;
    QComboBox *m_propStateCombo = nullptr;
    QLineEdit *m_noteEdit = nullptr;

    QLabel *m_rosterTitle = nullptr;
    QListWidget *m_rosterList = nullptr;

    QString m_currentConfigId;
    QDate m_displayStart;
    QDate m_displayEnd;
    QDate m_workspaceStart;
    QDate m_workspaceEnd;
    QDate m_currentDate;
    QSet<QString> m_selectedKeys;
    QSet<QString> m_dragBaseSelection;
    QString m_highlightPersonId;
    QDate m_dragAnchor;
    bool m_mousePressed = false;
    bool m_dragRange = false;
    rt::Roster m_roster;
    int m_step = 0;
    bool m_updating = false;
};

#endif // ONDUTYEDITPAGE_H
