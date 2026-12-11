// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Derco - Minecraft Launcher
 *  Built on top of Prism Launcher.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "DercoSettingsPage.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSlider>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QVBoxLayout>

#include "Application.h"
#include "BuildConfig.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"

namespace {

constexpr int kMinMemoryMb = 1024;
constexpr int kMaxMemoryMb = 65536;

QFrame* makeCard(QWidget* parent, const QString& title, QVBoxLayout*& layout)
{
    auto* card = new QFrame(parent);
    card->setObjectName("dercoCard");
    layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);

    auto* label = new QLabel(title, card);
    label->setObjectName("dercoSectionTitle");
    layout->addWidget(label);
    return card;
}

}  // namespace

DercoSettingsPage::DercoSettingsPage(QWidget* parent) : QWidget(parent)
{
    buildUi();
    refreshMemory();
    refreshFolders();
}

void DercoSettingsPage::buildUi()
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);

    auto* content = new QWidget(scroll);
    auto* root = new QVBoxLayout(content);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(16);

    // Memory
    QVBoxLayout* memoryLayout = nullptr;
    auto* memoryCard = makeCard(content, tr("Память"), memoryLayout);
    root->addWidget(memoryCard);

    auto* memoryHint = new QLabel(tr("Слайдер задаёт объём RAM для всех сборок сразу."), memoryCard);
    memoryHint->setObjectName("dercoMuted");
    memoryLayout->addWidget(memoryHint);

    auto* memoryRow = new QHBoxLayout;
    m_memorySlider = new QSlider(Qt::Horizontal, memoryCard);
    m_memorySlider->setRange(kMinMemoryMb, kMaxMemoryMb);
    m_memorySlider->setSingleStep(512);
    m_memorySlider->setPageStep(1024);
    memoryRow->addWidget(m_memorySlider, 1);

    m_memoryValue = new QLabel(memoryCard);
    m_memoryValue->setMinimumWidth(100);
    m_memoryValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    memoryRow->addWidget(m_memoryValue);
    memoryLayout->addLayout(memoryRow);

    auto* applyMemory = new QPushButton(tr("Применить ко всем сборкам"), memoryCard);
    applyMemory->setObjectName("dercoPrimary");
    connect(applyMemory, &QPushButton::clicked, this, &DercoSettingsPage::applyMemory);
    connect(m_memorySlider, &QSlider::valueChanged, this, [this](int value) {
        m_memoryValue->setText(tr("%1 ГБ").arg(QString::number(value / 1024.0, 'f', value % 1024 == 0 ? 0 : 1)));
    });
    memoryLayout->addWidget(applyMemory);

    // Folders
    QVBoxLayout* folderLayout = nullptr;
    auto* folderCard = makeCard(content, tr("Папки"), folderLayout);
    root->addWidget(folderCard);

    auto* folderHint =
        new QLabel(tr("Игра хранится отдельно от файлов лаунчера: сборки и скины лежат в папке game."), folderCard);
    folderHint->setObjectName("dercoMuted");
    folderHint->setWordWrap(true);
    folderLayout->addWidget(folderHint);

    m_launcherPath = new QLabel(folderCard);
    m_launcherPath->setTextInteractionFlags(Qt::TextSelectableByMouse);
    folderLayout->addWidget(m_launcherPath);

    m_gamePath = new QLabel(folderCard);
    m_gamePath->setTextInteractionFlags(Qt::TextSelectableByMouse);
    folderLayout->addWidget(m_gamePath);

    auto* moveButton = new QPushButton(tr("Переместить игровые данные в game/"), folderCard);
    connect(moveButton, &QPushButton::clicked, this, &DercoSettingsPage::moveGameData);
    folderLayout->addWidget(moveButton);

    // Application
    QVBoxLayout* appLayout = nullptr;
    auto* appCard = makeCard(content, tr("Лаунчер"), appLayout);
    root->addWidget(appCard);

    auto* version = new QLabel(
        tr("Derco %1.%2.%3").arg(BuildConfig.VERSION_MAJOR).arg(BuildConfig.VERSION_MINOR).arg(BuildConfig.VERSION_PATCH),
        appCard);
    version->setObjectName("dercoMuted");
    appLayout->addWidget(version);

    auto* appButtons = new QHBoxLayout;
    auto* update = new QPushButton(tr("Обновиться"), appCard);
    update->setObjectName("dercoPrimary");
    connect(update, &QPushButton::clicked, this, &DercoSettingsPage::updateRequested);
    appButtons->addWidget(update);

    auto* advanced = new QPushButton(tr("Дополнительные настройки"), appCard);
    connect(advanced, &QPushButton::clicked, this, &DercoSettingsPage::openAdvancedSettings);
    appButtons->addWidget(advanced);
    appLayout->addLayout(appButtons);

    auto* uninstall = new QPushButton(tr("Удалить лаунчер"), appCard);
    uninstall->setObjectName("dercoDanger");
    connect(uninstall, &QPushButton::clicked, this, &DercoSettingsPage::uninstallLauncher);
    appLayout->addWidget(uninstall);

    root->addStretch(1);
    scroll->setWidget(content);
}

void DercoSettingsPage::refreshMemory()
{
    const int value = qBound(kMinMemoryMb, APPLICATION->settings()->get("MaxMemAlloc").toInt(), kMaxMemoryMb);
    QSignalBlocker blocker(m_memorySlider);
    m_memorySlider->setValue(value);
    m_memoryValue->setText(tr("%1 ГБ").arg(QString::number(value / 1024.0, 'f', value % 1024 == 0 ? 0 : 1)));
}

void DercoSettingsPage::refreshFolders()
{
    const QString launcherDir = QDir(APPLICATION->dataRoot()).absolutePath();
    const QString gameDir = QDir(FS::PathCombine(launcherDir, QStringLiteral("game"))).absolutePath();
    m_launcherPath->setText(tr("Лаунчер: %1").arg(launcherDir));
    m_gamePath->setText(tr("Игра: %1").arg(gameDir));
}

void DercoSettingsPage::applyMemory()
{
    const int mb = m_memorySlider->value();
    APPLICATION->settings()->set("MaxMemAlloc", mb);
    APPLICATION->settings()->set("MinMemAlloc", qMin(512, mb));

    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); ++i) {
        auto* instance = instances->at(i);
        if (!instance)
            continue;
        // Let every build inherit the global value instead of overriding it.
        instance->settings()->set("OverrideMemory", false);
    }

    QMessageBox::information(this, tr("Память"), tr("Для всех сборок установлено %1 ГБ RAM.").arg(mb / 1024.0, 0, 'f', 1));
}

void DercoSettingsPage::moveGameData()
{
    const QString launcherDir = QDir(APPLICATION->dataRoot()).absolutePath();
    QDir launcher(launcherDir);
    const QString gameDir = launcher.filePath("game");
    if (!launcher.mkpath("game")) {
        QMessageBox::warning(this, tr("Папки"), tr("Не удалось создать папку %1.").arg(gameDir));
        return;
    }

    QStringList problems;
    auto moveFolder = [&](const QString& name) {
        const QString source = launcher.filePath(name);
        const QString target = QDir(gameDir).filePath(name);
        if (!QFileInfo::exists(source) || QFileInfo::exists(target))
            return;
        if (!QDir().rename(source, target))
            problems << name;
    };

    // Instance and skin data are the parts that belong to the game.
    moveFolder(QStringLiteral("instances"));
    moveFolder(QStringLiteral("skins"));

    APPLICATION->settings()->set("InstanceDir", QStringLiteral("game/instances"));
    APPLICATION->settings()->set("SkinsDir", QStringLiteral("game/skins"));
    refreshFolders();

    if (!problems.isEmpty()) {
        QMessageBox::warning(this, tr("Папки"),
                             tr("Не удалось переместить: %1. Закройте игру и попробуйте снова.").arg(problems.join(", ")));
    } else {
        QMessageBox::information(this, tr("Папки"), tr("Игровые данные перенесены в %1.").arg(gameDir));
    }
}

void DercoSettingsPage::openAdvancedSettings()
{
    APPLICATION->ShowGlobalSettings(this, "global-settings");
}

void DercoSettingsPage::uninstallLauncher()
{
    const auto answer = QMessageBox::question(
        this, tr("Удалить лаунчер"),
        tr("Derco будет закрыт, а файлы лаунчера удалены. Сборки и настройки останутся на диске. Продолжить?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    const QString root = QDir(APPLICATION->root()).absolutePath();
    const QString scriptPath = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                                   .filePath(QStringLiteral("derco_uninstall.bat"));
    QFile script(scriptPath);
    if (!script.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Удалить лаунчер"), tr("Не удалось создать скрипт удаления."));
        return;
    }

    const QByteArray body = QStringLiteral("@echo off\r\n"
                                           "timeout /t 2 /nobreak >nul\r\n"
                                           "rmdir /s /q \"%1\"\r\n"
                                           "del \"%%~f0\"\r\n")
                                .arg(QDir::toNativeSeparators(root))
                                .toUtf8();
    script.write(body);
    script.close();

    QProcess::startDetached(QStringLiteral("cmd.exe"), { QStringLiteral("/c"), scriptPath });
    QApplication::quit();
}
