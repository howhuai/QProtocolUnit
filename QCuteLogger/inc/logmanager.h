#ifndef LOGMANAGER_H
#define LOGMANAGER_H

#include <Logger.h>
#include <QtCore>
#include <QMap>
#include <QPair>

class ConsoleAppender;
class RollingFileAppender;
#include "CuteLogger_global.h"

// 导出
class CUTELOGGERSHARED_EXPORT LogManager
{
public:
    explicit LogManager();
    ~LogManager();
    /**
     * @brief InitLog 初始化日志参数
     * @param filePath
     * @param fileName
     * @param isDebug
     */
    void InitLog(const QString &filePath = QCoreApplication::applicationDirPath() + "/log", const QString &fileName=qApp->applicationName(), bool isDebug = true);
    /**
     * @brief AddCategoryLog 添加分类日志
     * @param category
     * @param filePath
     * @param isDebug
     */
    void AddCategoryLog(const QString& category, const QString &filePath = QCoreApplication::applicationDirPath() + "/log/category", bool isDebug = true);
    QString getLogFilePath();
    static LogManager* instance();
private:
    QString m_format;
    QString m_logPath;
    ConsoleAppender* m_consoleAppender;
    RollingFileAppender* m_rollingFileAppender;
    QMap<QString, QPair<RollingFileAppender*, ConsoleAppender*>> m_categoryLog;
private:
    LogManager(const LogManager &);
    LogManager & operator = (const LogManager &);
    void initConsoleAppender();
    void initRollingFileAppender();
    void setLogFilePath(const QString &filePath, const QString &fileName);
};
#define LOGGERMANAGER LogManager::instance()
#endif // LOGMANAGER_H
