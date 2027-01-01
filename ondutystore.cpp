/**
 * @file ondutystore.cpp
 * @brief 值日数据存储实现：配置与名单的持久化、设置项构建及名称规范化。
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
#include "ondutystore.h"

#include "WECore/config/WConfig.h"
#include "WECore/config/WConfigTemplate.h"
#include "WECore/config/WCoreSettings.h"
#include "WECore/def/wedef.h"
#include "WECore/plugin/wplugin.h"
#include "WECore/plugin/wplugindata.h"
#include "WECore/style/wstyle.h"

using namespace we;

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUuid>

namespace {
constexpr auto kFileName = "onduty.json";
constexpr auto kRostersFileName = "rosters.json";
constexpr auto kSettingsFileName = "settings.json";
constexpr auto kVersion = 1;

QString newId() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString dateKey(const QDate &date) {
    return date.toString(Qt::ISODate);
}

QJsonObject dayToJson(const DutyDay &day) {
    QJsonObject o;
    o["disabled"] = day.disabled;
    QJsonArray members;
    for (const QString &name : day.members)
        members.append(name);
    o["members"] = members;
    o["note"] = day.note;
    return o;
}

DutyDay dayFromJson(const QJsonObject &o) {
    DutyDay day;
    day.disabled = o.value("disabled").toBool(false);
    for (const QJsonValue &v : o.value("members").toArray()) {
        const QString name = v.toString().trimmed();
        if (!name.isEmpty() && !day.members.contains(name))
            day.members.append(name);
    }
    day.note = o.value("note").toString();
    if (day.disabled) {
        day.members.clear();
        day.note.clear();
    }
    return day;
}
} // namespace

OnDutyStore::OnDutyStore(const QString &dataDir, const QString &configDir,
                         QObject *parent)
    : QObject(parent), m_dataDir(dataDir), m_configDir(configDir) {
    if (m_configDir.isEmpty())
        m_configDir = m_dataDir;
    QDir().mkpath(m_dataDir);
    QDir().mkpath(m_configDir);
    buildSettings();
    load();
}

OnDutyStore::~OnDutyStore() {
    delete m_settingsConfig;
    m_settingsConfig = nullptr;
    delete m_settingsTemplate;
    m_settingsTemplate = nullptr;
}

QString OnDutyStore::filePath() const {
    return QDir(m_dataDir).filePath(QString::fromLatin1(kFileName));
}

QString OnDutyStore::rostersFilePath() const {
    return QDir(m_dataDir).filePath(QString::fromLatin1(kRostersFileName));
}

QString OnDutyStore::settingsFilePath() const {
    return QDir(m_configDir).filePath(QString::fromLatin1(kSettingsFileName));
}

void OnDutyStore::buildSettings() {
    using namespace we::config;
    m_settingsTemplate = new WConfigTemplate;
    m_settingsTemplate->setViewerMeta(QString(), QStringLiteral("值日"),
                                      QStringLiteral("值日插件设置"));
    m_settingsTemplate->addCustom("About", "Content", QStringLiteral("display"));
    m_settingsTemplate->setViewerMeta("About", QStringLiteral("关于"),
                                      QStringLiteral("版本、作者与项目主页"));
    if (PPlugin &&
        (PPlugin->isActiveMainWidget() ||
         PPlugin->initArg() == QStringLiteral("start"))) {
        WCoreSettings::buildTemplate(*m_settingsTemplate);
        we::style::WStyle::buildTemplate(
            *m_settingsTemplate,
            QString::fromLatin1(we::Consts::Config::Style));
    }
    m_settingsConfig = new WConfig(this);
    m_settingsConfig->initialize(settingsFilePath(), m_settingsTemplate);
    if (!QFileInfo::exists(settingsFilePath()))
        m_settingsConfig->save();
}

void OnDutyStore::loadRosters() {
    m_rosters.clear();
    QFile file(rostersFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!doc.isObject())
        return;
    for (const QJsonValue &rv : doc.object().value("rosters").toArray()) {
        const QJsonObject ro = rv.toObject();
        rt::Roster roster;
        roster.id = ro.value("id").toString();
        if (roster.id.isEmpty())
            roster.id = newId();
        roster.name = ro.value("name").toString(QStringLiteral("名单"));
        for (const QJsonValue &mv : ro.value("members").toArray()) {
            const QJsonObject mo = mv.toObject();
            rt::RosterMember member;
            member.id = mo.value("id").toString();
            if (member.id.isEmpty())
                member.id = newId();
            member.zhName = mo.value("zhName").toString();
            member.enName = mo.value("enName").toString();
            roster.members.append(member);
        }
        m_rosters.append(roster);
    }
}

bool OnDutyStore::saveRosters() const {
    QJsonArray rosters;
    for (const rt::Roster &roster : m_rosters) {
        QJsonObject ro;
        ro["id"] = roster.id;
        ro["name"] = roster.name;
        QJsonArray members;
        for (const rt::RosterMember &m : roster.members) {
            QJsonObject mo;
            mo["id"] = m.id;
            mo["zhName"] = m.zhName;
            mo["enName"] = m.enName;
            members.append(mo);
        }
        ro["members"] = members;
        rosters.append(ro);
    }
    QJsonObject root;
    root["version"] = kVersion;
    root["rosters"] = rosters;
    QDir().mkpath(m_dataDir);
    QSaveFile file(rostersFilePath());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}

void OnDutyStore::load() {
    m_configs.clear();
    loadRosters();
    QFile file(filePath());
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        file.close();
        if (doc.isObject()) {
            const QJsonObject root = doc.object();
            for (const QJsonValue &cv : root.value("configs").toArray()) {
                const QJsonObject co = cv.toObject();
                DutyConfig config;
                config.id = co.value("id").toString();
                if (config.id.isEmpty())
                    config.id = newId();
                config.name = co.value("name").toString(QStringLiteral("值日配置"));
                config.rosterId = co.value("rosterId").toString();
                config.enabled = co.value("enabled").toBool(true);
                const QJsonObject days = co.value("days").toObject();
                for (auto it = days.constBegin(); it != days.constEnd(); ++it) {
                    const QDate date = QDate::fromString(it.key(), Qt::ISODate);
                    if (!date.isValid())
                        continue;
                    config.days.insert(date, dayFromJson(it.value().toObject()));
                }
                m_configs.append(config);
            }
        }
    }
    ensureDefaultConfig();
}

void OnDutyStore::ensureDefaultConfig() {
    if (!m_configs.isEmpty())
        return;
    DutyConfig config;
    config.id = newId();
    config.name = QStringLiteral("默认值日配置");
    config.rosterId = m_rosters.isEmpty() ? QString() : m_rosters.first().id;
    config.enabled = true;
    m_configs.append(config);
    save();
}

bool OnDutyStore::save() const {
    QJsonArray configs;
    for (const DutyConfig &config : m_configs) {
        QJsonObject co;
        co["id"] = config.id;
        co["name"] = config.name;
        co["rosterId"] = config.rosterId;
        co["enabled"] = config.enabled;
        QJsonObject days;
        for (auto it = config.days.constBegin(); it != config.days.constEnd(); ++it) {
            if (it.value().isEmpty())
                continue;
            days.insert(dateKey(it.key()), dayToJson(it.value()));
        }
        co["days"] = days;
        configs.append(co);
    }
    QJsonObject root;
    root["version"] = kVersion;
    root["configs"] = configs;
    QDir().mkpath(m_dataDir);
    QSaveFile file(filePath());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}

DutyConfig *OnDutyStore::config(const QString &id) {
    for (DutyConfig &c : m_configs)
        if (c.id == id)
            return &c;
    return nullptr;
}

const DutyConfig *OnDutyStore::config(const QString &id) const {
    for (const DutyConfig &c : m_configs)
        if (c.id == id)
            return &c;
    return nullptr;
}

QString OnDutyStore::addConfig(const QString &name, const QString &rosterId) {
    DutyConfig config;
    config.id = newId();
    config.name = name.trimmed().isEmpty()
                      ? QStringLiteral("值日配置 %1").arg(m_configs.size() + 1)
                      : name.trimmed();
    config.rosterId = rosterId;
    if (config.rosterId.isEmpty()) {
        if (!m_rosters.isEmpty())
            config.rosterId = m_rosters.first().id;
    }
    config.enabled = true;
    m_configs.append(config);
    commit();
    return config.id;
}

QString OnDutyStore::duplicateConfig(const QString &id) {
    const DutyConfig *source = config(id);
    if (!source)
        return QString();
    DutyConfig copy = *source;
    copy.id = newId();
    const QString base = source->name.trimmed().isEmpty()
                             ? QStringLiteral("值日配置")
                             : source->name.trimmed();
    QString name = QStringLiteral("%1 副本").arg(base);
    int suffix = 2;
    for (;;) {
        bool conflict = false;
        for (const DutyConfig &c : m_configs) {
            if (c.name == name) {
                conflict = true;
                break;
            }
        }
        if (!conflict)
            break;
        name = QStringLiteral("%1 副本 %2").arg(base).arg(suffix++);
    }
    copy.name = name;
    m_configs.append(copy);
    commit();
    return copy.id;
}

void OnDutyStore::removeConfig(const QString &id) {
    for (int i = 0; i < m_configs.size(); ++i) {
        if (m_configs.at(i).id == id) {
            m_configs.removeAt(i);
            ensureDefaultConfig();
            commit();
            return;
        }
    }
}

void OnDutyStore::commit() {
    save();
    emit changed();
}

DutyDay OnDutyStore::day(const QString &configId, const QDate &date) const {
    const DutyConfig *c = config(configId);
    if (!c)
        return DutyDay();
    return c->days.value(date);
}

void OnDutyStore::setDay(const QString &configId, const QDate &date, const DutyDay &day) {
    QMap<QDate, DutyDay> one;
    one.insert(date, day);
    setDays(configId, one);
}

void OnDutyStore::setDays(const QString &configId, const QMap<QDate, DutyDay> &days) {
    DutyConfig *c = config(configId);
    if (!c)
        return;
    for (auto it = days.constBegin(); it != days.constEnd(); ++it) {
        if (it.value().isEmpty())
            c->days.remove(it.key());
        else
            c->days.insert(it.key(), it.value());
    }
    commit();
}

rt::Roster OnDutyStore::roster(const QString &id) const {
    for (const rt::Roster &r : m_rosters) {
        if (r.id == id)
            return r;
    }
    return rt::Roster();
}

QString OnDutyStore::newRosterId() const {
    const QString id = newId();
    for (const rt::Roster &r : m_rosters) {
        if (r.id == id)
            return newRosterId();
    }
    return id;
}

QString OnDutyStore::newMemberId(const rt::Roster &roster) const {
    const QString id = newId();
    if (rt::findMember(roster, id))
        return newMemberId(roster);
    return id;
}

QString OnDutyStore::addRoster(const rt::Roster &roster) {
    rt::Roster copy = roster;
    if (copy.id.isEmpty())
        copy.id = newRosterId();
    bool replaced = false;
    for (int i = 0; i < m_rosters.size(); ++i) {
        if (m_rosters.at(i).id == copy.id) {
            m_rosters[i] = copy;
            replaced = true;
            break;
        }
    }
    if (!replaced)
        m_rosters.append(copy);
    saveRosters();
    return copy.id;
}

QString OnDutyStore::duplicateRoster(const QString &id) {
    rt::Roster copy;
    for (const rt::Roster &r : m_rosters) {
        if (r.id == id) {
            copy = r;
            break;
        }
    }
    if (copy.id.isEmpty())
        return QString();
    copy.id = newRosterId();
    const QString base = copy.name.trimmed().isEmpty()
                             ? QStringLiteral("名单")
                             : copy.name.trimmed();
    QString name = QStringLiteral("%1 副本").arg(base);
    int suffix = 2;
    for (;;) {
        bool conflict = false;
        for (const rt::Roster &r : m_rosters) {
            if (r.name == name) {
                conflict = true;
                break;
            }
        }
        if (!conflict)
            break;
        name = QStringLiteral("%1 副本 %2").arg(base).arg(suffix++);
    }
    copy.name = name;
    return addRoster(copy);
}

void OnDutyStore::saveRoster(const rt::Roster &roster) {
    addRoster(roster);
}

void OnDutyStore::removeRoster(const QString &id) {
    for (int i = 0; i < m_rosters.size(); ++i) {
        if (m_rosters.at(i).id == id) {
            m_rosters.removeAt(i);
            break;
        }
    }
    for (DutyConfig &c : m_configs) {
        if (c.rosterId == id)
            c.rosterId.clear();
    }
    saveRosters();
    commit();
}

QString OnDutyStore::canonicalMemberName(const rt::Roster &roster, const QString &token) {
    const QString raw = token.trimmed();
    if (raw.isEmpty())
        return QString();
    for (const rt::RosterMember &m : roster.members) {
        if (m.enName.compare(raw, Qt::CaseInsensitive) == 0 ||
            m.zhName.compare(raw, Qt::CaseInsensitive) == 0 ||
            rt::memberDisplayName(m).compare(raw, Qt::CaseInsensitive) == 0) {
            const QString display = rt::memberDisplayName(m).trimmed();
            return display.isEmpty() ? raw : display;
        }
    }
    return raw;
}

QStringList OnDutyStore::parseMembers(const rt::Roster &roster, const QString &text) {
    QStringList out;
    const QStringList tokens = text.split(QRegularExpression(QStringLiteral("[,，、;；\\s]+")),
                                          Qt::SkipEmptyParts);
    for (const QString &token : tokens) {
        const QString name = canonicalMemberName(roster, token);
        if (!name.isEmpty() && !out.contains(name))
            out.append(name);
    }
    return out;
}
