#include "logmanager.h"
#include <ConsoleAppender.h>
#include <RollingFileAppender.h>

LogManager::LogManager()
{
    m_format = "%{time}{yy-MM-dd,HH:mm:ss.zzz}[%{type:-7}][%{file:-25} %{line}][%{threadid}] %{message}\n";
    m_categoryLog.clear();
}

void LogManager::initConsoleAppender(){
    m_consoleAppender = new ConsoleAppender;
    m_consoleAppender->setFormat(m_format);
    cuteLogger->registerAppender(m_consoleAppender);
}

void LogManager::initRollingFileAppender(){
    m_rollingFileAppender = new RollingFileAppender(m_logPath);
    m_rollingFileAppender->setFormat(m_format);
    m_rollingFileAppender->setLogFilesLimit(3);
    m_rollingFileAppender->setDatePattern(RollingFileAppender::DailyRollover);
    cuteLogger->registerAppender(m_rollingFileAppender);
}

void LogManager:: InitLog(const QString &filePath, const QString &fileName, bool isDebug){
    setLogFilePath(filePath, fileName);
    if(isDebug)
    {
        this->initConsoleAppender();
        this->initRollingFileAppender();
    }
    else
    {
        this->initConsoleAppender();
    }
}

QString LogManager::getLogFilePath()
{
    return m_logPath;
}

LogManager *LogManager::instance()
{
    static LogManager* l = nullptr;
    if(!l)
        l = new LogManager;
    return l;
}

void LogManager::AddCategoryLog(const QString &category, const QString &filePath, bool isDebug)
{
    if(m_categoryLog.contains(category))
        return;
    // 目录
    QDir tempDir;
    if (!tempDir.exists(filePath)){
        tempDir.mkpath(filePath);
    }
    QString logPath = filePath + QString("/%1.log").arg(category);
    // 文件日志
    auto fileAppender = new RollingFileAppender(logPath);
    fileAppender->setFormat(m_format);
    fileAppender->setLogFilesLimit(3);
    fileAppender->setDatePattern(RollingFileAppender::DailyRollover);
    cuteLogger->registerCategoryAppender(category, fileAppender);

    // 控制台日志
    ConsoleAppender* consoleAppender = nullptr;
    if(isDebug){
        consoleAppender = new ConsoleAppender;
        consoleAppender->setFormat(m_format);
        cuteLogger->registerCategoryAppender(category, consoleAppender);
    }

    //
    m_categoryLog[category] = QPair<RollingFileAppender*, ConsoleAppender*>(fileAppender, consoleAppender);
}

void LogManager::setLogFilePath(const QString &filePath, const QString &fileName)
{
    QDir tempDir;
    if (!tempDir.exists(filePath)){
        tempDir.mkpath(filePath);
    }
    m_logPath = filePath + QString("/%1.log").arg(fileName);
}

LogManager::~LogManager()
{
}
