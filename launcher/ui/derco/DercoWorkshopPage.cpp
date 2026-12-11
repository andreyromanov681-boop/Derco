// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Derco - Minecraft Launcher
 *  Built on top of Prism Launcher.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "DercoWorkshopPage.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "Application.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/mod/DataPackFolderModel.h"
#include "minecraft/mod/ModFolderModel.h"
#include "minecraft/mod/ResourcePackFolderModel.h"
#include "minecraft/mod/ShaderPackFolderModel.h"
#include "ui/dialogs/ResourceDownloadDialog.h"

namespace {

QPushButton* makeCategoryCard(QWidget* parent, const QString& title, const QString& subtitle, const QString& accent)
{
    auto* button = new QPushButton(parent);
    button->setObjectName("dercoWorkshopCard");
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(104);
    button->setText(QStringLiteral("%1\n%2").arg(title, subtitle));
    button->setStyleSheet(QStringLiteral("QPushButton#dercoWorkshopCard {"
                                         "  text-align: left;"
                                         "  padding: 16px;"
                                         "  font-size: 15px;"
                                         "  border: 1px solid #262C31;"
                                         "  border-left: 3px solid %1;"
                                         "  border-radius: 10px;"
                                         "  background-color: #15161B;"
                                         "}"
                                         "QPushButton#dercoWorkshopCard:hover {"
                                         "  border-color: %1;"
                                         "  background-color: #182018;"
                                         "}")
                              .arg(accent));
    return button;
}

}  // namespace

DercoWorkshopPage::DercoWorkshopPage(QWidget* parent) : QWidget(parent)
{
    buildUi();

    connect(APPLICATION->instances(), &InstanceList::rowsInserted, this, &DercoWorkshopPage::refresh);
    connect(APPLICATION->instances(), &InstanceList::rowsRemoved, this, &DercoWorkshopPage::refresh);
    connect(APPLICATION->instances(), &InstanceList::dataChanged, this, &DercoWorkshopPage::refresh);

    refresh();
}

void DercoWorkshopPage::buildUi()
{
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(16);

    // Catalog
    auto* catalogCard = new QFrame(this);
    catalogCard->setObjectName("dercoCard");
    auto* catalogLayout = new QVBoxLayout(catalogCard);
    catalogLayout->setContentsMargins(16, 16, 16, 16);
    catalogLayout->setSpacing(12);

    auto* title = new QLabel(tr("Мастерская"), catalogCard);
    title->setObjectName("dercoSectionTitle");
    catalogLayout->addWidget(title);

    auto* subtitle = new QLabel(tr("Моды, модпаки, шейдеры, ресурспаки и датапаки с Modrinth и CurseForge."), catalogCard);
    subtitle->setObjectName("dercoMuted");
    subtitle->setWordWrap(true);
    catalogLayout->addWidget(subtitle);

    auto* grid = new QGridLayout;
    grid->setSpacing(10);

    m_mods = makeCategoryCard(catalogCard, tr("Моды"), tr("Расширьте геймплей"), QStringLiteral("#2BFF88"));
    m_resourcePacks = makeCategoryCard(catalogCard, tr("Ресурспаки"), tr("Новый вид и звуки"), QStringLiteral("#00C853"));
    m_shaders = makeCategoryCard(catalogCard, tr("Шейдеры"), tr("Свет, тени и вода"), QStringLiteral("#FF8A00"));
    m_dataPacks = makeCategoryCard(catalogCard, tr("Датапаки"), tr("Измените мир"), QStringLiteral("#FF3D00"));
    m_modpacks = makeCategoryCard(catalogCard, tr("Модпаки"), tr("Готовая сборка целиком"), QStringLiteral("#2BFF88"));

    grid->addWidget(m_mods, 0, 0);
    grid->addWidget(m_resourcePacks, 0, 1);
    grid->addWidget(m_shaders, 1, 0);
    grid->addWidget(m_dataPacks, 1, 1);
    grid->addWidget(m_modpacks, 2, 0, 1, 2);
    catalogLayout->addLayout(grid);
    catalogLayout->addStretch(1);

    auto* platforms = new QLabel(tr("Источники: Modrinth • CurseForge"), catalogCard);
    platforms->setObjectName("dercoMuted");
    catalogLayout->addWidget(platforms);

    root->addWidget(catalogCard, 1);

    // Target panel
    auto* sideCard = new QFrame(this);
    sideCard->setObjectName("dercoCard");
    sideCard->setMinimumWidth(280);
    sideCard->setMaximumWidth(340);
    auto* sideLayout = new QVBoxLayout(sideCard);
    sideLayout->setContentsMargins(16, 16, 16, 16);
    sideLayout->setSpacing(10);

    auto* sideTitle = new QLabel(tr("Куда устанавливать"), sideCard);
    sideTitle->setObjectName("dercoSectionTitle");
    sideLayout->addWidget(sideTitle);

    auto* platformTitle = new QLabel(tr("Платформа"), sideCard);
    platformTitle->setObjectName("dercoSectionTitle");
    sideLayout->addWidget(platformTitle);

    m_platformCombo = new QComboBox(sideCard);
    m_platformCombo->addItem(QStringLiteral("Modrinth"), QStringLiteral("modrinth"));
    m_platformCombo->addItem(QStringLiteral("CurseForge"), QStringLiteral("flame"));
    sideLayout->addWidget(m_platformCombo);

    auto* instanceTitle = new QLabel(tr("Сборка"), sideCard);
    instanceTitle->setObjectName("dercoSectionTitle");
    sideLayout->addWidget(instanceTitle);

    m_instanceCombo = new QComboBox(sideCard);
    sideLayout->addWidget(m_instanceCombo);

    m_hint = new QLabel(tr("Выберите сборку. Фильтры версии и загрузчика подставятся автоматически."), sideCard);
    m_hint->setObjectName("dercoMuted");
    m_hint->setWordWrap(true);
    sideLayout->addWidget(m_hint);

    auto* createBuild = new QPushButton(tr("Создать сборку"), sideCard);
    createBuild->setObjectName("dercoPrimary");
    connect(createBuild, &QPushButton::clicked, this, &DercoWorkshopPage::createBuildRequested);
    sideLayout->addWidget(createBuild);

    sideLayout->addStretch(1);
    root->addWidget(sideCard);

    connect(m_mods, &QPushButton::clicked, this, &DercoWorkshopPage::openMods);
    connect(m_resourcePacks, &QPushButton::clicked, this, &DercoWorkshopPage::openResourcePacks);
    connect(m_shaders, &QPushButton::clicked, this, &DercoWorkshopPage::openShaders);
    connect(m_dataPacks, &QPushButton::clicked, this, &DercoWorkshopPage::openDataPacks);
    connect(m_modpacks, &QPushButton::clicked, this, &DercoWorkshopPage::openModpacks);
}

void DercoWorkshopPage::refresh()
{
    refreshInstances();

    const bool hasInstance = currentInstance() != nullptr;
    for (auto* button : { m_mods, m_resourcePacks, m_shaders, m_dataPacks }) {
        button->setEnabled(hasInstance);
    }
    m_hint->setVisible(!hasInstance);
}

void DercoWorkshopPage::refreshInstances()
{
    const QString previous = m_instanceCombo->currentData().toString();
    m_instanceCombo->clear();

    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); ++i) {
        auto* instance = instances->at(i);
        if (instance)
            m_instanceCombo->addItem(instance->name(), instance->id());
    }

    if (m_instanceCombo->count() == 0) {
        m_instanceCombo->addItem(tr("Нет сборок"));
        m_instanceCombo->setEnabled(false);
        return;
    }

    m_instanceCombo->setEnabled(true);
    int target = previous.isEmpty() ? 0 : m_instanceCombo->findData(previous);
    if (target < 0)
        target = 0;
    m_instanceCombo->setCurrentIndex(target);
}

MinecraftInstance* DercoWorkshopPage::currentInstance() const
{
    const QString id = m_instanceCombo->currentData().toString();
    if (id.isEmpty())
        return nullptr;
    return APPLICATION->instances()->getInstanceById(id);
}

QString DercoWorkshopPage::platformId() const
{
    return m_platformCombo ? m_platformCombo->currentData().toString() : QStringLiteral("modrinth");
}

void DercoWorkshopPage::openMods()
{
    if (auto* instance = currentInstance()) {
        auto* dialog = ResourceDownload::ResourceDownloadDialog::createMod(this, instance->loaderModList(), instance);
        dialog->selectPage(platformId());
        dialog->exec();
    }
}

void DercoWorkshopPage::openResourcePacks()
{
    if (auto* instance = currentInstance()) {
        auto* dialog =
            ResourceDownload::ResourceDownloadDialog::createResourcePack(this, instance->resourcePackList(), instance);
        dialog->selectPage(platformId());
        dialog->exec();
    }
}

void DercoWorkshopPage::openShaders()
{
    if (auto* instance = currentInstance()) {
        auto* dialog = ResourceDownload::ResourceDownloadDialog::createShaderPack(this, instance->shaderPackList(), instance);
        dialog->selectPage(platformId());
        dialog->exec();
    }
}

void DercoWorkshopPage::openDataPacks()
{
    if (auto* instance = currentInstance()) {
        auto* dialog = ResourceDownload::ResourceDownloadDialog::createDataPack(this, instance->dataPackList(), instance);
        dialog->selectPage(platformId());
        dialog->exec();
    }
}

void DercoWorkshopPage::openModpacks()
{
    emit createBuildRequested();
}
