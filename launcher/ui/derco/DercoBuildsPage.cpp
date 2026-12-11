// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Derco - Minecraft Launcher
 *  Built on top of Prism Launcher.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "DercoBuildsPage.h"

#include <QDateTime>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

#include <functional>

#include "Application.h"
#include "BaseInstance.h"
#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/mod/ModFolderModel.h"

namespace {

QString lastPlayedText(qint64 lastLaunch)
{
    if (lastLaunch <= 0)
        return DercoBuildsPage::tr("Ещё не запускалась");
    const auto date = QDateTime::fromMSecsSinceEpoch(lastLaunch);
    return DercoBuildsPage::tr("Запуск: %1").arg(date.toString(QStringLiteral("dd.MM.yyyy HH:mm")));
}

QString playtimeText(int64_t seconds)
{
    if (seconds <= 0)
        return QStringLiteral("0 мин");
    const qint64 hours = seconds / 3600;
    const qint64 minutes = (seconds % 3600) / 60;
    if (hours > 0)
        return DercoBuildsPage::tr("%1 ч %2 мин").arg(hours).arg(minutes);
    return DercoBuildsPage::tr("%1 мин").arg(minutes);
}

class BuildCard : public QFrame {
   public:
    BuildCard(MinecraftInstance* instance, std::function<void()> onOpen, std::function<void()> onLaunch, QWidget* parent)
        : QFrame(parent), m_onOpen(std::move(onOpen)), m_onLaunch(std::move(onLaunch))
    {
        setObjectName("dercoBuildCard");
        setFixedSize(300, 190);
        setCursor(Qt::PointingHandCursor);

        const QColor accent = QColor::fromHsv(qAbs(qHash(instance->id())) % 360, 115, 42);
        const QColor background = QColor::fromHsv(qAbs(qHash(instance->id())) % 360, 115, 20);
        setStyleSheet(QStringLiteral("QFrame#dercoBuildCard {"
                                     "  border: 1px solid #262C31;"
                                     "  border-radius: 12px;"
                                     "  background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,"
                                     "      stop:0 %1, stop:1 #0B0D10);"
                                     "}"
                                     "QFrame#dercoBuildCard:hover { border-color: %2; }")
                          .arg(background.name(), accent.name()));

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(14, 14, 14, 14);
        layout->setSpacing(6);

        auto* top = new QHBoxLayout;
        auto* icon = new QLabel(this);
        icon->setFixedSize(46, 46);
        icon->setPixmap(APPLICATION->icons()->getIcon(instance->iconKey()).pixmap(46, 46));
        top->addWidget(icon);
        top->addStretch(1);

        auto* play = new QToolButton(this);
        play->setText(QStringLiteral("▶"));
        play->setToolTip(DercoBuildsPage::tr("Запустить сборку"));
        play->setObjectName("dercoBuildPlay");
        play->setCursor(Qt::PointingHandCursor);
        connect(play, &QToolButton::clicked, this, [this] { launch(); });
        top->addWidget(play);
        layout->addLayout(top);

        layout->addStretch(1);

        auto* name = new QLabel(instance->name(), this);
        name->setObjectName("dercoBuildName");
        name->setWordWrap(true);
        layout->addWidget(name);

        const int mods = instance->loaderModList() ? instance->loaderModList()->size() : 0;
        auto* stats = new QLabel(DercoBuildsPage::tr("%1 модов • %2").arg(mods).arg(playtimeText(instance->totalTimePlayed())), this);
        stats->setObjectName("dercoMuted");
        layout->addWidget(stats);

        auto* last = new QLabel(lastPlayedText(instance->lastLaunch()), this);
        last->setObjectName("dercoMuted");
        layout->addWidget(last);

        // Dimming banner that fades to black when the build is launched.
        m_overlay = new QWidget(this);
        m_overlay->setObjectName("dercoBuildOverlay");
        m_overlay->setStyleSheet("background-color: rgba(8, 9, 10, 235); border-radius: 12px;");
        m_overlay->hide();
        auto* overlayLayout = new QVBoxLayout(m_overlay);
        overlayLayout->setAlignment(Qt::AlignCenter);
        auto* overlayText = new QLabel(DercoBuildsPage::tr("Запуск…"), m_overlay);
        overlayText->setObjectName("dercoSectionTitle");
        overlayText->setAlignment(Qt::AlignCenter);
        overlayLayout->addWidget(overlayText);

        m_opacity = new QGraphicsOpacityEffect(m_overlay);
        m_overlay->setGraphicsEffect(m_opacity);
    }

    void launch()
    {
        if (m_launching)
            return;
        m_launching = true;

        m_overlay->setGeometry(rect());
        m_overlay->raise();
        m_overlay->show();
        m_opacity->setOpacity(0.0);

        auto* animation = new QPropertyAnimation(m_opacity, "opacity", this);
        animation->setDuration(900);
        animation->setStartValue(0.0);
        animation->setEndValue(1.0);
        animation->start(QAbstractAnimation::DeleteWhenStopped);

        m_onLaunch();
    }

    void resizeEvent(QResizeEvent* event) override
    {
        QFrame::resizeEvent(event);
        if (m_overlay)
            m_overlay->setGeometry(rect());
    }

   protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton)
            m_onOpen();
        QFrame::mousePressEvent(event);
    }

   private:
    std::function<void()> m_onOpen;
    std::function<void()> m_onLaunch;
    QWidget* m_overlay = nullptr;
    QGraphicsOpacityEffect* m_opacity = nullptr;
    bool m_launching = false;
};

}  // namespace

DercoBuildsPage::DercoBuildsPage(QWidget* parent) : QWidget(parent)
{
    buildUi();

    connect(APPLICATION->instances(), &InstanceList::rowsInserted, this, &DercoBuildsPage::refresh);
    connect(APPLICATION->instances(), &InstanceList::rowsRemoved, this, &DercoBuildsPage::refresh);
    connect(APPLICATION->instances(), &InstanceList::dataChanged, this, &DercoBuildsPage::refresh);

    refresh();
}

void DercoBuildsPage::buildUi()
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(14);

    auto* header = new QHBoxLayout;
    auto* title = new QLabel(tr("Сборки"), this);
    title->setObjectName("dercoPageTitle");
    header->addWidget(title);
    header->addStretch(1);

    auto* create = new QPushButton(QStringLiteral("+  ") + tr("Создать сборку"), this);
    create->setObjectName("dercoPrimary");
    create->setMinimumHeight(36);
    connect(create, &QPushButton::clicked, this, &DercoBuildsPage::createBuildRequested);
    header->addWidget(create);
    root->addLayout(header);

    m_empty = new QLabel(tr("Пока нет сборок. Нажмите «Создать сборку» или импортируйте .mrpack."), this);
    m_empty->setObjectName("dercoMuted");
    root->addWidget(m_empty);

    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    root->addWidget(m_scroll, 1);

    auto* content = new QWidget(m_scroll);
    m_grid = new QGridLayout(content);
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setHorizontalSpacing(14);
    m_grid->setVerticalSpacing(14);
    m_grid->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_scroll->setWidget(content);
}

void DercoBuildsPage::clearCards()
{
    while (auto* item = m_grid->takeAt(0)) {
        if (auto* widget = item->widget())
            widget->deleteLater();
        delete item;
    }
}

void DercoBuildsPage::refresh()
{
    clearCards();

    auto* instances = APPLICATION->instances();
    int row = 0;
    int column = 0;
    constexpr int columns = 3;

    for (int i = 0; i < instances->count(); ++i) {
        auto* instance = instances->at(i);
        if (!instance)
            continue;

        const QString id = instance->id();
        auto* card = new BuildCard(
            instance, [this, id] { emit openBuildRequested(id); }, [this, id] { emit launchBuildRequested(id); }, this);
        m_grid->addWidget(card, row, column);
        if (++column == columns) {
            column = 0;
            ++row;
        }
    }

    m_empty->setVisible(instances->count() == 0);
}
