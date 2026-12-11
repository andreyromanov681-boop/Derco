// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Derco - Minecraft Launcher
 *  Built on top of Prism Launcher.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "DercoServerHistory.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTime>

#include <algorithm>
#include <optional>

#include "FileSystem.h"
#include "minecraft/MinecraftInstance.h"

namespace {

constexpr const char* kStorageFile = "derco_servers.json";

struct LogConnection {
    QString address;
    QTime start;
};

std::optional<QTime> parseLogTime(const QString& line)
{
    // Vanilla log lines start with [HH:MM:SS]
    static const QRegularExpression re(QStringLiteral("^\\[(\\d{2}):(\\d{2}):(\\d{2})\\]"));
    auto match = re.match(line);
    if (!match.hasMatch())
        return std::nullopt;
    return QTime(match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt());
}

QString normalizeAddress(QString address)
{
    address = address.trimmed();
    if (address.endsWith(":25565"))
        address.chop(6);
    return address;
}

qint64 secondsBetween(const QTime& from, const QTime& to)
{
    qint64 secs = from.secsTo(to);
    if (secs < 0)
        secs += 24 * 60 * 60;
    // Ignore obviously bogus sessions (longer than a day).
    if (secs > 12 * 60 * 60)
        return 0;
    return secs;
}

void accumulateLogFile(const QFileInfo& info, QHash<QString, qint64>& totals)
{
    QFile file(info.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    static const QRegularExpression connectRe(QStringLiteral("Connecting to ([^, ]+)(?:, (\\d+))?"));
    static const QRegularExpression disconnectRe(
        QStringLiteral("Disconnected from server|Connection lost|Lost connection|Stopping!|Stopping /|Stopping\\\\"));

    std::optional<QString> currentAddress;
    QTime currentStart;
    QTime lastSeen;

    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine());
        auto time = parseLogTime(line);
        if (!time)
            continue;
        lastSeen = *time;

        if (auto match = connectRe.match(line); match.hasMatch()) {
            QString address = match.captured(1);
            const QString port = match.captured(2);
            if (!port.isEmpty() && port != QStringLiteral("25565"))
                address += ':' + port;
            address = normalizeAddress(address);

            if (currentAddress)
                totals[*currentAddress] += secondsBetween(currentStart, *time);

            currentAddress = address;
            currentStart = *time;
        } else if (disconnectRe.match(line).hasMatch() && currentAddress) {
            totals[*currentAddress] += secondsBetween(currentStart, *time);
            currentAddress.reset();
        }
    }

    // latest.log may still contain an open session; count it up to the last log line.
    if (currentAddress && lastSeen.isValid())
        totals[*currentAddress] += secondsBetween(currentStart, lastSeen);
}

}  // namespace

namespace DercoServerHistory {

QString storagePath(MinecraftInstance* instance)
{
    return FS::PathCombine(instance->instanceRoot(), kStorageFile);
}

QList<DercoServer> load(MinecraftInstance* instance)
{
    QList<DercoServer> servers;

    QFile file(storagePath(instance));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const auto doc = QJsonDocument::fromJson(file.readAll());
        for (const auto& value : doc.array()) {
            const auto obj = value.toObject();
            DercoServer server;
            server.name = obj.value(QStringLiteral("name")).toString();
            server.address = normalizeAddress(obj.value(QStringLiteral("address")).toString());
            server.playtimeSeconds = static_cast<qint64>(obj.value(QStringLiteral("playtime")).toDouble());
            server.lastJoined = static_cast<qint64>(obj.value(QStringLiteral("lastJoined")).toDouble());
            if (!server.address.isEmpty())
                servers.append(server);
        }
    }

    // Recompute playtime from the game logs so it stays accurate even after long sessions.
    QHash<QString, qint64> totals;
    QDir logsDir(FS::PathCombine(instance->gameRoot(), QStringLiteral("logs")));
    if (logsDir.exists()) {
        const auto entries = logsDir.entryInfoList({ QStringLiteral("*.log") }, QDir::Files, QDir::Name);
        for (const auto& entry : entries)
            accumulateLogFile(entry, totals);
    }

    for (auto& server : servers) {
        if (totals.contains(server.address))
            server.playtimeSeconds = std::max(server.playtimeSeconds, totals.value(server.address));
    }

    std::sort(servers.begin(), servers.end(), [](const DercoServer& a, const DercoServer& b) {
        if (a.lastJoined != b.lastJoined)
            return a.lastJoined > b.lastJoined;
        return a.playtimeSeconds > b.playtimeSeconds;
    });

    return servers;
}

void save(MinecraftInstance* instance, const QList<DercoServer>& servers)
{
    QJsonArray array;
    for (const auto& server : servers) {
        QJsonObject obj;
        obj.insert(QStringLiteral("name"), server.name);
        obj.insert(QStringLiteral("address"), server.address);
        obj.insert(QStringLiteral("playtime"), static_cast<double>(server.playtimeSeconds));
        obj.insert(QStringLiteral("lastJoined"), static_cast<double>(server.lastJoined));
        array.append(obj);
    }

    QFile file(storagePath(instance));
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    }
}

void recordJoin(MinecraftInstance* instance, const QString& address, const QString& name)
{
    const QString normalized = normalizeAddress(address);
    if (normalized.isEmpty())
        return;

    auto servers = load(instance);
    bool found = false;
    for (auto& server : servers) {
        if (server.address.compare(normalized, Qt::CaseInsensitive) == 0) {
            server.lastJoined = QDateTime::currentSecsSinceEpoch();
            if (!name.isEmpty())
                server.name = name;
            found = true;
            break;
        }
    }
    if (!found) {
        DercoServer server;
        server.address = normalized;
        server.name = name.isEmpty() ? normalized : name;
        server.lastJoined = QDateTime::currentSecsSinceEpoch();
        servers.prepend(server);
    }

    save(instance, servers);
}

QString formatPlaytime(qint64 seconds)
{
    if (seconds <= 0)
        return QStringLiteral("0 мин");
    const qint64 hours = seconds / 3600;
    const qint64 minutes = (seconds % 3600) / 60;
    if (hours > 0)
        return QStringLiteral("%1 ч %2 мин").arg(hours).arg(minutes);
    if (minutes > 0)
        return QStringLiteral("%1 мин").arg(minutes);
    return QStringLiteral("<1 мин");
}

}  // namespace DercoServerHistory
