// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Derco - Minecraft Launcher
 *  Built on top of Prism Launcher.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "DercoTheme.h"

#include <QObject>

QString DercoTheme::id()
{
    return "derco";
}

QString DercoTheme::name()
{
    return QObject::tr("Derco");
}

QString DercoTheme::tooltip()
{
    return QObject::tr("Black, prismatic green and orange.");
}

QPalette DercoTheme::colorScheme()
{
    QPalette p;
    p.setColor(QPalette::Window, QColor(8, 9, 10));
    p.setColor(QPalette::WindowText, QColor(242, 245, 243));
    p.setColor(QPalette::Base, QColor(11, 13, 16));
    p.setColor(QPalette::AlternateBase, QColor(14, 17, 20));
    p.setColor(QPalette::ToolTipBase, QColor(21, 24, 29));
    p.setColor(QPalette::ToolTipText, QColor(242, 245, 243));
    p.setColor(QPalette::Text, QColor(242, 245, 243));
    p.setColor(QPalette::Button, QColor(21, 24, 29));
    p.setColor(QPalette::ButtonText, QColor(242, 245, 243));
    p.setColor(QPalette::BrightText, QColor(255, 138, 0));
    p.setColor(QPalette::Link, QColor(255, 138, 0));
    p.setColor(QPalette::Highlight, QColor(43, 255, 136));
    p.setColor(QPalette::HighlightedText, QColor(8, 9, 10));
    p.setColor(QPalette::PlaceholderText, QColor(108, 117, 113));
    p.setColor(QPalette::Disabled, QPalette::Text, QColor(92, 101, 96));
    p.setColor(QPalette::Disabled, QPalette::WindowText, QColor(92, 101, 96));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(92, 101, 96));
    p.setColor(QPalette::Disabled, QPalette::Highlight, QColor(30, 58, 42));
    return fadeInactive(p, fadeAmount(), fadeColor());
}

double DercoTheme::fadeAmount()
{
    return 0.45;
}

QColor DercoTheme::fadeColor()
{
    return QColor(8, 9, 10);
}

bool DercoTheme::hasStyleSheet()
{
    return true;
}

QString DercoTheme::appStyleSheet()
{
    return QString::fromUtf8(R"QSS(
QToolTip {
    background-color: #15181D;
    color: #F2F5F3;
    border: 1px solid #2BFF88;
    border-radius: 6px;
    padding: 5px 7px;
}
QMainWindow, QDialog {
    background-color: #08090A;
}
QWidget {
    selection-background-color: #2BFF88;
    selection-color: #08090A;
}
QPushButton {
    background-color: #15181D;
    color: #F2F5F3;
    border: 1px solid #262C31;
    border-radius: 8px;
    padding: 6px 14px;
}
QPushButton:hover {
    border-color: #2BFF88;
    color: #2BFF88;
}
QPushButton:pressed {
    background-color: #0E1A13;
}
QPushButton:default {
    border-color: #2BFF88;
}
QPushButton:disabled {
    color: #5C6560;
    border-color: #1B2024;
}
QPushButton:checked {
    background-color: #12241A;
    border-color: #2BFF88;
    color: #2BFF88;
}
QLineEdit, QPlainTextEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QComboBox {
    background-color: #101216;
    color: #F2F5F3;
    border: 1px solid #262C31;
    border-radius: 8px;
    padding: 5px 8px;
}
QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
    border-color: #2BFF88;
}
QComboBox QAbstractItemView {
    background-color: #101216;
    color: #F2F5F3;
    border: 1px solid #262C31;
    selection-background-color: #1C2A22;
    selection-color: #2BFF88;
}
QTabBar::tab {
    background: transparent;
    color: #8A938E;
    padding: 8px 14px;
    border-bottom: 2px solid transparent;
}
QTabBar::tab:selected {
    color: #F2F5F3;
    border-bottom: 2px solid #2BFF88;
}
QTabBar::tab:hover {
    color: #2BFF88;
}
QTabWidget::pane {
    border: 1px solid #1F2429;
    border-radius: 8px;
}
QMenuBar {
    background-color: #08090A;
    color: #F2F5F3;
}
QMenuBar::item:selected {
    background-color: #15181D;
    color: #2BFF88;
}
QMenu {
    background-color: #101216;
    color: #F2F5F3;
    border: 1px solid #262C31;
    border-radius: 8px;
    padding: 4px;
}
QMenu::item:selected {
    background-color: #1C2A22;
    color: #2BFF88;
}
QMenu::separator {
    height: 1px;
    background: #262C31;
    margin: 4px 8px;
}
QToolBar {
    background-color: #08090A;
    border: none;
    spacing: 4px;
}
QToolButton {
    background: transparent;
    border: none;
    border-radius: 6px;
    padding: 5px;
    color: #F2F5F3;
}
QToolButton:hover {
    background-color: #15181D;
    color: #2BFF88;
}
QTreeView, QListView, QTableView, QTreeWidget, QListWidget, QTableWidget {
    background-color: #0B0D10;
    alternate-background-color: #0E1114;
    color: #F2F5F3;
    border: 1px solid #1F2429;
    border-radius: 8px;
}
QTreeView::item:hover, QListView::item:hover, QTableView::item:hover {
    background-color: #12181A;
}
QTreeView::item:selected, QListView::item:selected, QTableView::item:selected {
    background-color: #173022;
    color: #F2F5F3;
}
QHeaderView::section {
    background-color: #101216;
    color: #8A938E;
    border: none;
    border-bottom: 1px solid #1F2429;
    padding: 6px;
}
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 2px;
}
QScrollBar::handle:vertical {
    background-color: #2BFF88;
    border-radius: 4px;
    min-height: 24px;
}
QScrollBar::handle:vertical:hover {
    background-color: #FF8A00;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0px;
}
QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 2px;
}
QScrollBar::handle:horizontal {
    background-color: #2BFF88;
    border-radius: 4px;
    min-width: 24px;
}
QScrollBar::handle:horizontal:hover {
    background-color: #FF8A00;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
    width: 0px;
}
QProgressBar {
    background-color: #101216;
    border: 1px solid #262C31;
    border-radius: 6px;
    text-align: center;
    color: #F2F5F3;
}
QProgressBar::chunk {
    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #2BFF88, stop:1 #FF8A00);
    border-radius: 5px;
}
QGroupBox {
    border: 1px solid #1F2429;
    border-radius: 10px;
    margin-top: 12px;
    padding-top: 8px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 10px;
    padding: 0 4px;
    color: #F2F5F3;
}
QSlider::groove:horizontal {
    height: 4px;
    background: #262C31;
    border-radius: 2px;
}
QSlider::sub-page:horizontal {
    background: #2BFF88;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    background: #2BFF88;
    width: 14px;
    margin: -5px 0;
    border-radius: 7px;
}
QSlider::handle:horizontal:hover {
    background: #FF8A00;
}
QStatusBar {
    background-color: #08090A;
    color: #8A938E;
}
QCheckBox, QRadioButton {
    color: #F2F5F3;
}
QSplitter::handle {
    background-color: #1F2429;
}
QTabWidget#dercoTabs::pane {
    border: none;
    background: #08090A;
}
#dercoTabs QTabBar::tab {
    background: #0E1013;
    color: #8A938E;
    padding: 10px 22px;
    margin-right: 4px;
    border: 1px solid #1F2429;
    border-bottom: none;
    border-top-left-radius: 9px;
    border-top-right-radius: 9px;
    font-weight: 600;
}
#dercoTabs QTabBar::tab:selected {
    background: #111216;
    color: #F2F5F3;
    border-color: #2BFF88;
}
#dercoTabs QTabBar::tab:hover {
    color: #2BFF88;
}
#dercoPageTitle {
    font-size: 22px;
    font-weight: 700;
    color: #F2F5F3;
}
#dercoSectionTitle {
    font-size: 14px;
    font-weight: 700;
    color: #F2F5F3;
}
#dercoMuted {
    color: #8A938E;
    font-size: 12px;
}
#dercoCard {
    background-color: #111216;
    border: 1px solid #1F2429;
    border-radius: 14px;
}
#dercoPrimary {
    background-color: #12241A;
    color: #2BFF88;
    border: 1px solid #2BFF88;
    border-radius: 9px;
    padding: 7px 16px;
    font-weight: 700;
}
#dercoPrimary:hover {
    background-color: #173022;
    color: #F2F5F3;
}
#dercoPrimary:disabled {
    color: #5C6560;
    border-color: #1B2024;
    background-color: #101216;
}
#dercoDanger {
    background-color: #1E1010;
    color: #FF6B5A;
    border: 1px solid #5A211B;
    border-radius: 9px;
    padding: 7px 14px;
}
#dercoDanger:hover {
    border-color: #FF3D00;
    color: #FF8A00;
}
#dercoBuildCard QLabel {
    background: transparent;
}
#dercoBuildName {
    font-size: 16px;
    font-weight: 700;
    color: #F2F5F3;
}
#dercoBuildPlay {
    background-color: #12241A;
    color: #2BFF88;
    border: 1px solid #2BFF88;
    border-radius: 8px;
    min-width: 34px;
    min-height: 30px;
    font-size: 14px;
}
#dercoBuildPlay:hover {
    background-color: #2BFF88;
    color: #08090A;
}
#dercoPlayServer {
    background: transparent;
    color: #2BFF88;
    border: 1px solid #262C31;
    border-radius: 8px;
    min-width: 30px;
    min-height: 28px;
}
#dercoPlayServer:hover {
    border-color: #2BFF88;
    background-color: #12241A;
}
#dercoServerRow {
    background-color: #15161B;
    border: 1px solid #1F2429;
    border-radius: 10px;
}
#dercoServerRow:hover {
    border-color: #2B6F4B;
}
#dercoServerName {
    color: #F2F5F3;
    font-weight: 600;
}
#dercoServerList {
    background: transparent;
    border: none;
}
)QSS");
}
