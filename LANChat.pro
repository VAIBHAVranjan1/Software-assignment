QT += core gui network widgets

CONFIG += c++17

TARGET   = LANChat
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/MainWindow.cpp \
    src/DiscoveryManager.cpp \
    src/ChatManager.cpp \
    src/ChatHistory.cpp

HEADERS += \
    include/MainWindow.h \
    include/DiscoveryManager.h \
    include/ChatManager.h \
    include/ChatHistory.h

INCLUDEPATH += include

# Default deployment rules
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
