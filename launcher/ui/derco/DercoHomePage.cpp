// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Derco - Minecraft Launcher
 *  Built on top of Prism Launcher.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "DercoHomePage.h"

#include <QClipboard>
#include <QComboBox>
#include <QFileInfo>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <functional>

#include "Application.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "derco/DercoServerHistory.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/auth/AccountList.h"

namespace {

QString playtimeText(qint64 seconds)
{
    return DercoServerHistory::formatPlaytime(seconds);
}

class ServerRow : public QWidget {
   public:
    ServerRow(const DercoServer& server, std::function<void(const QString&)> onPlay, QWidget* parent)
        : QWidget(parent), m_server(server), m_onPlay(std::move(onPlay))
    {
        setObjectName("dercoServerRow");
        setToolTip(DercoHomePage::tr("ЛКМ — скопировать IP"));

        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(10, 8, 8, 8);
        layout->setSpacing(10);

        auto* avatar = new QLabel(this);
        avatar->setFixedSize(38, 38);
        avatar->setAlignment(Qt::AlignCenter);
        avatar->setText(QString(server.name.isEmpty() ? server.address : server.name).left(1).toUpper());
        const QColor accent = QColor::fromHsv(qAbs(qHash(server.address)) % 360, 140, 72);
        avatar->setStyleSheet(QStringLiteral("background-color: %1;"
                                             "color: #2BFF88;"
                                             "border-radius: 9px;"
                                             "font-size: 16px;"
                                             "font-weight: 700;")
                                  .arg(accent.name()));
        layout->addWidget(avatar);

        auto* texts = new QVBoxLayout;
        texts->setSpacing(1);
        auto* name = new QLabel(server.name.isEmpty() ? server.address : server.name, this);
        name->setObjectName("dercoServerName");
        auto* address = new QLabel(server.address, this);
        address->setObjectName("dercoMuted");
        texts->addWidget(name);
        texts->addWidget(address);
        layout->addLayout(texts, 1);

        auto* playtime = new QLabel(playtimeText(server.playtimeSeconds), this);
        playtime->setObjectName("dercoMuted");
        layout->addWidget(playtime);

        auto* play = new QToolButton(this);
        play->setText(QStringLiteral("▶"));
        play->setToolTip(DercoHomePage::tr("Запустить сборку и подключиться"));
        play->setCursor(Qt::PointingHandCursor);
        play->setObjectName("dercoPlayServer");
        connect(play, &QToolButton::clicked, this, [this] { m_onPlay(m_server.address); });
        layout->addWidget(play);
    }

   protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton) {
            QGuiApplication::clipboard()->setText(m_server.address);
        }
        QWidget::mousePressEvent(event);
    }

   private:
    DercoServer m_server;
    std::function<void(const QString&)> m_onPlay;
};

}  // namespace

DercoHomePage::DercoHomePage(QWidget* parent) : QWidget(parent)
{
    buildUi();

    connect(APPLICATION->accounts(), &AccountList::listChanged, this, &DercoHomePage::refreshAccounts);
    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, this, &DercoHomePage::refreshAccounts);
    connect(APPLICATION->instances(), &InstanceList::rowsInserted, this, &DercoHomePage::refresh);
    connect(APPLICATION->instances(), &InstanceList::rowsRemoved, this, &DercoHomePage::refresh);
    connect(APPLICATION->instances(), &InstanceList::dataChanged, this, &DercoHomePage::refresh);

    refresh();
}

void DercoHomePage::buildUi()
{
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(16);

    // Account / skin card
    auto* left = new QFrame(this);
    left->setObjectName("dercoCard");
    left->setMinimumWidth(300);
    left->setMaximumWidth(380);
    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(16, 16, 16, 16);
    leftLayout->setSpacing(10);

    auto* accountTitle = new QLabel(tr("Аккаунт"), left);
    accountTitle->setObjectName("dercoSectionTitle");
    leftLayout->addWidget(accountTitle);

    m_accountCombo = new QComboBox(left);
    leftLayout->addWidget(m_accountCombo);

    m_accountType = new QLabel(left);
    m_accountType->setObjectName("dercoMuted");
    leftLayout->addWidget(m_accountType);

    m_skinHost = new QWidget(left);
    m_skinHost->setMinimumHeight(260);
    auto* skinLayout = new QVBoxLayout(m_skinHost);
    skinLayout->setContentsMargins(0, 0, 0, 0);
    if (SkinOpenGLWindow::hasOpenGL()) {
        m_skinPreview = new SkinOpenGLWindow(this, QColor(0x15, 0x16, 0x1B));
        auto* container = QWidget::createWindowContainer(m_skinPreview, m_skinHost);
        container->setMinimumSize(220, 260);
        skinLayout->addWidget(container);
    } else {
        m_skinFallback = new QLabel(m_skinHost);
        m_skinFallback->setAlignment(Qt::AlignCenter);
        skinLayout->addWidget(m_skinFallback);
    }
    leftLayout->addWidget(m_skinHost, 1);

    auto* manage = new QPushButton(tr("Управление аккаунтами"), left);
    connect(manage, &QPushButton::clicked, this, &DercoHomePage::accountsRequested);
    leftLayout->addWidget(manage);

    root->addWidget(left);

    // Server card
    auto* right = new QFrame(this);
    right->setObjectName("dercoCard");
    auto* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(16, 16, 16, 16);
    rightLayout->setSpacing(10);

    auto* buildTitle = new QLabel(tr("Сборка"), right);
    buildTitle->setObjectName("dercoSectionTitle");
    rightLayout->addWidget(buildTitle);

    m_buildCombo = new QComboBox(right);
    rightLayout->addWidget(m_buildCombo);

    auto* nicknameRow = new QHBoxLayout;
    auto* nicknameLabel = new QLabel(tr("Ник в этой сборке"), right);
    nicknameLabel->setObjectName("dercoMuted");
    m_nickname = new QLineEdit(right);
    m_nickname->setPlaceholderText(tr("по умолчанию"));
    nicknameRow->addWidget(nicknameLabel);
    nicknameRow->addWidget(m_nickname, 1);
    rightLayout->addLayout(nicknameRow);

    auto* serversTitle = new QLabel(tr("Недавние серверы"), right);
    serversTitle->setObjectName("dercoSectionTitle");
    rightLayout->addWidget(serversTitle);

    m_servers = new QListWidget(right);
    m_servers->setObjectName("dercoServerList");
    m_servers->setFrameShape(QFrame::NoFrame);
    m_servers->setSelectionMode(QAbstractItemView::NoSelection);
    m_servers->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_servers->setSpacing(4);
    rightLayout->addWidget(m_servers, 1);

    m_serversEmpty = new QLabel(tr("Пока нет истории серверов. Запустите сборку с сервером, и он появится здесь."), right);
    m_serversEmpty->setObjectName("dercoMuted");
    m_serversEmpty->setWordWrap(true);
    rightLayout->addWidget(m_serversEmpty);

    m_playButton = new QPushButton(tr("Играть"), right);
    m_playButton->setObjectName("dercoPrimary");
    m_playButton->setMinimumHeight(42);
    connect(m_playButton, &QPushButton::clicked, this, &DercoHomePage::launchClicked);
    rightLayout->addWidget(m_playButton);

    root->addWidget(right, 1);

    connect(m_accountCombo, &QComboBox::currentIndexChanged, this, &DercoHomePage::accountChanged);
    connect(m_buildCombo, &QComboBox::currentIndexChanged, this, &DercoHomePage::buildChanged);
    connect(m_nickname, &QLineEdit::textEdited, this, &DercoHomePage::nicknameEdited);
}

void DercoHomePage::refresh()
{
    refreshAccounts();
    refreshBuilds();
    refreshServers();
}

void DercoHomePage::refreshAccounts()
{
    m_updating = true;
    const int previousIndex = m_accountCombo->currentIndex();
    m_accountCombo->clear();

    auto* accounts = APPLICATION->accounts();
    const auto* defaultAccount = accounts->defaultAccount().get();
    int defaultRow = -1;
    for (int i = 0; i < accounts->count(); ++i) {
        auto account = accounts->at(i);
        if (!account)
            continue;
        const QString name = account->profileName().isEmpty() ? tr("Без ника") : account->profileName();
        m_accountCombo->addItem(name);
        if (account.get() == defaultAccount)
            defaultRow = i;
    }

    if (m_accountCombo->count() == 0) {
        m_accountCombo->addItem(tr("Нет аккаунтов"));
        m_accountCombo->setEnabled(false);
    } else {
        m_accountCombo->setEnabled(true);
        const int target = defaultRow >= 0 ? defaultRow : (previousIndex >= 0 ? qMin(previousIndex, m_accountCombo->count() - 1) : 0);
        m_accountCombo->setCurrentIndex(target);
    }
    m_updating = false;

    updateSkin();
}

void DercoHomePage::refreshBuilds()
{
    m_updating = true;
    const QString previous = m_buildCombo->currentData().toString();
    m_buildCombo->clear();

    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); ++i) {
        auto* instance = instances->at(i);
        if (!instance)
            continue;
        m_buildCombo->addItem(instance->name(), instance->id());
    }

    if (m_buildCombo->count() == 0) {
        m_buildCombo->addItem(tr("Нет сборок"));
        m_buildCombo->setEnabled(false);
        m_playButton->setEnabled(false);
    } else {
        m_buildCombo->setEnabled(true);
        m_playButton->setEnabled(true);
        int target = previous.isEmpty() ? 0 : m_buildCombo->findData(previous);
        if (target < 0)
            target = 0;
        m_buildCombo->setCurrentIndex(target);
    }
    m_updating = false;

    buildChanged(m_buildCombo->currentIndex());
}

void DercoHomePage::refreshServers()
{
    if (!m_servers)
        return;

    m_servers->clear();
    auto* instance = currentInstance();
    if (!instance) {
        m_serversEmpty->setVisible(true);
        return;
    }

    const auto servers = DercoServerHistory::load(instance);
    for (const auto& server : servers) {
        auto* item = new QListWidgetItem(m_servers);
        item->setSizeHint(QSize(0, 56));
        auto* row = new ServerRow(server, [this](const QString& address) { playServer(address); }, m_servers);
        m_servers->setItemWidget(item, row);
    }

    m_serversEmpty->setVisible(servers.isEmpty());
    m_servers->setVisible(!servers.isEmpty());
}

void DercoHomePage::accountChanged(int index)
{
    if (m_updating || index < 0)
        return;
    auto account = APPLICATION->accounts()->at(index);
    if (account)
        APPLICATION->accounts()->setDefaultAccount(account);
    updateSkin();
}

void DercoHomePage::buildChanged(int)
{
    if (m_updating)
        return;
    auto* instance = currentInstance();

    if (instance) {
        APPLICATION->settings();  // make sure settings are initialised
        QSignalBlocker blocker(m_nickname);
        m_nickname->setText(instance->settings()->get("DercoNickname").toString());
    } else {
        QSignalBlocker blocker(m_nickname);
        m_nickname->clear();
    }

    refreshServers();
}

void DercoHomePage::nicknameEdited(const QString& nickname)
{
    if (auto* instance = currentInstance())
        instance->settings()->set("DercoNickname", nickname);
}

void DercoHomePage::launchClicked()
{
    auto* instance = currentInstance();
    if (!instance)
        return;
    emit launchRequested(instance->id(), QString());
}

void DercoHomePage::playServer(const QString& address)
{
    auto* instance = currentInstance();
    if (!instance)
        return;
    DercoServerHistory::recordJoin(instance, address);
    emit launchRequested(instance->id(), address);
}

void DercoHomePage::updateSkin()
{
    auto* account = currentAccount();
    QString path = QStringLiteral(":/derco/steve.png");
    if (account) {
        const QString skinsDir = APPLICATION->settings()->get("SkinsDir").toString();
        const QString name = account->profileName();
        if (!name.isEmpty()) {
            const QString candidate = FS::PathCombine(skinsDir, name + QStringLiteral(".png"));
            if (QFileInfo::exists(candidate))
                path = candidate;
        }
    }

    m_skin = std::make_unique<SkinModel>(path);
    if (!m_skin->isValid())
        m_skin = std::make_unique<SkinModel>(QStringLiteral(":/derco/steve.png"));

    if (m_skinPreview) {
        m_skinPreview->updateScene(m_skin.get());
    } else if (m_skinFallback && m_skin->isValid()) {
        m_skinFallback->setPixmap(QPixmap::fromImage(m_skin->getPreview()).scaled(m_skinFallback->size(), Qt::KeepAspectRatio,
                                                                                 Qt::FastTransformation));
    }

    if (account) {
        switch (account->accountType()) {
            case AccountType::MSA:
                m_accountType->setText(tr("Microsoft"));
                break;
            case AccountType::Offline:
                m_accountType->setText(tr("Офлайн"));
                break;
            default:
                m_accountType->clear();
                break;
        }
    } else {
        m_accountType->clear();
    }
}

MinecraftAccount* DercoHomePage::currentAccount() const
{
    const int index = m_accountCombo ? m_accountCombo->currentIndex() : -1;
    if (index < 0)
        return nullptr;
    return APPLICATION->accounts()->at(index).get();
}

MinecraftInstance* DercoHomePage::currentInstance() const
{
    if (!m_buildCombo)
        return nullptr;
    const QString id = m_buildCombo->currentData().toString();
    if (id.isEmpty())
        return nullptr;
    return APPLICATION->instances()->getInstanceById(id);
}

SkinModel* DercoHomePage::getSelectedSkin()
{
    return m_skin && m_skin->isValid() ? m_skin.get() : nullptr;
}
