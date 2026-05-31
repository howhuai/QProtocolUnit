INCLUDEPATH += $$PWD/inc/ \

FORMS += \
    $$PWD/ui/protocolform.ui \
    $$PWD/ui/udpform.ui

HEADERS += \
    $$PWD/inc/2gmoduledatastruct.h \
    $$PWD/inc/interruptthread.h \
    $$PWD/inc/clientthread.h \
    $$PWD/inc/protocolform.h \
    $$PWD/inc/qprotocolunit_global.h \
    $$PWD/inc/serversocket.h \
    $$PWD/inc/clientsocket.h \
    $$PWD/inc/clienttableviewmodel.h \
    $$PWD/inc/udpsocket.h \
    $$PWD/inc/udpthread.h \
    $$PWD/inc/udpform.h \
    $$PWD/inc/httpclient.h

SOURCES += \
    $$PWD/src/main.cpp \
    $$PWD/src/interruptthread.cpp \
    $$PWD/src/clientthread.cpp \
    $$PWD/src/protocolform.cpp \
    $$PWD/src/serversocket.cpp \
    $$PWD/src/clientsocket.cpp \
    $$PWD/src/clienttableviewmodel.cpp \
    $$PWD/src/udpsocket.cpp \
    $$PWD/src/udpthread.cpp \
    $$PWD/src/udpform.cpp \
    $$PWD/src/httpclient.cpp

DISTFILES += \
    auto-make.bat
