/**
 * @file ondutyeditpage.cpp
 * @brief 值日编辑页实现：日历绘制、框选、平移、填充、查找替换与直接编辑。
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
#include "ondutyeditpage.h"

#include "ondutystore.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace {
QString weekdayName(const QDate &date) {
    static const QStringList names = {
        QStringLiteral("星期一"), QStringLiteral("星期二"), QStringLiteral("星期三"),
        QStringLiteral("星期四"), QStringLiteral("星期五"), QStringLiteral("星期六"),
        QStringLiteral("星期日")};
    return names.value(date.dayOfWeek() - 1);
}

QString formatDate(const QDate &date) {
    if (!date.isValid())
        return QStringLiteral("未选择");
    return QStringLiteral("%1 %2").arg(date.toString(QStringLiteral("yyyy-MM-dd")),
                                     weekdayName(date));
}

} // namespace

OnDutyEditPage::OnDutyEditPage(OnDutyStore *store, QWidget *parent)
    : QWidget(parent), m_store(store) {
    const QDate today = QDate::currentDate();
    const QDate thisMonday = today.addDays(-(today.dayOfWeek() - 1));
    m_displayStart = thisMonday.addDays(-28);
    m_displayEnd = m_displayStart.addDays(8 * 7 - 1);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(10);

    // 顶部：配置、显示范围与进入编辑。
    auto *topBar = new QHBoxLayout;
    topBar->addWidget(new QLabel(QStringLiteral("值日配置："), this));
    m_configCombo = new QComboBox(this);
    m_configCombo->setMinimumWidth(180);
    topBar->addWidget(m_configCombo);
    topBar->addSpacing(12);
    topBar->addWidget(new QLabel(QStringLiteral("开始（周一）："), this));
    m_startEdit = new QDateEdit(this);
    m_startEdit->setCalendarPopup(true);
    m_startEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    topBar->addWidget(m_startEdit);
    topBar->addWidget(new QLabel(QStringLiteral("结束（周日）："), this));
    m_endEdit = new QDateEdit(this);
    m_endEdit->setCalendarPopup(true);
    m_endEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    topBar->addWidget(m_endEdit);
    m_applyRangeBtn = new QPushButton(QStringLiteral("应用显示范围"), this);
    topBar->addWidget(m_applyRangeBtn);
    topBar->addStretch();
    m_enterEditBtn = new QPushButton(QStringLiteral("进入编辑"), this);
    topBar->addWidget(m_enterEditBtn);
    root->addLayout(topBar);

    auto *legend = new QLabel(
        QStringLiteral(
            "图例：<span style='background-color:#E6F2FB'>&nbsp;工作区&nbsp;</span> "
            "<span style='background-color:#CBEBD5'>&nbsp;已选择&nbsp;</span> "
            "<span style='background-color:#FFE4B5'>&nbsp;当前格&nbsp;</span> "
            "<span style='background-color:#FFF3B0'>&nbsp;成员值日&nbsp;</span> "
            "<span style='background-color:#E2E4E8'>&nbsp;禁用&nbsp;</span>"),
        this);
    legend->setTextFormat(Qt::RichText);
    legend->setStyleSheet(QStringLiteral("color: #666;"));
    root->addWidget(legend);

    // 主体三栏：左日历、中步骤、右名单。
    auto *splitter = new QSplitter(this);

    m_calendar = new QTableWidget(splitter);
    m_calendar->setColumnCount(7);
    m_calendar->setHorizontalHeaderLabels({QStringLiteral("星期一"), QStringLiteral("星期二"),
                                           QStringLiteral("星期三"), QStringLiteral("星期四"),
                                           QStringLiteral("星期五"), QStringLiteral("星期六"),
                                           QStringLiteral("星期日")});
    m_calendar->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_calendar->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_calendar->verticalHeader()->setMinimumSectionSize(14);
    m_calendar->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_calendar->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_calendar->setSelectionMode(QAbstractItemView::NoSelection);
    m_calendar->setTextElideMode(Qt::ElideRight);
    m_calendar->setStyleSheet(QStringLiteral("QTableWidget::item { padding: 1px; }"));
    m_calendar->setWordWrap(true);
    m_calendar->viewport()->installEventFilter(this);
    splitter->addWidget(m_calendar);

    auto *middle = new QWidget(splitter);
    auto *middleLayout = new QVBoxLayout(middle);
    middleLayout->setContentsMargins(8, 0, 8, 0);
    middleLayout->setSpacing(8);

    m_stepLabel = new QLabel(QStringLiteral("非编辑模式：单击右侧名单成员可高亮其值日日期并查看值日次数。"), middle);
    QFont stepFont = m_stepLabel->font();
    stepFont.setBold(true);
    m_stepLabel->setFont(stepFont);
    m_stepLabel->setWordWrap(true);
    middleLayout->addWidget(m_stepLabel);

    m_stepStack = new QStackedWidget(middle);

    // 第一步：工作区。
    m_step1Panel = new QWidget(middle);
    auto *s1 = new QVBoxLayout(m_step1Panel);
    s1->setContentsMargins(0, 0, 0, 0);
    auto *s1Tip = new QLabel(QStringLiteral("第一步：选择工作区。单击日历中的开始日期，再单击结束日期，形成连续日期范围；再次单击可重新选择。"), m_step1Panel);
    s1Tip->setWordWrap(true);
    s1->addWidget(s1Tip);
    m_wsStartLabel = new QLabel(m_step1Panel);
    m_wsEndLabel = new QLabel(m_step1Panel);
    s1->addWidget(m_wsStartLabel);
    s1->addWidget(m_wsEndLabel);
    m_clearWorkspaceBtn = new QPushButton(QStringLiteral("清除工作区"), m_step1Panel);
    s1->addWidget(m_clearWorkspaceBtn, 0, Qt::AlignLeft);
    s1->addStretch();

    // 第二步：选择范围。
    m_step2Panel = new QWidget(middle);
    auto *s2 = new QVBoxLayout(m_step2Panel);
    s2->setContentsMargins(0, 0, 0, 0);
    auto *s2Tip = new QLabel(QStringLiteral("第二步：选择范围。单击格子查看属性，双击格子切换选择；也可在起始格子按住鼠标左键拖动到结束格子快捷框选（仅工作区内有效，框选为反选 toggle：范围外已有选择保留、范围内格子按原状态反转）；选中后可进入下一步批量操作。"), m_step2Panel);
    s2Tip->setWordWrap(true);
    s2->addWidget(s2Tip);
    m_selectedCountLabel = new QLabel(m_step2Panel);
    s2->addWidget(m_selectedCountLabel);
    m_clearSelectionBtn = new QPushButton(QStringLiteral("清除选择"), m_step2Panel);
    s2->addWidget(m_clearSelectionBtn, 0, Qt::AlignLeft);
    s2->addStretch();

    // 第三步：编辑操作。
    m_step3Panel = new QWidget(middle);
    auto *s3 = new QVBoxLayout(m_step3Panel);
    s3->setContentsMargins(0, 0, 0, 0);
    s3->setSpacing(8);
    auto *s3Tip = new QLabel(QStringLiteral("第三步：编辑操作。以下操作作用于选中的格子（整体平移使用所选范围，所选范围会一起平移）；确认无误后点击右下角「完成」退出编辑，也可随时点击右上角「退出编辑」直接退出。"), m_step3Panel);
    s3Tip->setWordWrap(true);
    s3->addWidget(s3Tip);
    auto *step3Info = new QLabel(m_step3Panel);
    step3Info->setObjectName(QStringLiteral("step3Info"));
    step3Info->setWordWrap(true);
    step3Info->setStyleSheet(QStringLiteral("color: #444;"));
    s3->addWidget(step3Info);

    auto *opBox = new QGroupBox(QStringLiteral("内容操作"), m_step3Panel);
    auto *opGrid = new QGridLayout(opBox);
    m_shiftBackBtn = new QPushButton(QStringLiteral("整体向前平移"), opBox);
    m_shiftBackBtn->setToolTip(QStringLiteral("将所选范围的值日内容整体向更早日期移动一个可用日期（跳过禁用日期），所选范围随之平移；仅超出工作区时提示"));
    m_shiftForwardBtn = new QPushButton(QStringLiteral("整体向后平移"), opBox);
    m_shiftForwardBtn->setToolTip(QStringLiteral("将所选范围的值日内容整体向更晚日期移动一个可用日期（跳过禁用日期），所选范围随之平移；仅超出工作区时提示"));
    m_disableBtn = new QPushButton(QStringLiteral("禁用选中"), opBox);
    m_clearContentBtn = new QPushButton(QStringLiteral("清除选中内容"), opBox);
    opGrid->addWidget(m_shiftBackBtn, 0, 0);
    opGrid->addWidget(m_shiftForwardBtn, 0, 1);
    opGrid->addWidget(m_disableBtn, 0, 2);
    opGrid->addWidget(m_clearContentBtn, 0, 3);
    s3->addWidget(opBox);

    auto *fillBox = new QGroupBox(QStringLiteral("按名单顺序填充"), m_step3Panel);
    auto *fillLayout = new QVBoxLayout(fillBox);
    auto *fillRow1 = new QHBoxLayout;
    fillRow1->addWidget(new QLabel(QStringLiteral("周期天数："), fillBox));
    m_periodSpin = new QSpinBox(fillBox);
    m_periodSpin->setRange(1, 30);
    m_periodSpin->setValue(1);
    fillRow1->addWidget(m_periodSpin);
    fillRow1->addWidget(new QLabel(QStringLiteral("每天人数："), fillBox));
    m_perDaySpin = new QSpinBox(fillBox);
    m_perDaySpin->setRange(1, 50);
    m_perDaySpin->setValue(1);
    fillRow1->addWidget(m_perDaySpin);
    fillRow1->addStretch();
    fillLayout->addLayout(fillRow1);
    auto *fillRow2 = new QHBoxLayout;
    m_loopCheck = new QCheckBox(QStringLiteral("循环填入"), fillBox);
    m_loopCheck->setChecked(true);
    fillRow2->addWidget(m_loopCheck);
    m_fillBtn = new QPushButton(QStringLiteral("按名单顺序填入所选范围"), fillBox);
    fillRow2->addWidget(m_fillBtn);
    fillRow2->addStretch();
    fillLayout->addLayout(fillRow2);
    s3->addWidget(fillBox);

    auto *batchNoteBox = new QGroupBox(QStringLiteral("批量编辑附加消息"), m_step3Panel);
    auto *batchNoteLayout = new QVBoxLayout(batchNoteBox);
    auto *batchNoteRow1 = new QHBoxLayout;
    batchNoteRow1->addWidget(new QLabel(QStringLiteral("附加消息："), batchNoteBox));
    m_batchNoteEdit = new QLineEdit(batchNoteBox);
    m_batchNoteEdit->setPlaceholderText(QStringLiteral("输入要批量设置的附加消息；留空替换或清除可移除"));
    m_batchNoteEdit->setClearButtonEnabled(true);
    batchNoteRow1->addWidget(m_batchNoteEdit, 1);
    batchNoteLayout->addLayout(batchNoteRow1);
    auto *batchNoteRow2 = new QHBoxLayout;
    m_batchSetNoteBtn = new QPushButton(QStringLiteral("替换"), batchNoteBox);
    m_batchSetNoteBtn->setToolTip(QStringLiteral("将所选日期的附加消息替换为输入内容；输入为空则清除附加消息"));
    m_batchAppendNoteBtn = new QPushButton(QStringLiteral("追加"), batchNoteBox);
    m_batchAppendNoteBtn->setToolTip(QStringLiteral("在所选日期原有附加消息后追加输入内容，使用“；”分隔"));
    m_batchClearNoteBtn = new QPushButton(QStringLiteral("清除"), batchNoteBox);
    m_batchClearNoteBtn->setToolTip(QStringLiteral("清除所选日期的附加消息"));
    batchNoteRow2->addWidget(m_batchSetNoteBtn);
    batchNoteRow2->addWidget(m_batchAppendNoteBtn);
    batchNoteRow2->addWidget(m_batchClearNoteBtn);
    batchNoteRow2->addStretch();
    batchNoteLayout->addLayout(batchNoteRow2);
    auto *batchNoteTip = new QLabel(QStringLiteral("作用于第三步所选范围，跳过已禁用日期；追加时使用“；”与原有内容连接。"), batchNoteBox);
    batchNoteTip->setWordWrap(true);
    batchNoteTip->setStyleSheet(QStringLiteral("color: #666;"));
    batchNoteLayout->addWidget(batchNoteTip);
    s3->addWidget(batchNoteBox);

    auto *findBox = new QGroupBox(QStringLiteral("查找 / 替换"), m_step3Panel);
    auto *findLayout = new QVBoxLayout(findBox);
    auto *findRow1 = new QHBoxLayout;
    findRow1->addWidget(new QLabel(QStringLiteral("查找："), findBox));
    m_findEdit = new QLineEdit(findBox);
    m_findEdit->setPlaceholderText(QStringLiteral("成员姓名、缩写或文本"));
    m_findEdit->setClearButtonEnabled(true);
    findRow1->addWidget(m_findEdit, 1);
    findRow1->addWidget(new QLabel(QStringLiteral("替换为："), findBox));
    m_replaceEdit = new QLineEdit(findBox);
    m_replaceEdit->setPlaceholderText(QStringLiteral("留空表示移除匹配内容"));
    m_replaceEdit->setClearButtonEnabled(true);
    findRow1->addWidget(m_replaceEdit, 1);
    findLayout->addLayout(findRow1);
    auto *findRow2 = new QHBoxLayout;
    findRow2->addWidget(new QLabel(QStringLiteral("范围："), findBox));
    m_findScopeCombo = new QComboBox(findBox);
    m_findScopeCombo->addItem(QStringLiteral("所选范围"));
    m_findScopeCombo->addItem(QStringLiteral("工作区"));
    findRow2->addWidget(m_findScopeCombo);
    m_findNextBtn = new QPushButton(QStringLiteral("查找下一个"), findBox);
    m_replaceAllBtn = new QPushButton(QStringLiteral("全部替换"), findBox);
    findRow2->addWidget(m_findNextBtn);
    findRow2->addWidget(m_replaceAllBtn);
    findRow2->addStretch();
    findLayout->addLayout(findRow2);
    auto *findTip = new QLabel(
        QStringLiteral("查找/替换作用于非禁用日期的成员姓名与附加内容；成员支持输入姓名或缩写并自动转换。替换为空可移除匹配内容。"),
        findBox);
    findTip->setWordWrap(true);
    findTip->setStyleSheet(QStringLiteral("color: #666;"));
    findLayout->addWidget(findTip);
    s3->addWidget(findBox);

    auto *ioBox = new QGroupBox(QStringLiteral("导入 / 导出选中内容"), m_step3Panel);
    auto *ioLayout = new QHBoxLayout(ioBox);
    m_exportBtn = new QPushButton(QStringLiteral("导出选中内容"), ioBox);
    m_importBtn = new QPushButton(QStringLiteral("导入到选中内容"), ioBox);
    ioLayout->addWidget(m_exportBtn);
    ioLayout->addWidget(m_importBtn);
    ioLayout->addStretch();
    s3->addWidget(ioBox);
    s3->addStretch();

    // 非编辑模式的查看与统计面板。
    auto *overviewPanel = new QWidget(middle);
    auto *ovLayout = new QVBoxLayout(overviewPanel);
    ovLayout->setContentsMargins(0, 0, 0, 0);
    ovLayout->setSpacing(8);
    auto *ovTitle = new QLabel(QStringLiteral("查看与统计"), overviewPanel);
    QFont ovFont = ovTitle->font();
    ovFont.setBold(true);
    ovTitle->setFont(ovFont);
    ovLayout->addWidget(ovTitle);
    auto *ovStats = new QLabel(overviewPanel);
    ovStats->setObjectName(QStringLiteral("overviewStats"));
    ovStats->setWordWrap(true);
    ovStats->setTextFormat(Qt::RichText);
    ovLayout->addWidget(ovStats);
    auto *ovPerson = new QLabel(overviewPanel);
    ovPerson->setObjectName(QStringLiteral("overviewPerson"));
    ovPerson->setWordWrap(true);
    ovPerson->setTextFormat(Qt::RichText);
    ovLayout->addWidget(ovPerson);
    auto *ovTip = new QLabel(
        QStringLiteral("提示：单击日历格子可查看并直接编辑该日属性；在右侧名单单击成员可高亮其值日日期并统计次数（编辑模式下同样可用）。点击右上角「进入编辑」开始分步排班，任意步骤都可点击「退出编辑」随时退出。"),
        overviewPanel);
    ovTip->setWordWrap(true);
    ovTip->setStyleSheet(QStringLiteral("color: #666;"));
    ovLayout->addWidget(ovTip);
    ovLayout->addStretch();

    m_stepStack->addWidget(m_step1Panel);
    m_stepStack->addWidget(m_step2Panel);
    m_stepStack->addWidget(m_step3Panel);
    m_stepStack->addWidget(overviewPanel);
    middleLayout->addWidget(m_stepStack, 1);

    splitter->addWidget(middle);

    auto *right = new QWidget(splitter);
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(8, 0, 0, 0);
    m_rosterTitle = new QLabel(QStringLiteral("名单成员与值日次数"), right);
    QFont rosterFont = m_rosterTitle->font();
    rosterFont.setBold(true);
    m_rosterTitle->setFont(rosterFont);
    rightLayout->addWidget(m_rosterTitle);
    auto *rightTip = new QLabel(QStringLiteral("单击成员可高亮其值日日期并统计次数（编辑模式下同样可用）；次数按当前显示范围统计。"), right);
    rightTip->setWordWrap(true);
    rightTip->setStyleSheet(QStringLiteral("color: #666;"));
    rightLayout->addWidget(rightTip);
    m_rosterList = new QListWidget(right);
    rightLayout->addWidget(m_rosterList, 1);

    // 格子属性面板：位于名单下方，固定高度；任何模式下均可直接编辑，编辑完成即自动保存。
    auto *propBox = new QGroupBox(QStringLiteral("当前格子属性"), right);
    propBox->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    propBox->setFixedHeight(168);
    auto *propLayout = new QVBoxLayout(propBox);
    m_propDateLabel = new QLabel(propBox);
    propLayout->addWidget(m_propDateLabel);

    auto *stateRow = new QHBoxLayout;
    stateRow->addWidget(new QLabel(QStringLiteral("状态："), propBox));
    m_propStateCombo = new QComboBox(propBox);
    m_propStateCombo->addItem(QStringLiteral("正常"), false);
    m_propStateCombo->addItem(QStringLiteral("禁用"), true);
    stateRow->addWidget(m_propStateCombo, 1);
    propLayout->addLayout(stateRow);

    auto *membersRow = new QHBoxLayout;
    membersRow->addWidget(new QLabel(QStringLiteral("成员："), propBox));
    m_propMembersEdit = new QLineEdit(propBox);
    m_propMembersEdit->setPlaceholderText(QStringLiteral("多人用逗号、顿号或空格分隔；可输入名单缩写自动转换，也允许填写不存在的成员"));
    membersRow->addWidget(m_propMembersEdit, 1);
    propLayout->addLayout(membersRow);

    auto *noteRow = new QHBoxLayout;
    noteRow->addWidget(new QLabel(QStringLiteral("附加内容："), propBox));
    m_noteEdit = new QLineEdit(propBox);
    noteRow->addWidget(m_noteEdit, 1);
    propLayout->addLayout(noteRow);
    rightLayout->addWidget(propBox);
    splitter->addWidget(right);

    splitter->setStretchFactor(0, 6);
    splitter->setStretchFactor(1, 4);
    splitter->setStretchFactor(2, 2);
    splitter->setCollapsible(0, false);
    splitter->setCollapsible(1, false);
    splitter->setCollapsible(2, false);
    m_calendar->setMinimumWidth(360);
    middle->setMinimumWidth(280);
    right->setMinimumWidth(220);
    splitter->setSizes({700, 360, 160});
    root->addWidget(splitter, 1);

    // 底部：状态与上一步/下一步。
    auto *bottom = new QHBoxLayout;
    m_statusLabel = new QLabel(QStringLiteral("就绪"), this);
    m_statusLabel->setStyleSheet(QStringLiteral("color: #555;"));
    bottom->addWidget(m_statusLabel, 1);
    m_prevBtn = new QPushButton(QStringLiteral("上一步"), this);
    m_nextBtn = new QPushButton(QStringLiteral("下一步"), this);
    bottom->addWidget(m_prevBtn);
    bottom->addWidget(m_nextBtn);
    root->addLayout(bottom);

    connect(m_configCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &OnDutyEditPage::onConfigChanged);
    connect(m_applyRangeBtn, &QPushButton::clicked, this,
            &OnDutyEditPage::onApplyDisplayRange);
    connect(m_enterEditBtn, &QPushButton::clicked, this, &OnDutyEditPage::onEnterEdit);
    connect(m_prevBtn, &QPushButton::clicked, this, &OnDutyEditPage::onPrevStep);
    connect(m_nextBtn, &QPushButton::clicked, this, &OnDutyEditPage::onNextStep);
    connect(m_calendar, &QTableWidget::cellClicked, this, &OnDutyEditPage::onCellClicked);
    connect(m_calendar, &QTableWidget::cellDoubleClicked, this,
            &OnDutyEditPage::onCellDoubleClicked);
    connect(m_clearWorkspaceBtn, &QPushButton::clicked, this,
            &OnDutyEditPage::onClearWorkspace);
    connect(m_clearSelectionBtn, &QPushButton::clicked, this,
            &OnDutyEditPage::onClearSelection);
    connect(m_shiftBackBtn, &QPushButton::clicked, this,
            [this]() { onShiftContent(false); });
    connect(m_shiftForwardBtn, &QPushButton::clicked, this,
            [this]() { onShiftContent(true); });
    connect(m_disableBtn, &QPushButton::clicked, this,
            &OnDutyEditPage::onDisableSelected);
    connect(m_clearContentBtn, &QPushButton::clicked, this,
            &OnDutyEditPage::onClearSelectedContent);
    connect(m_fillBtn, &QPushButton::clicked, this, &OnDutyEditPage::onFillRoster);
    connect(m_batchSetNoteBtn, &QPushButton::clicked, this,
            [this]() { applyBatchNote(0); });
    connect(m_batchAppendNoteBtn, &QPushButton::clicked, this,
            [this]() { applyBatchNote(1); });
    connect(m_batchClearNoteBtn, &QPushButton::clicked, this,
            [this]() { applyBatchNote(2); });
    connect(m_batchNoteEdit, &QLineEdit::returnPressed, this,
            [this]() { applyBatchNote(0); });
    connect(m_findNextBtn, &QPushButton::clicked, this, &OnDutyEditPage::onFindNext);
    connect(m_replaceAllBtn, &QPushButton::clicked, this, &OnDutyEditPage::onReplaceAll);
    connect(m_findEdit, &QLineEdit::returnPressed, this, &OnDutyEditPage::onFindNext);
    connect(m_replaceEdit, &QLineEdit::returnPressed, this, &OnDutyEditPage::onReplaceAll);
    connect(m_exportBtn, &QPushButton::clicked, this, &OnDutyEditPage::onExportSelected);
    connect(m_importBtn, &QPushButton::clicked, this, &OnDutyEditPage::onImportSelected);
    connect(m_propMembersEdit, &QLineEdit::editingFinished, this,
            &OnDutyEditPage::onMembersEditingFinished);
    connect(m_noteEdit, &QLineEdit::editingFinished, this,
            &OnDutyEditPage::onNoteEditingFinished);
    connect(m_propStateCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &OnDutyEditPage::onStateComboChanged);
    connect(m_rosterList, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *item) {
        if (m_updating)
            return;
        m_highlightPersonId = item ? item->data(Qt::UserRole).toString() : QString();
        updateCalendarAppearance();
        updateStepUi();
    });

    refresh();
    setStep(0);
}

QString OnDutyEditPage::currentConfigId() const {
    return m_currentConfigId;
}

QDate OnDutyEditPage::dateAtCell(int row, int col) const {
    if (row < 0 || col < 0)
        return QDate();
    const QDate date = m_displayStart.addDays(row * 7 + col);
    return (date.isValid() && date <= m_displayEnd) ? date : QDate();
}

bool OnDutyEditPage::cellForDate(const QDate &date, int *row, int *col) const {
    if (!date.isValid() || date < m_displayStart || date > m_displayEnd)
        return false;
    const int offset = static_cast<int>(m_displayStart.daysTo(date));
    if (row)
        *row = offset / 7;
    if (col)
        *col = offset % 7;
    return true;
}

bool OnDutyEditPage::inWorkspace(const QDate &date) const {
    return m_workspaceStart.isValid() && m_workspaceEnd.isValid() &&
           date >= m_workspaceStart && date <= m_workspaceEnd;
}

QList<QDate> OnDutyEditPage::workspaceDates() const {
    QList<QDate> out;
    if (!m_workspaceStart.isValid() || !m_workspaceEnd.isValid())
        return out;
    for (QDate d = m_workspaceStart; d <= m_workspaceEnd; d = d.addDays(1))
        out.append(d);
    return out;
}

QList<QDate> OnDutyEditPage::validWorkspaceDates() const {
    QList<QDate> out;
    const DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c)
        return out;
    for (const QDate &d : workspaceDates()) {
        const DutyDay day = c->days.value(d);
        if (!day.disabled)
            out.append(d);
    }
    return out;
}

QList<QDate> OnDutyEditPage::selectedDatesSorted() const {
    QList<QDate> out;
    for (const QString &k : m_selectedKeys) {
        const QDate d = QDate::fromString(k, Qt::ISODate);
        if (d.isValid() && inWorkspace(d))
            out.append(d);
    }
    std::sort(out.begin(), out.end());
    return out;
}

void OnDutyEditPage::refresh() {
    const bool has = m_store->config(m_currentConfigId) != nullptr;
    if (!has) {
        const QList<DutyConfig> all = m_store->configs();
        m_currentConfigId = all.isEmpty() ? QString() : all.first().id;
        m_workspaceStart = QDate();
        m_workspaceEnd = QDate();
        m_selectedKeys.clear();
        m_currentDate = QDate();
    }
    m_updating = true;
    m_startEdit->setDate(m_displayStart);
    m_endEdit->setDate(m_displayEnd);
    m_updating = false;
    rebuildConfigCombo();
    loadCurrentRoster();
    rebuildCalendar();
    updateRosterList();
    updateStepUi();
    updatePropertyPanel();
    updateWorkspaceLabels();
}

void OnDutyEditPage::loadCurrentRoster() {
    const DutyConfig *c = m_store->config(m_currentConfigId);
    m_roster = m_store->roster(c ? c->rosterId : QString());
}

void OnDutyEditPage::rebuildConfigCombo() {
    m_updating = true;
    m_configCombo->clear();
    const QList<DutyConfig> all = m_store->configs();
    int select = -1;
    for (int i = 0; i < all.size(); ++i) {
        const DutyConfig &c = all.at(i);
        m_configCombo->addItem(c.enabled ? c.name : QStringLiteral("%1（未启用）").arg(c.name), c.id);
        if (c.id == m_currentConfigId)
            select = i;
    }
    if (select < 0 && m_configCombo->count() > 0) {
        select = 0;
        m_currentConfigId = m_configCombo->itemData(0).toString();
    }
    m_configCombo->setCurrentIndex(select);
    m_configCombo->setEnabled(m_configCombo->count() > 0 && m_step == 0);
    m_updating = false;
}

void OnDutyEditPage::rebuildCalendar() {
    const int rows = qMax(1, static_cast<int>(m_displayStart.daysTo(m_displayEnd) + 1) / 7);
    m_calendar->setRowCount(rows);
    QStringList vlabels;
    const bool tight = rows > 12;
    for (int row = 0; row < rows; ++row) {
        const QDate weekStart = m_displayStart.addDays(row * 7);
        vlabels.append(tight
                           ? QStringLiteral("%1周 %2").arg(row + 1).arg(weekStart.toString(QStringLiteral("MM-dd")))
                           : QStringLiteral("第%1周\n%2").arg(row + 1).arg(weekStart.toString(QStringLiteral("MM-dd"))));
        for (int col = 0; col < 7; ++col) {
            const QDate date = dateAtCell(row, col);
            if (!date.isValid()) {
                m_calendar->setItem(row, col, new QTableWidgetItem);
                continue;
            }
            auto *item = new QTableWidgetItem;
            item->setFlags(Qt::ItemIsEnabled);
            item->setData(Qt::UserRole, date.toString(Qt::ISODate));
            m_calendar->setItem(row, col, item);
        }
    }
    m_calendar->setVerticalHeaderLabels(vlabels);
    m_calendar->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    updateCalendarAppearance();
}

void OnDutyEditPage::applyRangeSelection(const QDate &anchor, const QDate &end) {
    int ar = 0, ac = 0, br = 0, bc = 0;
    if (!cellForDate(anchor, &ar, &ac) || !cellForDate(end, &br, &bc))
        return;
    const int r0 = qMin(ar, br);
    const int r1 = qMax(ar, br);
    const int c0 = qMin(ac, bc);
    const int c1 = qMax(ac, bc);
    // 框选采用反选 toggle 语义：范围外已有选择保持不变，范围内格子按拖动前状态逐一反转。
    QSet<QString> next = m_dragBaseSelection;
    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            const QDate d = dateAtCell(r, c);
            if (!d.isValid() || !inWorkspace(d))
                continue;
            const QString key = keyOf(d);
            if (next.contains(key))
                next.remove(key);
            else
                next.insert(key);
        }
    }
    m_selectedKeys = next;
    if (end.isValid() && inWorkspace(end))
        m_currentDate = end;
    m_statusLabel->setText(QStringLiteral("已选中 %1 个格子").arg(m_selectedKeys.size()));
    updateStepUi();
    updatePropertyPanel();
    updateCalendarAppearance();
}

bool OnDutyEditPage::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_calendar->viewport()) {
        if (m_step == 2) {
            if (event->type() == QEvent::MouseButtonPress) {
                auto *me = static_cast<QMouseEvent *>(event);
                if (me->button() == Qt::LeftButton) {
                    const QModelIndex idx = m_calendar->indexAt(me->position().toPoint());
                    const QDate d = idx.isValid() ? dateAtCell(idx.row(), idx.column()) : QDate();
                    m_mousePressed = d.isValid() && inWorkspace(d);
                    m_dragAnchor = m_mousePressed ? d : QDate();
                    m_dragRange = false;
                    m_dragBaseSelection = m_mousePressed ? m_selectedKeys : QSet<QString>();
                }
            } else if (event->type() == QEvent::MouseMove && m_mousePressed) {
                auto *me = static_cast<QMouseEvent *>(event);
                if (me->buttons() & Qt::LeftButton) {
                    const QModelIndex idx = m_calendar->indexAt(me->position().toPoint());
                    QDate cur = idx.isValid() ? dateAtCell(idx.row(), idx.column()) : QDate();
                    if (!cur.isValid())
                        return false;
                    if (cur < m_workspaceStart)
                        cur = m_workspaceStart;
                    if (cur > m_workspaceEnd)
                        cur = m_workspaceEnd;
                    if (cur != m_dragAnchor)
                        m_dragRange = true;
                    if (m_dragRange)
                        applyRangeSelection(m_dragAnchor, cur);
                }
            } else if (event->type() == QEvent::MouseButtonRelease && m_mousePressed) {
                auto *me = static_cast<QMouseEvent *>(event);
                if (me->button() == Qt::LeftButton) {
                    m_mousePressed = false;
                    if (m_dragRange) {
                        m_dragRange = false;
                        m_statusLabel->setText(QStringLiteral("已选中 %1 个格子").arg(m_selectedKeys.size()));
                        updateStepUi();
                        updatePropertyPanel();
                        updateCalendarAppearance();
                    }
                    m_dragAnchor = QDate();
                    m_dragBaseSelection.clear();
                }
            }
        } else {
            m_mousePressed = false;
            m_dragRange = false;
            m_dragAnchor = QDate();
            m_dragBaseSelection.clear();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void OnDutyEditPage::updateCalendarAppearance() {
    const DutyConfig *c = m_store->config(m_currentConfigId);
    QHash<QString, int> personCounts;
    if (c && !m_highlightPersonId.isEmpty()) {
        for (auto it = c->days.constBegin(); it != c->days.constEnd(); ++it) {
            if (it.key() < m_displayStart || it.key() > m_displayEnd)
                continue;
            if (it.value().disabled)
                continue;
            if (it.value().members.contains(m_highlightPersonId))
                personCounts[m_highlightPersonId] += 1;
        }
    }

    const int rowCount = m_calendar->rowCount();
    const bool compact = rowCount > 12;
    m_calendar->setWordWrap(!compact);
    QFont cellFont = m_calendar->font();
    const int pixelSize = rowCount <= 9 ? 12 : (rowCount <= 12 ? 10 : (rowCount <= 20 ? 8 : 7));
    cellFont.setPixelSize(pixelSize);
    QFont headerFont = m_calendar->verticalHeader()->font();
    headerFont.setPixelSize(rowCount > 12 ? 8 : 10);
    m_calendar->verticalHeader()->setFont(headerFont);

    for (int row = 0; row < rowCount; ++row) {
        for (int col = 0; col < 7; ++col) {
            QTableWidgetItem *item = m_calendar->item(row, col);
            if (!item)
                continue;
            const QDate date = dateAtCell(row, col);
            if (!date.isValid()) {
                item->setText(QString());
                item->setBackground(QBrush());
                continue;
            }
            const DutyDay day = c ? c->days.value(date) : DutyDay();
            const QStringList names = day.disabled ? QStringList() : day.members;
            const bool highlightHit = !m_highlightPersonId.isEmpty() && !day.disabled &&
                                      day.members.contains(m_highlightPersonId);
            QString cellText;
            if (compact) {
                QStringList one;
                one.append(QStringLiteral("%1日").arg(date.day()));
                if (day.disabled)
                    one.append(QStringLiteral("禁用"));
                else if (!names.isEmpty())
                    one.append(names.join(QStringLiteral("、")));
                if (highlightHit) {
                    one.append(QStringLiteral("★%1(%2次)")
                                   .arg(m_highlightPersonId)
                                   .arg(personCounts.value(m_highlightPersonId)));
                }
                cellText = one.join(QLatin1Char(' '));
            } else {
                QStringList lines;
                lines.append(QStringLiteral("%1日").arg(date.day()));
                if (day.disabled) {
                    lines.append(QStringLiteral("禁用"));
                } else if (day.hasContent()) {
                    if (!names.isEmpty())
                        lines.append(names.join(QStringLiteral("、")));
                    if (!day.note.trimmed().isEmpty())
                        lines.append(QStringLiteral("附：%1").arg(day.note.trimmed()));
                    if (highlightHit) {
                        lines.append(QStringLiteral("★ %1（共%2次）")
                                         .arg(m_highlightPersonId)
                                         .arg(personCounts.value(m_highlightPersonId)));
                    }
                }
                cellText = lines.join(QLatin1Char('\n'));
            }
            item->setText(cellText);
            QColor bg = QColor(Qt::white);
            if (day.disabled)
                bg = QColor(0xE2, 0xE4, 0xE8);
            else if (highlightHit)
                bg = QColor(0xFF, 0xE8, 0x92);
            else if (m_selectedKeys.contains(keyOf(date)))
                bg = QColor(0xCB, 0xEB, 0xD5);
            else if (date == m_currentDate)
                bg = QColor(0xFF, 0xE4, 0xB5);
            else if (inWorkspace(date))
                bg = QColor(0xE6, 0xF2, 0xFB);
            item->setBackground(QBrush(bg));
            QFont f = cellFont;
            if (date == m_currentDate)
                f.setBold(true);
            item->setFont(f);
            QString tip = formatDate(date);
            if (day.disabled)
                tip += QStringLiteral("\n状态：禁用");
            else if (!day.members.isEmpty())
                tip += QStringLiteral("\n值日：%1").arg(day.members.join(QStringLiteral("、")));
            if (!day.note.isEmpty())
                tip += QStringLiteral("\n附加内容：%1").arg(day.note);
            item->setToolTip(tip);
        }
    }
}

void OnDutyEditPage::updateRosterList() {
    const DutyConfig *c = m_store->config(m_currentConfigId);
    QHash<QString, int> counts;
    if (c) {
        for (auto it = c->days.constBegin(); it != c->days.constEnd(); ++it) {
            if (it.key() < m_displayStart || it.key() > m_displayEnd || it.value().disabled)
                continue;
            for (const QString &name : it.value().members)
                counts[name] += 1;
        }
    }
    m_updating = true;
    m_rosterList->clear();
    if (m_roster.id.isEmpty()) {
        m_rosterTitle->setText(QStringLiteral("未关联名单"));
        m_updating = false;
        return;
    }
    m_rosterTitle->setText(QStringLiteral("名单「%1」（%2人，按次序）").arg(m_roster.name).arg(m_roster.members.size()));
    int order = 0;
    QSet<QString> rosterNames;
    for (const rt::RosterMember &m : m_roster.members) {
        ++order;
        const QString name = rt::memberDisplayName(m).trimmed();
        if (!name.isEmpty())
            rosterNames.insert(name);
        auto *item = new QListWidgetItem(
            QStringLiteral("%1. %2（%3次）").arg(order)
                .arg(name.isEmpty() ? QStringLiteral("（未命名）") : name)
                .arg(counts.value(name)));
        item->setData(Qt::UserRole, name);
        item->setToolTip(QStringLiteral("单击可高亮该成员的值日日期，并统计显示范围内的值日次数"));
        m_rosterList->addItem(item);
        if (!name.isEmpty() && name == m_highlightPersonId)
            m_rosterList->setCurrentItem(item);
    }
    QStringList outsideNames = counts.keys();
    outsideNames.sort();
    for (const QString &name : outsideNames) {
        if (counts.value(name) <= 0 || rosterNames.contains(name))
            continue;
        ++order;
        auto *item = new QListWidgetItem(
            QStringLiteral("%1. %2（%3次，名单外）").arg(order).arg(name).arg(counts.value(name)));
        item->setData(Qt::UserRole, name);
        item->setToolTip(QStringLiteral("不在名单中的自定义成员；单击可高亮其值日日期"));
        m_rosterList->addItem(item);
        if (name == m_highlightPersonId)
            m_rosterList->setCurrentItem(item);
    }
    m_rosterList->setEnabled(true);
    m_updating = false;
}

void OnDutyEditPage::setStep(int step) {
    m_step = qBound(0, step, 3);
    updateStepUi();
    updatePropertyPanel();
    updateWorkspaceLabels();
    updateCalendarAppearance();
    updateRosterList();
}

void OnDutyEditPage::updateStepUi() {
    m_stepStack->setCurrentIndex(m_step == 0 ? 3 : m_step - 1);
    m_stepStack->setVisible(true);
    m_enterEditBtn->setEnabled(true);
    m_enterEditBtn->setText(m_step == 0 ? QStringLiteral("进入编辑") : QStringLiteral("退出编辑"));
    m_enterEditBtn->setToolTip(m_step == 0
                                   ? QStringLiteral("开始分步编辑")
                                   : QStringLiteral("随时退出编辑模式，已做的修改会自动保留"));
    m_configCombo->setEnabled(m_configCombo->count() > 0 && m_step == 0);
    m_applyRangeBtn->setEnabled(m_step == 0);
    m_startEdit->setEnabled(m_step == 0);
    m_endEdit->setEnabled(m_step == 0);
    m_calendar->viewport()->setCursor(
        (m_step == 1 || m_step == 2) ? Qt::CrossCursor : Qt::ArrowCursor);

    m_step1Panel->setEnabled(m_step == 1);
    m_step2Panel->setEnabled(m_step == 2);
    m_step3Panel->setEnabled(m_step == 3);

    const bool canNext = (m_step == 1 && m_workspaceStart.isValid() && m_workspaceEnd.isValid()) ||
                         (m_step == 2 && !m_selectedKeys.isEmpty()) || m_step == 3;
    m_prevBtn->setEnabled(m_step > 1);
    m_nextBtn->setEnabled(canNext);
    m_nextBtn->setText(m_step == 3 ? QStringLiteral("完成") : QStringLiteral("下一步"));

    switch (m_step) {
    case 0:
        m_stepLabel->setText(QStringLiteral("非编辑模式：单击右侧名单成员可高亮其值日日期并查看值日次数。"));
        break;
    case 1:
        m_stepLabel->setText(QStringLiteral("编辑 · 第一步：选择工作区"));
        break;
    case 2:
        m_stepLabel->setText(QStringLiteral("编辑 · 第二步：选择范围"));
        break;
    case 3:
        m_stepLabel->setText(QStringLiteral("编辑 · 第三步：编辑操作"));
        break;
    }
    m_selectedCountLabel->setText(QStringLiteral("已选中 %1 个格子").arg(m_selectedKeys.size()));

    if (auto *info = findChild<QLabel *>(QStringLiteral("step3Info"))) {
        const QList<QDate> sel = selectedDatesSorted();
        QString range;
        if (!sel.isEmpty()) {
            range = sel.size() == 1
                        ? sel.first().toString(QStringLiteral("MM-dd"))
                        : QStringLiteral("%1 至 %2")
                              .arg(sel.first().toString(QStringLiteral("MM-dd")),
                                   sel.last().toString(QStringLiteral("MM-dd")));
        }
        info->setText(QStringLiteral("所选范围：%1 个格子%2")
                          .arg(sel.size())
                          .arg(range.isEmpty() ? QString() : QStringLiteral("（%1）").arg(range)));
    }

    const DutyConfig *cfg = m_store->config(m_currentConfigId);
    if (auto *stats = findChild<QLabel *>(QStringLiteral("overviewStats"))) {
        if (!cfg) {
            stats->setText(QStringLiteral("暂无值日配置。"));
        } else {
            int total = 0, disabled = 0, content = 0;
            for (QDate d = m_displayStart; d <= m_displayEnd; d = d.addDays(1)) {
                ++total;
                const DutyDay day = cfg->days.value(d);
                if (day.disabled)
                    ++disabled;
                else if (day.hasContent())
                    ++content;
            }
            const int empty = total - disabled - content;
            const rt::Roster roster = m_store->roster(cfg->rosterId);
            stats->setText(
                QStringLiteral("<b>显示范围：%1 至 %2（共 %3 天）</b><br/>"
                               "已排值日 %4 天 · 空 %5 天 · 禁用 %6 天<br/>"
                               "当前配置：%7　|　名单：%8（%9 人）")
                    .arg(m_displayStart.toString(QStringLiteral("yyyy-MM-dd")),
                         m_displayEnd.toString(QStringLiteral("yyyy-MM-dd")))
                    .arg(total).arg(content).arg(empty).arg(disabled)
                    .arg(cfg->name.toHtmlEscaped(),
                         roster.id.isEmpty() ? QStringLiteral("未关联") : roster.name.toHtmlEscaped())
                    .arg(roster.members.size()));
        }
    }
    if (auto *person = findChild<QLabel *>(QStringLiteral("overviewPerson"))) {
        if (!cfg) {
            person->clear();
        } else if (m_highlightPersonId.isEmpty()) {
            person->setText(QStringLiteral("在右侧名单中单击成员，可在此查看其值日次数与日期。"));
        } else {
            QStringList dutyDates;
            for (QDate d = m_displayStart; d <= m_displayEnd; d = d.addDays(1)) {
                const DutyDay day = cfg->days.value(d);
                if (!day.disabled && day.members.contains(m_highlightPersonId))
                    dutyDates.append(d.toString(QStringLiteral("MM-dd")));
            }
            const QString name = m_highlightPersonId;
            person->setText(
                QStringLiteral("<b>%1</b>：显示范围内值日 <b>%2</b> 次<br/>日期：%3")
                    .arg(name.toHtmlEscaped())
                    .arg(dutyDates.size())
                    .arg(dutyDates.isEmpty() ? QStringLiteral("无")
                                             : dutyDates.join(QStringLiteral("、"))));
        }
    }
}

void OnDutyEditPage::updateWorkspaceLabels() {
    m_wsStartLabel->setText(QStringLiteral("开始时间：%1").arg(formatDate(m_workspaceStart)));
    QString endText = QStringLiteral("结束时间：%1").arg(formatDate(m_workspaceEnd));
    if (m_workspaceStart.isValid() && m_workspaceEnd.isValid()) {
        const int total = static_cast<int>(m_workspaceStart.daysTo(m_workspaceEnd)) + 1;
        endText += QStringLiteral("（共 %1 天，可用 %2 天）").arg(total).arg(validWorkspaceDates().size());
    }
    m_wsEndLabel->setText(endText);
    if (m_step == 1 && m_workspaceStart.isValid() && !m_workspaceEnd.isValid())
        m_statusLabel->setText(QStringLiteral("已选择开始日期，请继续单击结束日期。"));
}

void OnDutyEditPage::updatePropertyPanel() {
    const DutyConfig *c = m_store->config(m_currentConfigId);
    const bool hasDate = m_currentDate.isValid();
    const DutyDay day = (c && hasDate) ? c->days.value(m_currentDate) : DutyDay();
    m_propDateLabel->setText(QStringLiteral("日期：%1").arg(formatDate(m_currentDate)));
    m_updating = true;
    QSignalBlocker b1(m_propStateCombo);
    QSignalBlocker b2(m_propMembersEdit);
    QSignalBlocker b3(m_noteEdit);
    if (hasDate) {
        m_propStateCombo->setCurrentIndex(day.disabled ? 1 : 0);
        m_propMembersEdit->setText(day.members.join(QStringLiteral("、")));
        m_noteEdit->setText(day.note);
    } else {
        m_propStateCombo->setCurrentIndex(0);
        m_propMembersEdit->clear();
        m_noteEdit->clear();
    }
    const bool editable = c && hasDate;
    m_propStateCombo->setEnabled(editable);
    m_propMembersEdit->setEnabled(editable);
    m_noteEdit->setEnabled(editable);
    m_updating = false;
}

void OnDutyEditPage::onConfigChanged(int index) {
    if (m_updating || index < 0)
        return;
    m_currentConfigId = m_configCombo->itemData(index).toString();
    m_workspaceStart = QDate();
    m_workspaceEnd = QDate();
    m_selectedKeys.clear();
    m_currentDate = QDate();
    m_highlightPersonId.clear();
    loadCurrentRoster();
    rebuildCalendar();
    updateRosterList();
    updateStepUi();
    updatePropertyPanel();
    updateWorkspaceLabels();
    m_statusLabel->setText(QStringLiteral("已切换值日配置。"));
}

void OnDutyEditPage::onCellClicked(int row, int col) {
    const QDate date = dateAtCell(row, col);
    if (!date.isValid())
        return;
    if (m_step == 1) {
        m_currentDate = date;
        updatePropertyPanel();
        if (!m_workspaceStart.isValid() || (m_workspaceStart.isValid() && m_workspaceEnd.isValid())) {
            m_workspaceStart = date;
            m_workspaceEnd = QDate();
            m_selectedKeys.clear();
            m_statusLabel->setText(QStringLiteral("已选择开始日期：%1，请继续单击结束日期。").arg(formatDate(date)));
        } else {
            QDate end = date;
            if (end < m_workspaceStart)
                std::swap(end, m_workspaceStart);
            m_workspaceEnd = end;
            m_statusLabel->setText(QStringLiteral("工作区：%1 至 %2").arg(formatDate(m_workspaceStart), formatDate(end)));
        }
        updateWorkspaceLabels();
        updateStepUi();
        updateCalendarAppearance();
        return;
    }
    if (m_step == 0) {
        // 非编辑模式单击日期仅查看。
        m_currentDate = date;
        updatePropertyPanel();
        updateCalendarAppearance();
        return;
    }
    if (m_step >= 2) {
        m_currentDate = date;
        updatePropertyPanel();
        updateCalendarAppearance();
    }
}

void OnDutyEditPage::onCellDoubleClicked(int row, int col) {
    if (m_step != 2)
        return;
    const QDate date = dateAtCell(row, col);
    if (!date.isValid())
        return;
    if (!inWorkspace(date)) {
        QMessageBox::information(this, QStringLiteral("选择范围"),
                                 QStringLiteral("只能选择工作区范围内的格子。"));
        return;
    }
    const QString key = keyOf(date);
    if (m_selectedKeys.contains(key))
        m_selectedKeys.remove(key);
    else {
        m_selectedKeys.insert(key);
        m_currentDate = date;
    }
    m_statusLabel->setText(QStringLiteral("已选中 %1 个格子").arg(m_selectedKeys.size()));
    updateStepUi();
    updatePropertyPanel();
    updateCalendarAppearance();
}

void OnDutyEditPage::onApplyDisplayRange() {
    QDate start = m_startEdit->date();
    QDate end = m_endEdit->date();
    start = start.addDays(-(start.dayOfWeek() - 1));
    end = end.addDays(7 - end.dayOfWeek());
    if (end < start)
        end = start.addDays(6);
    if (start.daysTo(end) + 1 > 30 * 7)
        end = start.addDays(30 * 7 - 1);
    const int rows = static_cast<int>(start.daysTo(end) + 1) / 7;
    m_displayStart = start;
    m_displayEnd = end;
    m_updating = true;
    m_startEdit->setDate(start);
    m_endEdit->setDate(end);
    m_updating = false;
    m_workspaceStart = QDate();
    m_workspaceEnd = QDate();
    m_selectedKeys.clear();
    m_currentDate = QDate();
    rebuildCalendar();
    updateRosterList();
    updateStepUi();
    updatePropertyPanel();
    updateWorkspaceLabels();
    m_statusLabel->setText(QStringLiteral("显示范围已更新：%1 至 %2（%3 周）")
                               .arg(start.toString(QStringLiteral("yyyy-MM-dd")),
                                    end.toString(QStringLiteral("yyyy-MM-dd")))
                               .arg(rows));
}

void OnDutyEditPage::onEnterEdit() {
    if (m_step != 0) {
        m_workspaceStart = QDate();
        m_workspaceEnd = QDate();
        m_selectedKeys.clear();
        m_dragBaseSelection.clear();
        m_lastFindDate = QDate();
        m_currentDate = QDate();
        m_statusLabel->setText(QStringLiteral("已退出编辑模式，已修改的内容会自动保存。"));
        setStep(0);
        return;
    }
    if (!m_store->config(m_currentConfigId)) {
        QMessageBox::information(this, QStringLiteral("进入编辑"),
                                 QStringLiteral("请先创建值日配置。"));
        return;
    }
    m_workspaceStart = QDate();
    m_workspaceEnd = QDate();
    m_selectedKeys.clear();
    m_dragBaseSelection.clear();
    m_lastFindDate = QDate();
    m_currentDate = QDate();
    m_statusLabel->setText(QStringLiteral("编辑模式：请先选择工作区。"));
    setStep(1);
}

void OnDutyEditPage::onPrevStep() {
    if (m_step > 1)
        setStep(m_step - 1);
}

void OnDutyEditPage::onNextStep() {
    if (m_step == 1) {
        if (!m_workspaceStart.isValid() || !m_workspaceEnd.isValid()) {
            QMessageBox::information(this, QStringLiteral("选择工作区"),
                                     QStringLiteral("请先单击日历选择开始日期和结束日期。"));
            return;
        }
        m_statusLabel->setText(QStringLiteral("工作区已确定，请在第二步选择要操作的格子。"));
        setStep(2);
    } else if (m_step == 2) {
        if (m_selectedKeys.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("选择范围"),
                                     QStringLiteral("请至少选择一个格子（双击切换选择）。"));
            return;
        }
        m_statusLabel->setText(QStringLiteral("已进入编辑操作步骤。"));
        setStep(3);
    } else if (m_step == 3) {
        m_workspaceStart = QDate();
        m_workspaceEnd = QDate();
        m_selectedKeys.clear();
        m_currentDate = QDate();
        m_statusLabel->setText(QStringLiteral("已退出编辑模式。"));
        setStep(0);
    }
}

void OnDutyEditPage::onClearWorkspace() {
    m_workspaceStart = QDate();
    m_workspaceEnd = QDate();
    m_selectedKeys.clear();
    updateWorkspaceLabels();
    updateStepUi();
    updateCalendarAppearance();
}

void OnDutyEditPage::onClearSelection() {
    m_selectedKeys.clear();
    updateStepUi();
    updateCalendarAppearance();
    updatePropertyPanel();
}

void OnDutyEditPage::onShiftContent(bool forward) {
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c || m_step != 3)
        return;
    const QList<QDate> selected = selectedDatesSorted();
    if (selected.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("平移"),
                                 QStringLiteral("请先选择要平移的格子。"));
        return;
    }
    const QList<QDate> valid = validWorkspaceDates();
    QHash<QString, int> validIndex;
    for (int i = 0; i < valid.size(); ++i)
        validIndex.insert(keyOf(valid.at(i)), i);
    QList<int> selectedIndexes;
    for (const QDate &d : selected) {
        const auto it = validIndex.constFind(keyOf(d));
        if (it != validIndex.constEnd())
            selectedIndexes.append(it.value());
    }
    if (selectedIndexes.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("平移"),
                                 QStringLiteral("所选格子均处于禁用状态，无法平移。"));
        return;
    }
    std::sort(selectedIndexes.begin(), selectedIndexes.end());

    QList<DutyDay> snapshots;
    for (int idx : selectedIndexes)
        snapshots.append(c->days.value(valid.at(idx)));

    QList<int> destinations;
    int overflow = 0;
    for (int i = 0; i < selectedIndexes.size(); ++i) {
        const int dest = selectedIndexes.at(i) + (forward ? 1 : -1);
        if (dest < 0 || dest >= valid.size()) {
            if (snapshots.at(i).hasContent())
                ++overflow;
            destinations.append(-1);
        } else {
            destinations.append(dest);
        }
    }
    if (overflow > 0) {
        if (QMessageBox::question(
                this, QStringLiteral("平移确认"),
                QStringLiteral("所选范围平移后将超出工作区，将丢弃 %1 项内容，是否继续？").arg(overflow))
            != QMessageBox::Yes)
            return;
    }

    QMap<QDate, DutyDay> updates;
    for (int idx : selectedIndexes)
        updates.insert(valid.at(idx), DutyDay());
    QSet<QString> newSelection;
    QHash<QString, QString> movedDates;
    for (int i = 0; i < selectedIndexes.size(); ++i) {
        const int dest = destinations.at(i);
        if (dest < 0)
            continue;
        const QDate destDate = valid.at(dest);
        updates.insert(destDate, snapshots.at(i));
        newSelection.insert(keyOf(destDate));
        movedDates.insert(keyOf(valid.at(selectedIndexes.at(i))), keyOf(destDate));
    }
    const QString currentKey = keyOf(m_currentDate);
    if (movedDates.contains(currentKey))
        m_currentDate = QDate::fromString(movedDates.value(currentKey), Qt::ISODate);
    m_selectedKeys = newSelection;
    m_store->setDays(m_currentConfigId, updates);
    m_statusLabel->setText(
        forward ? QStringLiteral("已将所选范围向后平移。") : QStringLiteral("已将所选范围向前平移。"));
    updateStepUi();
    updatePropertyPanel();
    updateCalendarAppearance();
}

void OnDutyEditPage::onDisableSelected() {
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c || m_step != 3)
        return;
    const QList<QDate> dates = selectedDatesSorted();
    if (dates.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("编辑"), QStringLiteral("请先选择格子。"));
        return;
    }
    QMap<QDate, DutyDay> updates;
    for (const QDate &d : dates) {
        DutyDay day = c->days.value(d);
        day.disabled = true;
        day.members.clear();
        day.note.clear();
        updates.insert(d, day);
    }
    m_store->setDays(m_currentConfigId, updates);
    m_statusLabel->setText(QStringLiteral("已禁用选中日期。"));
    updateCalendarAppearance();
    updatePropertyPanel();
}

void OnDutyEditPage::onClearSelectedContent() {
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c || m_step != 3)
        return;
    const QList<QDate> dates = selectedDatesSorted();
    if (dates.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("清除内容"), QStringLiteral("请先选择格子。"));
        return;
    }
    QMap<QDate, DutyDay> updates;
    for (const QDate &d : dates) {
        DutyDay day = c->days.value(d);
        day.members.clear();
        day.note.clear();
        if (day.disabled)
            day.disabled = true;
        updates.insert(d, day);
    }
    m_store->setDays(m_currentConfigId, updates);
    m_statusLabel->setText(QStringLiteral("已清除选中格子的内容。"));
    updateCalendarAppearance();
    updatePropertyPanel();
}

void OnDutyEditPage::onFillRoster() {
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c || m_step != 3)
        return;
    QStringList names;
    for (const rt::RosterMember &m : m_roster.members) {
        const QString name = rt::memberDisplayName(m).trimmed();
        if (!name.isEmpty() && !names.contains(name))
            names.append(name);
    }
    if (names.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("填充值日"),
                                 QStringLiteral("当前配置的名单没有成员，请先在「配置」页添加成员。"));
        return;
    }
    const QList<QDate> selected = selectedDatesSorted();
    if (selected.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("填充值日"),
                                 QStringLiteral("请先选择要填充的格子。"));
        return;
    }
    QList<QDate> targets;
    for (const QDate &d : selected) {
        if (!c->days.value(d).disabled)
            targets.append(d);
    }
    if (targets.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("填充值日"),
                                 QStringLiteral("所选格子均处于禁用状态，无法填充。"));
        return;
    }
    const bool loop = m_loopCheck->isChecked();
    const int period = m_periodSpin->value();
    const int perDay = m_perDaySpin->value();
    QMap<QDate, DutyDay> updates;
    int filledDays = 0;
    for (int i = 0; i < targets.size(); ++i) {
        const int block = i / period;
        const int startIndex = block * perDay;
        if (!loop && startIndex >= names.size())
            break;
        QStringList batch;
        for (int k = 0; k < perDay; ++k) {
            const int idx = startIndex + k;
            if (!loop && idx >= names.size())
                break;
            const QString name = names.at(idx % names.size());
            if (!batch.contains(name))
                batch.append(name);
        }
        if (batch.isEmpty())
            break;
        DutyDay day;
        day.members = batch;
        updates.insert(targets.at(i), day);
        ++filledDays;
    }
    if (updates.isEmpty())
        return;
    m_store->setDays(m_currentConfigId, updates);
    m_statusLabel->setText(QStringLiteral("已按名单顺序填充所选范围中的 %1 天。").arg(filledDays));
    updateCalendarAppearance();
    updatePropertyPanel();
    updateRosterList();
}

void OnDutyEditPage::applyBatchNote(int mode) {
    if (m_step != 3)
        return;
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c)
        return;
    const QList<QDate> dates = selectedDatesSorted();
    if (dates.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("批量编辑附加消息"),
                                 QStringLiteral("请先在第二步选择要编辑的格子。"));
        return;
    }
    const QString text = m_batchNoteEdit->text().trimmed();
    if (mode == 1 && text.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("请输入要追加的附加消息"));
        m_batchNoteEdit->setFocus();
        return;
    }
    QMap<QDate, DutyDay> updates;
    int changedCount = 0;
    int skippedCount = 0;
    for (const QDate &date : dates) {
        DutyDay day = c->days.value(date);
        if (day.disabled) {
            ++skippedCount;
            continue;
        }
        QString newNote = day.note;
        if (mode == 2) {
            newNote.clear();
        } else if (mode == 0) {
            newNote = text;
        } else {
            const QString existing = day.note.trimmed();
            newNote = existing.isEmpty() ? text
                                         : existing + QStringLiteral("；") + text;
        }
        if (newNote == day.note)
            continue;
        day.note = newNote;
        updates.insert(date, day);
        ++changedCount;
    }
    if (updates.isEmpty()) {
        m_statusLabel->setText(skippedCount > 0
                                   ? QStringLiteral("所选日期均已禁用，未修改附加消息")
                                   : QStringLiteral("所选日期的附加消息没有变化"));
        return;
    }
    m_store->setDays(m_currentConfigId, updates);
    updateCalendarAppearance();
    updatePropertyPanel();
    QString message = QStringLiteral("已更新 %1 个日期的附加消息").arg(changedCount);
    if (skippedCount > 0)
        message += QStringLiteral("（跳过 %1 个禁用日期）").arg(skippedCount);
    m_statusLabel->setText(message);
}

void OnDutyEditPage::onFindNext() {
    const QString raw = m_findEdit->text().trimmed();
    if (raw.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("请输入要查找的内容"));
        m_findEdit->setFocus();
        return;
    }
    const DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c) {
        m_statusLabel->setText(QStringLiteral("当前没有可用配置"));
        return;
    }
    QList<QDate> dates = m_findScopeCombo->currentIndex() == 0 ? selectedDatesSorted() : workspaceDates();
    if (dates.isEmpty()) {
        m_statusLabel->setText(m_findScopeCombo->currentIndex() == 0
                                   ? QStringLiteral("请先在第二步选择要查找的范围，或将范围切换为「工作区」")
                                   : QStringLiteral("请先在第一步设置工作区"));
        return;
    }
    std::sort(dates.begin(), dates.end());
    const QString canonical = OnDutyStore::canonicalMemberName(m_roster, raw);
    auto containsMatch = [&](const QString &text) {
        if (text.isEmpty())
            return false;
        if (text.contains(raw, Qt::CaseInsensitive))
            return true;
        return !canonical.isEmpty() &&
               canonical.compare(raw, Qt::CaseInsensitive) != 0 &&
               text.contains(canonical, Qt::CaseInsensitive);
    };
    QList<QDate> matches;
    for (const QDate &date : dates) {
        const DutyDay day = c->days.value(date);
        if (day.disabled)
            continue;
        bool hit = containsMatch(day.note);
        if (!hit) {
            for (const QString &name : day.members) {
                if (containsMatch(name)) {
                    hit = true;
                    break;
                }
            }
        }
        if (hit)
            matches.append(date);
    }
    if (matches.isEmpty()) {
        m_lastFindDate = QDate();
        m_statusLabel->setText(QStringLiteral("未找到与「%1」匹配的内容").arg(raw));
        return;
    }
    int idx = 0;
    if (m_lastFindDate.isValid()) {
        idx = -1;
        for (int i = 0; i < matches.size(); ++i) {
            if (matches.at(i) > m_lastFindDate) {
                idx = i;
                break;
            }
        }
        if (idx < 0)
            idx = 0;
    }
    const QDate found = matches.at(idx);
    m_lastFindDate = found;
    m_currentDate = found;
    updateCalendarAppearance();
    updatePropertyPanel();
    int row = -1, col = -1;
    if (cellForDate(found, &row, &col)) {
        if (QTableWidgetItem *item = m_calendar->item(row, col))
            m_calendar->scrollToItem(item, QAbstractItemView::PositionAtCenter);
    }
    m_statusLabel->setText(QStringLiteral("找到第 %1 / %2 个匹配：%3")
                               .arg(idx + 1)
                               .arg(matches.size())
                               .arg(found.toString(QStringLiteral("yyyy-MM-dd"))));
}

void OnDutyEditPage::onReplaceAll() {
    const QString rawFind = m_findEdit->text().trimmed();
    if (rawFind.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("请输入要查找的内容"));
        m_findEdit->setFocus();
        return;
    }
    const DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c) {
        m_statusLabel->setText(QStringLiteral("当前没有可用配置"));
        return;
    }
    QList<QDate> dates = m_findScopeCombo->currentIndex() == 0 ? selectedDatesSorted() : workspaceDates();
    if (dates.isEmpty()) {
        m_statusLabel->setText(m_findScopeCombo->currentIndex() == 0
                                   ? QStringLiteral("请先在第二步选择要替换的范围，或将范围切换为「工作区」")
                                   : QStringLiteral("请先在第一步设置工作区"));
        return;
    }
    std::sort(dates.begin(), dates.end());
    const QString canonicalFind = OnDutyStore::canonicalMemberName(m_roster, rawFind);
    const QString rawReplace = m_replaceEdit->text().trimmed();
    const QString replacement = rawReplace.isEmpty()
                                    ? QString()
                                    : OnDutyStore::canonicalMemberName(m_roster, rawReplace);
    auto replaceInText = [&](QString text, bool *changed) {
        if (text.isEmpty())
            return text;
        QString needle;
        if (text.contains(rawFind, Qt::CaseInsensitive)) {
            needle = rawFind;
        } else if (!canonicalFind.isEmpty() &&
                   canonicalFind.compare(rawFind, Qt::CaseInsensitive) != 0 &&
                   text.contains(canonicalFind, Qt::CaseInsensitive)) {
            needle = canonicalFind;
        } else {
            return text;
        }
        QString out = text;
        out.replace(needle, replacement, Qt::CaseInsensitive);
        if (out != text && changed)
            *changed = true;
        return out;
    };

    QMap<QDate, DutyDay> updates;
    int replacedDays = 0;
    for (const QDate &date : dates) {
        const DutyDay day = c->days.value(date);
        if (day.disabled || !day.hasContent())
            continue;
        DutyDay nd = day;
        bool changed = false;
        QStringList newMembers;
        for (const QString &name : day.members) {
            bool memberChanged = false;
            QString updated = replaceInText(name, &memberChanged).trimmed();
            if (memberChanged)
                changed = true;
            if (!updated.isEmpty() && !newMembers.contains(updated))
                newMembers.append(updated);
        }
        if (newMembers != day.members)
            nd.members = newMembers;
        bool noteChanged = false;
        nd.note = replaceInText(day.note, &noteChanged);
        if (noteChanged)
            changed = true;
        if (changed) {
            updates.insert(date, nd);
            ++replacedDays;
        }
    }
    if (updates.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("未在范围内找到可替换的匹配内容"));
        return;
    }
    m_store->setDays(m_currentConfigId, updates);
    m_lastFindDate = QDate();
    m_statusLabel->setText(QStringLiteral("已替换选中范围内 %1 个日期中的匹配内容").arg(replacedDays));
}

void OnDutyEditPage::onExportSelected() {
    const DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c || m_step != 3)
        return;
    const QList<QDate> dates = selectedDatesSorted();
    if (dates.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导出内容"), QStringLiteral("请先选择要导出的格子。"));
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出选中内容"),
        QStringLiteral("onduty_export.json"),
        QStringLiteral("JSON 文件 (*.json)"));
    if (path.isEmpty())
        return;
    QJsonArray entries;
    for (const QDate &d : dates) {
        const DutyDay day = c->days.value(d);
        QJsonObject eo;
        eo["date"] = keyOf(d);
        eo["disabled"] = day.disabled;
        QJsonArray members;
        for (const QString &name : day.members)
            members.append(name);
        eo["members"] = members;
        eo["note"] = day.note;
        entries.append(eo);
    }
    QJsonObject root;
    root["version"] = 1;
    root["entries"] = entries;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) ||
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) < 0 ||
        !file.commit()) {
        QMessageBox::warning(this, QStringLiteral("导出内容"), QStringLiteral("写入文件失败。"));
        return;
    }
    m_statusLabel->setText(QStringLiteral("已导出 %1 个格子的内容。").arg(dates.size()));
}

void OnDutyEditPage::onImportSelected() {
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c || m_step != 3)
        return;
    const QList<QDate> selected = selectedDatesSorted();
    if (selected.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导入内容"), QStringLiteral("请先选择要导入到的格子。"));
        return;
    }
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入到选中内容"), QString(),
        QStringLiteral("JSON 文件 (*.json)"));
    if (path.isEmpty())
        return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QStringLiteral("导入内容"), QStringLiteral("无法打开文件。"));
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    QJsonArray entries;
    if (doc.isObject())
        entries = doc.object().value("entries").toArray();
    else if (doc.isArray())
        entries = doc.array();
    if (entries.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("导入内容"), QStringLiteral("文件中没有可导入的内容。"));
        return;
    }

    QList<QJsonObject> objects;
    QList<QDate> entryDates;
    for (const QJsonValue &v : entries) {
        const QJsonObject o = v.toObject();
        objects.append(o);
        entryDates.append(QDate::fromString(o.value("date").toString(), Qt::ISODate));
    }
    const QSet<QString> selectedSet = [&]() {
        QSet<QString> s;
        for (const QDate &d : selected)
            s.insert(keyOf(d));
        return s;
    }();
    bool allMatch = !objects.isEmpty();
    for (const QDate &d : entryDates) {
        if (!d.isValid() || !selectedSet.contains(keyOf(d))) {
            allMatch = false;
            break;
        }
    }
    // 若导出来源日期与选中日期完全一致则按日期匹配；否则按日期排序后依次对应。
    QMap<QDate, QJsonObject> byDate;
    if (allMatch) {
        for (int i = 0; i < objects.size(); ++i)
            byDate.insert(entryDates.at(i), objects.at(i));
    } else {
        QList<int> order;
        for (int i = 0; i < objects.size(); ++i)
            order.append(i);
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            return entryDates.at(a) < entryDates.at(b);
        });
        for (int i = 0; i < qMin(selected.size(), order.size()); ++i)
            byDate.insert(selected.at(i), objects.at(order.at(i)));
    }

    QMap<QDate, DutyDay> updates;
    for (auto it = byDate.constBegin(); it != byDate.constEnd(); ++it) {
        const QJsonObject o = it.value();
        DutyDay day;
        day.disabled = o.value("disabled").toBool(false);
        if (!day.disabled) {
            for (const QJsonValue &mv : o.value("members").toArray()) {
                const QString raw = mv.isString()
                                        ? mv.toString()
                                        : mv.toObject().value("name").toString();
                const QString name = OnDutyStore::canonicalMemberName(m_roster, raw);
                if (!name.isEmpty() && !day.members.contains(name))
                    day.members.append(name);
            }
            day.note = o.value("note").toString();
        }
        updates.insert(it.key(), day);
    }
    m_store->setDays(m_currentConfigId, updates);
    m_statusLabel->setText(QStringLiteral("已导入 %1 个格子的内容。").arg(updates.size()));
    updateCalendarAppearance();
    updatePropertyPanel();
    updateRosterList();
}

void OnDutyEditPage::onMembersEditingFinished() {
    if (m_updating)
        return;
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c || !m_currentDate.isValid())
        return;
    const QStringList names = OnDutyStore::parseMembers(m_roster, m_propMembersEdit->text());
    DutyDay day = c->days.value(m_currentDate);
    bool changed = false;
    if (day.disabled && !names.isEmpty()) {
        day.disabled = false;
        changed = true;
    }
    if (day.members != names) {
        day.members = names;
        changed = true;
    }
    if (changed) {
        m_store->setDay(m_currentConfigId, m_currentDate, day);
        m_statusLabel->setText(QStringLiteral("已更新该日成员。"));
    } else {
        updatePropertyPanel();
    }
}

void OnDutyEditPage::onNoteEditingFinished() {
    if (m_updating)
        return;
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c || !m_currentDate.isValid())
        return;
    const QString note = m_noteEdit->text().trimmed();
    DutyDay day = c->days.value(m_currentDate);
    bool changed = false;
    if (day.disabled && !note.isEmpty()) {
        day.disabled = false;
        changed = true;
    }
    if (day.note != note) {
        day.note = note;
        changed = true;
    }
    if (changed) {
        m_store->setDay(m_currentConfigId, m_currentDate, day);
        m_statusLabel->setText(QStringLiteral("已更新附加内容。"));
    } else {
        updatePropertyPanel();
    }
}

void OnDutyEditPage::onStateComboChanged() {
    if (m_updating)
        return;
    DutyConfig *c = m_store->config(m_currentConfigId);
    if (!c || !m_currentDate.isValid())
        return;
    const bool disabled = m_propStateCombo->currentData().toBool();
    DutyDay day = c->days.value(m_currentDate);
    if (day.disabled == disabled)
        return;
    if (disabled) {
        day.disabled = true;
        day.members.clear();
        day.note.clear();
    } else {
        day.disabled = false;
        day.members.clear();
        day.note.clear();
    }
    m_store->setDay(m_currentConfigId, m_currentDate, day);
    m_statusLabel->setText(disabled ? QStringLiteral("已禁用该日期。")
                                    : QStringLiteral("已取消禁用该日期。"));
}
