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

class QLabel;
class QPushButton;
class QSlider;

class DercoSettingsPage : public QWidget {
    Q_OBJECT

   public:
    explicit DercoSettingsPage(QWidget* parent = nullptr);

   signals:
    void updateRequested();

   private slots:
    void applyMemory();
    void moveGameData();
    void uninstallLauncher();
    void openAdvancedSettings();

   private:
    void buildUi();
    void refreshMemory();
    void refreshFolders();

    QSlider* m_memorySlider = nullptr;
    QLabel* m_memoryValue = nullptr;
    QLabel* m_launcherPath = nullptr;
    QLabel* m_gamePath = nullptr;
};
