#ifndef INTERRUPTTHREAD_H
#define INTERRUPTTHREAD_H

#include <QThread>
#include <QWaitCondition>
#include <QMutex>
#include <QVariantList>
#include <QDeadlineTimer>

#include "qprotocolunit_global.h"
class QPROTOCOLUNIT_EXPORT InterruptThread : public QThread
{
    Q_OBJECT
public:
    explicit InterruptThread(QObject *parent = 0);
    virtual ~InterruptThread();
    /**
     * @brief createThread 创建线程
     */
    void createThread();
    /**
     * @brief startThread 启动线程
     * @param p 启动时需要的回调函数
     * @param list 回调函数参数
     */
    void startThread(void* p = NULL,QList<void*> list = QList<void*>());
    /**
     * @brief stopThread 使线程挂起等待
     */
    void stopThread();
    /**
     * @brief 关闭并销毁线程
     */
    void killThread();
    /**
     * @brief isThreadStop 线程是否暂停挂起状态
     * @param flag
     */
    void isThreadStop(bool &flag);

protected:
    /**
     * @brief run 线程运行
     */
    virtual void run();
    /**
     * @brief do_something 线程内执行的任务
     */
    virtual void do_something() = 0;
    /**
     * @brief setSleep 设置线程休眠时间
     */
    virtual void setSleep();
    /**
     * @brief do_once 线程开始前执行
     */
    virtual void do_once();
    /**
     * @brief do_end 线程结束后执行
     */
    virtual void do_end();
protected:
    /**
     * @brief m_callbackFun 回调函数指针
     */
    void* m_callbackFun;
    /**
     * @brief m_pararmList 回调函数参数
     */
    QList<void*> m_pararmList;
    QMutex m_mutex;
    QWaitCondition m_waitCondition;
    QDeadlineTimer m_waitTimer;
private:
    /**
     * @brief setIsStop
     * 设置是否暂停线程
     * @param flag
     */
    void setIsStop(const bool flag);

signals:
    /**
     * @brief sig_runStart 线程开始运行
     */
    void sig_runStart();
    /**
     * @brief sig_dosig 线程执行过程中 发出信号
     * @param data
     */
    void sig_dosig(QVariant data);
    /**
     * @brief sig_killThread 线程结束信号 内部用
     */
    void sig_killThread();
public slots:
private:
    bool m_stop;
    bool m_kill;
};
#define USELOOP true    //启用宏:run内使用事件循环 禁用宏:run内使用while轮询
#endif // INTERRUPTTHREAD_H
