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

#include <QWidget>

class QGridLayout;
class QLabel;
class QScrollArea;

class DercoBuildsPage : public QWidget {
    Q_OBJECT

   public:
    explicit DercoBuildsPage(QWidget* parent = nullptr);

   signals:
    void createBuildRequested();
    void openBuildRequested(const QString& instanceId);
    void launchBuildRequested(const QString& instanceId);

   public slots:
    void refresh();

   private:
    void buildUi();
    void clearCards();

    QGridLayout* m_grid = nullptr;
    QLabel* m_empty = nullptr;
    QScrollArea* m_scroll = nullptr;
};
