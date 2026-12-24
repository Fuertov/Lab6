QT += widgets sql
CONFIG += c++17
TEMPLATE = app
TARGET = code

SOURCES += main.cpp db.cpp window.cpp tables.cpp querypage.cpp
HEADERS += db.h window.h
RESOURCES += resources.qrc
