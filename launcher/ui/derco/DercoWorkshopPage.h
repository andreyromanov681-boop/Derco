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

class QComboBox;
class QLabel;
class QPushButton;

class DercoWorkshopPage : public QWidget {
    Q_OBJECT

   public:
    explicit DercoWorkshopPage(QWidget* parent = nullptr);

   signals:
    void createBuildRequested();

   public slots:
    void refresh();

   private slots:
    void openMods();
    void openResourcePacks();
    void openShaders();
    void openDataPacks();
    void openModpacks();

   private:
    void buildUi();
    void refreshInstances();
    QString platformId() const;
    class MinecraftInstance* currentInstance() const;

    QComboBox* m_instanceCombo = nullptr;
    QComboBox* m_platformCombo = nullptr;
    QLabel* m_hint = nullptr;
    QPushButton* m_mods = nullptr;
    QPushButton* m_resourcePacks = nullptr;
    QPushButton* m_shaders = nullptr;
    QPushButton* m_dataPacks = nullptr;
    QPushButton* m_modpacks = nullptr;
};
