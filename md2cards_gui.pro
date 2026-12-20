QT += core gui widgets
CONFIG += c++20
TARGET = md2cards_gui
TEMPLATE = app
INCLUDEPATH += src
HEADERS += src/CardParser.h
SOURCES += src/CardParser.cpp src/gui_main.cpp
