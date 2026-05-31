#-------------------------------------------------
#
# Project created 2017-09-26
# 2024-11.1 v2
# 2025-11.1 v3 interrupterthread中增加事件循环模式
# 2025-12.8 v3 增加多网卡udp广播支持
# 通讯模块 可中断线程内支持事件循环
# 可作为客户端或者服务端建立tcp连接
# 每个连接都存在于一个独立的线程中
#
#-------------------------------------------------

QT       += core gui network sql concurrent

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = QProtocolUnit
# app或者lib模式
TEMPLATE = app

DEFINES += $${upper($$member(TARGET))}_LIBRARY

#include(./QProtocolUnit_inc.pri)
include(./$$member(TARGET)_src.pri)

CUSTOMDIRLEVEL = ../
include(../CommonBase.pri)

#win32{
#    CONFIG += debug_and_release build_all
#    CONFIG(release, debug|release) {
#            target_path = ./build_/dist
#        } else {
#            target_path = ./build_/debug
#            TARGET = $$member(QTARGETNAME,0)d
#        }
#        DESTDIR = ../bin
#        MOC_DIR = $$target_path/moc
#        RCC_DIR = $$target_path/rcc
#        UI_DIR = $$target_path/ui
#        OBJECTS_DIR = $$target_path/obj
#}
#CONFIG += c++11
#message(Qt version: $$[QT_VERSION])
#message(Qt is installed in $$[QT_INSTALL_PREFIX])
#message(the QProtocalUnit will create in folder: $$target_path)

#日志
include(../QCuteLogger/QCuteLogger_inc.pri)
win32:CONFIG(release, debug|release): LIBS += -L$$PWD/$$DESTDIR/ -lQCuteLogger
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/$$DESTDIR/ -lQCuteLoggerd
else:unix: LIBS += -L$$PWD/$$DESTDIR/ -lQCuteLogger
