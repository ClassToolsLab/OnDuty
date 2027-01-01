/**
 * @file ondutystore.h
 * @brief 值日数据存储：配置、独立名单、值日内容与插件设置的读写接口。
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
#ifndef ONDUTYSTORE_H
#define ONDUTYSTORE_H

#include "RosterCore/RosterDomain.h"

#include <QDate>
#include <QHash>
#include <QList>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>

namespace we::config {
class WConfig;
class WConfigTemplate;
}

struct DutyDay {
    /// 值日成员名称列表（直接存储姓名，不依赖名单成员 UUID）。
    QStringList members;
    QString note;
    bool disabled = false;

    bool hasContent() const {
        return !members.isEmpty() || !note.trimmed().isEmpty();
    }
    bool isEmpty() const { return !disabled && !hasContent(); }
};

struct DutyConfig {
    QString id;
    QString name;
    QString rosterId;
    bool enabled = true;
    QMap<QDate, DutyDay> days;
};

class OnDutyStore : public QObject {
    Q_OBJECT
public:
    explicit OnDutyStore(const QString &dataDir, const QString &configDir,
                         QObject *parent = nullptr);
    ~OnDutyStore() override;

    QList<DutyConfig> configs() const { return m_configs; }
    DutyConfig *config(const QString &id);
    const DutyConfig *config(const QString &id) const;
    QString addConfig(const QString &name = QString(), const QString &rosterId = QString());
    QString duplicateConfig(const QString &id);
    void removeConfig(const QString &id);
    void commit();

    DutyDay day(const QString &configId, const QDate &date) const;
    void setDay(const QString &configId, const QDate &date, const DutyDay &day);
    void setDays(const QString &configId, const QMap<QDate, DutyDay> &days);

    QList<rt::Roster> rosters() const { return m_rosters; }
    rt::Roster roster(const QString &id) const;
    QString newRosterId() const;
    QString newMemberId(const rt::Roster &roster) const;
    QString addRoster(const rt::Roster &roster);
    QString duplicateRoster(const QString &id);
    void saveRoster(const rt::Roster &roster);
    void removeRoster(const QString &id);
    /// 将输入的名称/缩写规范为名单中的显示姓名；名单中不存在则原样保留。
    static QString canonicalMemberName(const rt::Roster &roster, const QString &token);
    static QStringList parseMembers(const rt::Roster &roster, const QString &text);

    we::config::WConfig *settingsConfig() const { return m_settingsConfig; }
    QString dataDir() const { return m_dataDir; }

signals:
    void changed();

private:
    QString todayExportFilePath() const;
    QString configsFilePath() const;
    QString recordsDirPath() const;
    QString recordsFilePath(const QString &configId) const;
    QString rostersDirPath() const;
    QString rosterFilePath(const QString &rosterId) const;
    QString settingsFilePath() const;
    void buildSettings();
    void load();
    void loadRosters();
    bool saveConfigs() const;
    bool saveConfigDays(const QString &configId) const;
    bool saveRosterFile(const rt::Roster &roster) const;
    void writeTodayExport();
    void ensureDefaultConfig();

    QString m_dataDir;
    QString m_configDir;
    QList<DutyConfig> m_configs;
    QList<rt::Roster> m_rosters;
    QDate m_lastTodayExportDate;
    we::config::WConfigTemplate *m_settingsTemplate = nullptr;
    we::config::WConfig *m_settingsConfig = nullptr;
};

#endif // ONDUTYSTORE_H
