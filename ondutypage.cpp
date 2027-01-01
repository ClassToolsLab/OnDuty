/**
 * @file ondutypage.cpp
 * @brief 值日插件主容器实现：侧边栏导航与页面切换。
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
#include "ondutypage.h"

#include "ondutyconfigpage.h"
#include "ondutyeditpage.h"
#include "ondutymainpage.h"
#include "ondutystore.h"

#include "WECore/config/WConfigWidget.h"
#include "WECore/config/WCoreSettings.h"
#include "WECore/def/wedef.h"
#include "WECore/plugin/wplugin.h"
#include "WECore/plugin/wplugindata.h"
#include "WECore/utils/navsidebar.h"
#include "WECore/widget/whelp.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
constexpr int kIndexMain = 0;
constexpr int kIndexEdit = 1;
constexpr int kIndexConfig = 2;

QWidget *buildAboutPanel(QWidget *parent) {
    auto *panel = new QWidget(parent);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    QString name = QStringLiteral("OnDuty");
    QString desc = QStringLiteral("值日排班管理");
    QString version;
    QString author;
    QString homepage;
    if (PPlugin) {
        if (!PPlugin->name().isEmpty())
            name = PPlugin->name();
        if (!PPlugin->desc().isEmpty())
            desc = PPlugin->desc();
        version = PPlugin->version();
        author = PPlugin->author();
        homepage = PPlugin->getMetaData(
                       QString::fromLatin1(we::Consts::Plugin::Homepage))
                       .toString();
    }
    auto *title = new QLabel(name, panel);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 4);
    titleFont.setBold(true);
    title->setFont(titleFont);
    auto *descLabel = new QLabel(desc, panel);
    descLabel->setWordWrap(true);
    QString meta = QStringLiteral("版本：%1")
                       .arg(version.isEmpty() ? QStringLiteral("-") : version);
    if (!author.isEmpty())
        meta += QStringLiteral("<br/>作者：%1").arg(author);
    if (!homepage.isEmpty())
        meta += QStringLiteral("<br/>主页：<a href=\"%1\">%1</a>").arg(homepage);
    auto *metaLabel = new QLabel(meta, panel);
    metaLabel->setWordWrap(true);
    metaLabel->setOpenExternalLinks(true);
    metaLabel->setTextInteractionFlags(Qt::TextBrowserInteraction);
    auto *license = new QLabel(
        QStringLiteral("本程序使用 GNU Lesser General Public License v3.0 发布。"),
        panel);
    license->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(descLabel);
    layout->addWidget(metaLabel);
    layout->addWidget(license);
    layout->addStretch();
    return panel;
}
} // namespace

OnDutyPage::OnDutyPage(const QString &dataDir, const QString &configDir,
                       QWidget *parent)
    : QWidget(parent) {
    m_store = new OnDutyStore(dataDir, configDir, this);

    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_sidebar = new NavSideBar(this);
    m_sidebar->setExpandable(true);
    m_sidebar->setLogoText(QStringLiteral("值"));

    m_stack = new QStackedWidget(this);
    m_mainPage = new OnDutyMainPage(m_store, m_stack);
    m_editPage = new OnDutyEditPage(m_store, m_stack);
    m_configPage = new OnDutyConfigPage(m_store, m_stack);

    // 侧边栏按常用程度与首次使用编辑顺序排列：主界面、编辑、配置。
    m_stack->addWidget(m_mainPage);
    m_stack->addWidget(m_editPage);
    m_stack->addWidget(m_configPage);

    auto *help = new WHelp(m_stack);
    help->addPage(QStringLiteral("关于简介"), QStringLiteral(R"(
        <h2>关于 OnDuty</h2>
        <p>OnDuty 是 ClassSuite 的班级值日排班插件，用来管理多项值日活动、每日值日成员、附加消息和独立名单，并提供日历式排班编辑与按人统计。</p>
        <h3>适用场景</h3>
        <ul>
          <li>班级卫生值日、纪律检查、黑板擦拭等多项值日活动的统一排班。</li>
          <li>按名单次序批量安排值日，并对周末、考试、活动等特殊日期设置禁用或调整排班。</li>
          <li>需要随时查看今天前后各三天的值日安排，或统计某位成员在显示范围内的值日次数。</li>
        </ul>
        <h3>核心概念</h3>
        <ul>
          <li><b>配置</b>：一项独立的值日活动（如“教室值日”“卫生区值日”），拥有名称、关联名单、启用状态和每日值日内容。</li>
          <li><b>名单</b>：每个配置关联一份 OnDuty 独立名单，统一处理成员，不区分人员和小组；名单有次序，成员按次序显示和参与填充。</li>
          <li><b>每日内容</b>：由值日成员、附加消息和状态组成；状态为空、正常（有内容）或禁用。插件只按成员姓名保存内容，不依赖名单成员的 UUID。</li>
          <li><b>日历与工作区</b>：日历仅用于展示周一至周日的多周范围；编辑时另行选择连续的“工作区”，所有批量编辑只作用于工作区内。</li>
        </ul>
        <h3>界面</h3>
        <p>左侧栏从上到下依次为「主界面」「编辑」「配置」，底部为「帮助」与「设置」。</p>
        <ul>
          <li><b>主界面</b>：按已启用配置分列合并显示今天前后各三天的值日内容。</li>
          <li><b>编辑</b>：日历表格、分步编辑流程区与右侧名单统计及格子属性面板。</li>
          <li><b>配置</b>：管理值日配置与 OnDuty 独立名单。</li>
          <li><b>设置</b>：包含“关于”信息及 WECore 通用设置。</li>
        </ul>
    )"));
    help->addPage(QStringLiteral("快速入门"), QStringLiteral(R"(
        <h2>快速入门</h2>
        <p>第一次使用建议按下面的顺序操作：</p>
        <ol>
          <li><b>准备名单</b>：打开左侧「配置」页，在“关联名单”处新建或选择一份 OnDuty 独立名单；在名单表格中编辑成员姓名与简写，按住名单行上下拖动可调整“次序”。也可以点击「从统一名单导入」把统一名单复制为一份新的独立名单，或「导出到统一名单」把当前名单合并/导出到统一名单（可直接选择已有名单或输入新名称）。</li>
          <li><b>创建配置</b>：在「配置」页顶部新建值日配置，输入配置名称、选择关联名单，并勾选“启用后显示在主界面”。需要相同配置时可点击「复制配置」完整复制每日内容（副本沿用原配置关联的名单，如需独立名单可先复制名单再切换）；名单也可以复制或重命名。</li>
          <li><b>查看主界面</b>：打开「主界面」，表格会按已启用配置分列显示今天前后各三天的安排；单元格格式为“成员 | 附加消息”，无内容显示“（空）”，禁用显示“（已禁用）”。</li>
          <li><b>设置显示范围</b>：进入「编辑」页，在顶部选择配置、开始日期和结束日期后点击「应用显示范围」。开始日期会自动对齐到所选周的周一，结束日期自动对齐到所选周的周日；范围超过 30 周会自动截取为 30 周。</li>
          <li><b>进入编辑排班</b>：点击页面顶部「进入编辑」；按第一步确定工作区、第二步选择要编辑的格子、第三步执行批量操作。任意步骤都可点击「退出编辑」直接退出，已修改的内容会自动保存。</li>
          <li><b>直接修改格子属性</b>：在日历上单击任意日期，右侧名单下方的「当前格子属性」会显示该日内容；状态、成员和附加内容在任何模式下都可以直接编辑并自动保存，不必进入编辑模式。</li>
          <li><b>查看成员统计</b>：在「编辑」页右侧名单列表中单击某位成员，日历会用黄色高亮其值日日期，右侧列表显示其值日次数；编辑模式下同样可用，次数按当前显示范围统计。</li>
        </ol>
        <h3>注意事项</h3>
        <ul>
          <li>数据按职责拆分保存在插件数据目录中：配置索引为 <code>configs.json</code>，每个配置的每日内容为 <code>records/&lt;配置ID&gt;.json</code>，每份独立名单为 <code>rosters/&lt;名单ID&gt;.json</code>，设置为 <code>settings.json</code>；另生成 <code>onduty.json</code> 作为只含今日内容的快照供第三方读取。独立名单不会自动修改统一名单，除非主动点击导入或导出。</li>
          <li>值日内容按成员姓名保存，不依赖 UUID；更换关联名单或删除名单成员后，已有值日姓名仍会保留显示和统计。</li>
          <li>日历固定 7 列（周一至周日），最多显示 30 周；行高会根据周数自适应压缩，尽量完整显示。</li>
          <li>所有修改会即时保存到插件数据目录，无需手动保存。</li>
        </ul>
    )"));
    help->addPage(QStringLiteral("主界面与配置"), QStringLiteral(R"(
        <h2>主界面与配置</h2>
        <h3>主界面</h3>
        <ul>
          <li>默认显示今天前三天到后三天的值日内容，按日期各占一行；顶部可选择任意“查看日期”，查看该日期前后各三天的安排，点击「回到今天」可恢复跟随今天。</li>
          <li>表头第一列为「日期」，后续每一列对应一个已启用的配置，表头就是配置名称；未启用的配置不会显示在主界面表格中（仍可在编辑页选择查看）。</li>
          <li>单元格内容格式：<code>成员 | 附加消息</code>；只有成员时显示成员，只有附加消息时显示附加消息；当天无内容显示“（空）”，禁用显示“（已禁用）”并以灰色显示。</li>
          <li>跨天后自动刷新为新的前后三天；编辑或配置变化后也会自动刷新。</li>
        </ul>
        <h3>配置页</h3>
        <ul>
          <li><b>值日配置</b>：可新建、删除、复制配置，修改配置名称，选择关联名单并设置是否启用。删除配置会同时删除其值日内容，操作前会确认；复制配置会完整复制每日内容并生成独立的配置 ID，副本默认沿用原配置关联的名单。</li>
          <li><b>关联名单</b>：可新建、删除、复制、重命名 OnDuty 独立名单；复制名单会完整复制成员及次序并生成独立名单 ID。删除名单前会确认；删除后配置仍保留已有值日内容（因为按姓名保存），但需重新关联名单才能继续使用名单显示和填充。</li>
          <li><b>名单成员</b>：表格包含「姓名」「简写」「次序」三列，可新增/删除成员、修改姓名和简写；“次序”列只读，按住任意行上下拖动即可调整次序，松开后自动保存，序号始终为 1、2、3…连续编号。简写用于在属性栏输入时自动转换为显示姓名。</li>
          <li><b>统一名单同步</b>：「从统一名单导入」会选择统一名单中的一份名单，复制为新的 OnDuty 独立名单（重名时自动追加序号）并关联到当前配置；「导出到统一名单」的目标名单可直接选择已有统一名单，也可输入新名称，按简写或姓名匹配已有成员（匹配则更新，否则追加）。</li>
          <li><b>配置与名单绑定关系</b>：每个配置引用一个名单 ID；复制配置会沿用原名单引用，修改名单名称或删除成员不会使已排好的值日内容失效，因为值日内容保存的是成员姓名。</li>
        </ul>
    )"));
    help->addPage(QStringLiteral("编辑排班"), QStringLiteral(R"(
        <h2>编辑排班</h2>
        <h3>界面分区</h3>
        <ul>
          <li><b>左侧日历</b>：表格实现的日历，7 列从星期一到星期日，最多 30 周；工作区内的格子有底色区分。</li>
          <li><b>中间流程区</b>：顶部有「进入编辑 / 退出编辑」，下方按当前步骤显示第一步、第二步或第三步面板，底部为「上一步」「下一步」。非当前步骤的控件不会显示，其他步骤按钮不可操作。</li>
          <li><b>右侧名单与属性</b>：上方是当前关联名单的成员及值日次数列表，下方固定高度的「当前格子属性」面板。</li>
        </ul>
        <h3>查看与直接编辑（无需进入编辑模式）</h3>
        <ul>
          <li>单击日历格子可选中为当前日期并查看、编辑其属性；属性面板中的状态、成员和附加内容在任何模式下都可直接修改，失去焦点或回车后自动保存。</li>
          <li>状态可选择「正常 / 禁用」；选择禁用会清空该日的成员和附加内容，使当天成为后续批量操作的屏障。</li>
          <li>成员输入框支持名单成员的姓名、显示名或英文简写；输入缩写会自动转换为规范姓名（如输入 <code>zs</code> 会转换为对应成员），多人可用逗号、顿号、分号或空格分隔。也允许输入名单中不存在的成员，按原姓名保存并在右侧统计列表末尾显示“名单外”。</li>
          <li>附加内容为普通文本，可直接编辑。</li>
        </ul>
        <h3>分步编辑</h3>
        <ol>
          <li><b>第一步：选择工作区</b>：在日历上依次点击开始日期和结束日期，确定一个连续工作区；之后的批量操作只能作用于工作区内。展示范围与工作区是不同概念，修改展示范围不会改变已有工作区。点击「清除工作区」可取消当前工作区。</li>
          <li><b>第二步：选择要编辑的格子</b>：单击格子用于选中为当前格并查看属性；双击格子可切换该格是否被选中；也可以按住鼠标左键从起始格拖动到结束格进行矩形框选，框选采用反选 toggle 方式：拖动前已选中的格子作为基准，范围内未选中的变为选中、已选中的变为取消，范围外已有选择保持不变。选择范围可以是不连续的多个格子，但只能在工作区内选择。</li>
          <li><b>第三步：执行批量操作</b>：所有操作作用于第二步选中的格子（未选择时会提示）。</li>
        </ol>
        <h3>第三步操作说明</h3>
        <ul>
          <li><b>整体向前/向后平移</b>：只移动所选范围的内容，跳过禁用日期；平移后所选范围会一起移动。只有当目标超出工作区边界时才会弹出确认，询问是否丢弃超出工作区的部分内容。</li>
          <li><b>禁用选中</b>：把所选日期设为禁用，同时清空当天成员与附加内容。</li>
          <li><b>清除选中内容</b>：清空所选日期的成员和附加内容，但不改变其禁用状态。</li>
          <li><b>按名单顺序填入所选范围</b>：按当前名单的次序，只填充所选范围内的非禁用空格；可设置“周期天数”（同一个人连续值日的天数，1–30）和“每天人数”（每天安排的人数，1–50），并选择是否“循环填入”。勾选循环时名单用尽后从头循环；取消勾选后名单用尽即停止填充。</li>
          <li><b>批量编辑附加消息</b>：输入附加消息后，可对所选范围执行“替换”（输入为空则清除）、“追加”（用“；”连接原有内容）或“清除”；已禁用日期会被跳过。</li>
          <li><b>查找 / 替换</b>：可选择范围为“所选范围”或“工作区”。查找下一个会按日期顺序找到匹配的非禁用日期并将其设为当前格高亮，状态栏显示匹配序号；全部替换会替换范围内所有匹配日期的成员姓名和附加内容。成员姓名按姓名或缩写匹配，替换内容也支持缩写自动转换；替换内容留空可移除匹配内容。</li>
          <li><b>导入 / 导出选中内容</b>：点击「导出选中内容」会把所选日期导出为 JSON 文件（包含日期、禁用状态、成员姓名数组和附加消息）；点击「导入到选中内容」可选择该格式文件并导入覆盖当前配置的所选日期。若导出日期与当前所选日期完全一致则按日期匹配；否则按日期排序后依次对应到所选日期。导入内容中的禁用状态也会一并恢复，因此导入前请确认目标日期。</li>
          <li><b>随时退出编辑</b>：在任何步骤都可以点击「退出编辑」直接退出，不必等到第三步点击「完成」；退出后工作区与选择状态会清空，但所有已完成修改已自动保存。</li>
        </ul>
    )"));
    help->addPage(QStringLiteral("统计与常见问题"), QStringLiteral(R"(
        <h2>统计与常见问题</h2>
        <h3>成员统计与高亮</h3>
        <ul>
          <li>右侧名单列表按名单次序显示成员，并生成连续编号；名单中不存在的成员如果被手动填写到值日内容中，会以“名单外”标识显示在列表末尾，仍可参与统计。</li>
          <li>单击某位成员后，日历中以黄色高亮其在当前显示范围内的值日日期，右侧显示该成员的值日次数和日期列表。无论是否处于编辑模式，该统计功能都可用。</li>
          <li>成员的统计次数只覆盖当前显示范围，不包含范围外日期的值日。</li>
          <li>再次点击其他成员会切换高亮对象；可在非编辑模式下用于核对某人值日情况。</li>
        </ul>
        <h3>数据存储</h3>
        <ul>
          <li>数据按职责拆分保存，修改立即落盘：</li>
          <ul>
            <li><code>configs.json</code>：值日配置索引，仅保存配置 ID、名称、关联名单 ID 和启用状态；修改配置属性时只重写该文件。</li>
            <li><code>records/&lt;配置ID&gt;.json</code>：每个配置单独一份每日内容文件，按日期保存当天禁用状态、值日成员和附加消息；编辑排班时只重写对应配置的记录文件。删除配置时会同时删除对应记录文件。</li>
            <li><code>rosters/&lt;名单ID&gt;.json</code>：每份 OnDuty 独立名单单独一个文件，保存名单名称、成员和次序；与统一名单分开，复制名单会生成新的名单文件，只有点击导出才会写入统一名单。删除名单时会同时删除对应名单文件。</li>
            <li><code>settings.json</code>：由 WConfig 管理的插件设置。</li>
            <li><code>onduty.json</code>：今日内容快照，每个配置的 <code>days</code> 只写入今天日期对应的内容（root 中附带 <code>date</code> 字段）；在主数据变更或跨天后自动更新，不参与主数据读取。</li>
          </ul>
          <li>值日内容以成员姓名为准保存，不依赖名单成员 UUID；更换关联名单或删除名单成员后，已有值日姓名仍可显示。</li>
          <li>复制后的配置和名单均拥有独立 ID；配置的每日内容独立，修改副本不会影响原配置；复制配置默认沿用原关联名单，复制名单则会生成独立名单副本。</li>
        </ul>
        <h3>常见问题</h3>
        <ul>
          <li><b>为什么日历显示不全 30 周？</b> 日历会尽量自动压缩行高和字号以适应当前窗口；若窗口过小，部分周可能需要放大窗口查看。最多只显示 30 周。</li>
          <li><b>如何取消禁用某一天？</b> 单击该日期，在右侧「当前格子属性」中把状态改为「正常」即可；之后可重新编辑成员和附加内容。禁用时内容已清空，因此取消禁用与清除内容的效果类似，批量操作中只保留“禁用选中”与“清除选中内容”两个按钮。</li>
          <li><b>为什么某些日期不能被填充或平移？</b> 这些日期是禁用日期，会作为整体编辑的屏障被跳过；需要先取消禁用（在属性面板把状态改为正常）。</li>
          <li><b>为什么开始/结束日期和我输入的不一样？</b> 开始日期会自动调整为所选周的周一，结束日期自动调整为所选周的周日；超过 30 周会自动截取到 30 周。</li>
          <li><b>为什么修改名单名称或删除名单成员后历史排班还在？</b> 值日内容保存成员姓名而非 UUID，因此名单变动不会破坏已排内容。</li>
        </ul>
    )"));
    m_stack->addWidget(help);
    m_stack->addWidget(buildSettingsPage());

    m_sidebar->addNavItem(QStringLiteral(":/onduty/icons/home.svg"),
                          QStringLiteral("主界面"));
    m_sidebar->addNavItem(QStringLiteral(":/onduty/icons/edit.svg"),
                          QStringLiteral("编辑"));
    m_sidebar->addNavItem(QStringLiteral(":/onduty/icons/config.svg"),
                          QStringLiteral("配置"));
    m_sidebar->addFooterItem(QStringLiteral(":/wecore/icons/help.svg"),
                             QStringLiteral("帮助"));
    m_sidebar->addFooterItem(QStringLiteral(":/onduty/icons/settings.svg"),
                             QStringLiteral("设置"));
    m_sidebar->connectStack(m_stack);

    root->addWidget(m_sidebar);
    root->addWidget(m_stack, 1);

    connect(m_sidebar, &NavSideBar::itemActivated, this, [this](int index) {
        if (index == kIndexMain)
            m_mainPage->refresh();
        else if (index == kIndexEdit)
            m_editPage->refresh();
        else if (index == kIndexConfig)
            m_configPage->refresh();
    });
    connect(m_store, &OnDutyStore::changed, this, [this]() {
        m_mainPage->refresh();
        m_editPage->refresh();
        m_configPage->refresh();
    });
    connect(m_configPage, &OnDutyConfigPage::rosterEdited, this, [this]() {
        m_mainPage->refresh();
        m_editPage->refresh();
    });
}

QWidget *OnDutyPage::buildSettingsPage() {
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    auto *configWidget =
        new we::config::WConfigWidget(m_store->settingsConfig(), page);
    configWidget->setWindowFlags(Qt::Widget);
    configWidget->setItemAdjuster(
        QStringLiteral("About"), QStringLiteral("Content"),
        [](we::config::WConfigItemWidget *item) {
            QWidget *host = item ? item->editorWidget() : nullptr;
            if (!host || !host->layout() || host->layout()->count() > 0)
                return;
            host->layout()->addWidget(buildAboutPanel(host));
        });
    layout->addWidget(configWidget);
    connect(configWidget, &QDialog::accepted, this, [this]() {
        if (PPlugin && PPlugin->isActiveMainWidget())
            we::config::WCoreSettings::syncToHost(m_store->settingsConfig());
    });
    connect(configWidget, &QDialog::rejected, configWidget,
            [configWidget]() { configWidget->show(); });
    return page;
}
