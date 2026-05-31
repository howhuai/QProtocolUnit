#include "interruptthread.h"
#include <QDebug>
#include "logmanager.h"

InterruptThread::InterruptThread(QObject *parent) :
    QThread(parent)
{
    m_kill = false;
    m_callbackFun = NULL;
    m_waitTimer.setTimerType(Qt::PreciseTimer);
    connect(this, &InterruptThread::finished, [](){
        //LOG_INFO() << tr("interruptThread finish");
    });
}

InterruptThread::~InterruptThread()
{
    qDebug() << "interruptThread release ++ "<<this;
    m_waitCondition.wakeAll();
    this->stopThread();
    this->killThread();
}

void InterruptThread::setIsStop(const bool flag)
{
    //LOG_INFO() << QThread::currentThread();
    m_mutex.lock();
    //LOG_INFO() << "m_stop = " <<flag << this;
    m_stop = flag;
    m_mutex.unlock();
}

void InterruptThread::createThread()
{
    if(this->isRunning()) return;
    setIsStop(true);
    this->start();
}

void InterruptThread::startThread(void *p, QList<void *> list)
{
    m_mutex.lock();
    m_callbackFun = p;
    m_pararmList.clear();
    m_pararmList = list;
    if(m_stop == false)
    {
        m_mutex.unlock();
        return;
    }
    m_stop = false;
    //setIsStop(false);
    m_waitCondition.wakeAll();
    m_mutex.unlock();
}

void InterruptThread::stopThread()
{
    setIsStop(true);
}

void InterruptThread::killThread()
{
    {
        QMutexLocker lock(&m_mutex);
        m_waitCondition.wakeAll();
        m_kill = true;
    }
    emit sig_killThread();
    requestInterruption();
    /// TODO 强制退出存在crash风险 考虑只使用m_kill控制线程自动退出
    /// 外部接收线程finish信号后 控制释放资源
    this->exit(0);
    this->wait();
}
void InterruptThread::isThreadStop(bool &flag)
{
    m_mutex.lock();
    flag = m_stop;
    m_mutex.unlock();
}

void InterruptThread::run()
{
    LOG_INFO() << "interrupt thread run";
    QEventLoop loop;
    emit sig_runStart();
    do_once();
#ifdef USELOOP
    {
        /// 使用事件循环
        connect(this, &InterruptThread::sig_killThread, &loop, &QEventLoop::quit);
        do_something();
        loop.exec();
    }
#else
    {
        /// 使用processEvents在while(true)循环内 主动触发处理线程内事件队列中的事件,cpu使用率高
        while(true)
        {
            loop.processEvents();
            {
                QMutexLocker lock(&m_mutex);
                if(m_stop){
                    m_waitCondition.wait(&m_mutex);
                }
                if(m_kill)
                    break;
            }
            do_something();
            loop.processEvents();
            setSleep();
        }
    }
#endif
    do_end();
    LOG_INFO() << tr("interrupted thread run finish");
}

void InterruptThread::setSleep()
{
    /// sleep1.使用sleep 会挂起整个线程 阻塞线程的事件循环
    //msleep(10);
    //使用QWaitCondition等待
    /// sleep2.使用QWaitCondition,线程等待 不会挂起并阻塞
    QMutexLocker lock(&m_mutex);
    std::chrono::microseconds ms(100);  // 默认等下100us
    //m_waitTimer.setRemainingTime(ms, Qt::PreciseTimer);
    m_waitTimer.setRemainingTime(100, Qt::PreciseTimer);
    m_waitCondition.wait(&m_mutex, m_waitTimer);
}

void InterruptThread::do_once()
{
}

void InterruptThread::do_end()
{

}


