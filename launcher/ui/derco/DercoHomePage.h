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

#include <QHash>
#include <QWidget>
#include <memory>

#include "minecraft/skins/SkinModel.h"
#include "ui/dialogs/skins/draw/SkinOpenGLWindow.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QVBoxLayout;
class MinecraftAccount;
class MinecraftInstance;

class DercoHomePage : public QWidget, public SkinProvider {
    Q_OBJECT

   public:
    explicit DercoHomePage(QWidget* parent = nullptr);
    ~DercoHomePage() override = default;

    SkinModel* getSelectedSkin() override;
    QHash<QString, QImage> capes() override { return {}; }

   signals:
    void launchRequested(const QString& instanceId, const QString& serverAddress);
    void accountsRequested();

   public slots:
    void refresh();

   private slots:
    void accountChanged(int index);
    void buildChanged(int index);
    void nicknameEdited(const QString& nickname);
    void launchClicked();
    void playServer(const QString& address);

   private:
    void buildUi();
    void refreshAccounts();
    void refreshBuilds();
    void refreshServers();
    void updateSkin();
    MinecraftAccount* currentAccount() const;
    MinecraftInstance* currentInstance() const;

    QComboBox* m_accountCombo = nullptr;
    QLabel* m_accountType = nullptr;
    QLabel* m_skinFallback = nullptr;
    QWidget* m_skinHost = nullptr;
    SkinOpenGLWindow* m_skinPreview = nullptr;
    std::unique_ptr<SkinModel> m_skin;

    QComboBox* m_buildCombo = nullptr;
    QLineEdit* m_nickname = nullptr;
    QListWidget* m_servers = nullptr;
    QLabel* m_serversEmpty = nullptr;
    QPushButton* m_playButton = nullptr;

    bool m_updating = false;
};
