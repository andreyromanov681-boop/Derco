// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Derco - Minecraft Launcher
 *  Built on top of Prism Launcher.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#pragma once

#include <QList>
#include <QString>

class MinecraftInstance;

struct DercoServer {
    QString name;
    QString address;
    qint64 playtimeSeconds = 0;
    qint64 lastJoined = 0;
};

namespace DercoServerHistory {

QString storagePath(MinecraftInstance* instance);

QList<DercoServer> load(MinecraftInstance* instance);

void save(MinecraftInstance* instance, const QList<DercoServer>& servers);

void recordJoin(MinecraftInstance* instance, const QString& address, const QString& name = {});

QString formatPlaytime(qint64 seconds);

}  // namespace DercoServerHistory
