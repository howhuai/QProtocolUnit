#include "protocolform.h"
#include "ui_protocolform.h"
#include <QDebug>
#include "clientthread.h"
#include <QDateTime>
ProtocolForm::ProtocolForm(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ProtocolForm)
{
    ui->setupUi(this);
    m_socket = NULL;
    m_client = NULL;
    ui->le_port->clear();
    ui->le_port->setText("5130");
    ui->le_serverip->setText(tr("192.168.222.100"));
    ui->le_serverport->setText(tr("8888"));
    m_model = new ClientTableViewModel;
    ui->tv_server_client->setModel(m_model);
    ui->tv_server_client->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tv_server_client->resizeRowsToContents();
}

ProtocolForm::~ProtocolForm()
{
    delete ui;
}
//作为服务端 支持每个连接有单独连接线程 单独的数据处理线程 数据处理线程处于连接线程中
void ProtocolForm::on_pb_startServer_clicked()
{
    if(ui->le_port->text().isEmpty())
    {
        return;
    }
    if(!m_server.startServer(ui->le_port->text().toInt()))
    {
        ui->edit_server_read->append(tr("[%1]:%2").arg(QDateTime::currentDateTime().toString("hh:mm:ss")).arg(tr("服务器启动失败")));
    }
    else
    {
        ui->edit_server_read->append(tr("[%1]:%2").arg(QDateTime::currentDateTime().toString("hh:mm:ss")).arg(tr("服务器启动成功")));
    }
    connect(&m_server,SIGNAL(sig_newClient(QString,int)),this,SLOT(slot_newClient(QString,int)));
    connect(&m_server,SIGNAL(sig_newMsg(QString,int,QByteArray)),this,SLOT(slot_newMsg(QString,int,QByteArray)));
    connect(&m_server,SIGNAL(sig_stateChanged(QString,int,int)),this,SLOT(slot_newState(QString,int,int)));

}
//作为客户端 有单独的连接线程 单独的数据处理线程 数据处理线程处于连接线程中
void ProtocolForm::on_pb_conServer_clicked()
{
    //如果已存在连接 则关闭 然后新建连接 //
    if(m_client)
    {
        m_client->deleteClient();
        delete m_client;
        if(!m_socket)
        {
            // 关闭时已释放该指针指向的资源 现在这个指针就是野指针 不能重复释放
            // *delete m_socket;* 错误代码
            m_socket = NULL;
        }
    }
    m_socket = new QTcpSocket;
    m_client = new ClientThread(socket_client);
    qDebug()<<"socket created "<<m_socket->thread() << m_socket->thread()->currentThreadId() << __LINE__;
    if(!m_client->setClient(NULL,ui->le_serverip->text(),ui->le_serverport->text().toInt()))
    {
        return ;
    }
    connect(m_client,SIGNAL(sig_stateChanged(QString,int,int)),this,SLOT(slot_newState(QString,int,int)));
    connect(m_client,SIGNAL(sig_receiveData(QString,int,QByteArray)),this,SLOT(slot_newMsg(QString,int,QByteArray)));
    //移动到线程后 可以通过打印查看当前所在线程
    //m_socket->moveToThread(m_client);
    m_client->createThread();
    qDebug()<<"socket created ++++ "<<m_socket->thread() << m_socket->thread()->currentThreadId() << __LINE__;
    m_client->startThread();
}

void ProtocolForm::on_pb_client_stopcon_clicked()
{
    if(!m_client)
    {
        return;
    }
    m_client->closeClient();
}

void ProtocolForm::on_pb_client_delcon_clicked()
{
    if(!m_client)
    {
        return;
    }
    m_client->deleteClient();
    delete m_client;
    m_client = NULL;
}

void ProtocolForm::on_pb_client_opencon_clicked()
{
    if(!m_client)
    {
        return;
    }
    m_client->openClient();
}

void ProtocolForm::slot_newClient(QString ip, int port)
{
    qDebug()<<"model set new client ~~~~~~~~~~~ "<<ip << port <<QDateTime::currentDateTime().toString("hh:mm:ss:zzz");
    st_client st;
    st.init();
    st.ip = ip+":"+QString::number(port);
    m_model->addClient(st);
}

void ProtocolForm::slot_newMsg(QString host, int port, QByteArray data)
{
    if(ServerSocket* s = qobject_cast<ServerSocket*>(sender()))
    {
        //qDebug()<<"server model set new msg"<<data.toHex();
        QByteArray tmp =  QString::fromLocal8Bit(data.toHex().data()).toLatin1();
        m_model->setMessage(host+":"+QString::number(port),tmp);
        // //*显示16进制*//
        //ui->edit_server_read->append(tr("[%1]:%2").arg(QDateTime::currentDateTime().toString("hh:mm:ss")).arg(data.toHex().data()));
        // ui->edit_server_read->append(tr("[%1-%2]:%3").arg(QDateTime::currentDateTime().toString("hh:mm:ss")).arg(host+":"+QString::number(port))
        //                              .arg(QString::fromLocal8Bit(tmp.data())));
        static quint64 cnt = 0;
        ui->edit_server_write->setText(QString::number(++cnt));
    }
    else if(ClientThread* c = qobject_cast<ClientThread*>(sender()))
    {
        qDebug()<<"client set new msg "<< host << port <<data;
        ui->edit_client_read->append(tr("[%1]:%2").arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                                     .arg(QString::fromLocal8Bit(data.data())));
    }


}

void ProtocolForm::slot_newState(QString host, int port, int state)
{
    if(ServerSocket* s = qobject_cast<ServerSocket*>(sender()))
    {
        qDebug()<<"server model set new state "<<state<<host<<port<<QDateTime::currentDateTime().toString("hh:mm:ss:zzz");
        m_model->setState(host+":"+QString::number(port),state);
    }
    else if(ClientThread* c = qobject_cast<ClientThread*>(sender()))
    {
        qDebug()<<"client set new state ";
        if(state ==  QTcpSocket::ConnectedState)
        {
            ui->lb_client_state->setText(tr("已连接"));
            ui->edit_client_read->setText(tr("[%1-%3]:%2")
                                          .arg(QDateTime::currentDateTime().toString("hh:mm:ss")).arg(tr("与服务端连接成功"))
                                          .arg(host+":"+QString::number(port)));
        }
        else
        {
            ui->lb_client_state->setText(tr("已断开"));
            ui->edit_client_read->setText(tr("[%1-%3]:%2")
                                          .arg(QDateTime::currentDateTime().toString("hh:mm:ss")).arg(tr("与服务端断开连接"))
                                          .arg(host+":"+QString::number(port)));
        }
    }

}

void ProtocolForm::on_tv_server_client_clicked(const QModelIndex &index)
{
    QString ip = index.sibling(index.row(),0).data().toString();
    if(ui->lb_clientip->text() != ip)
    {
        ui->edit_server_read->clear();
    }
    ui->lb_clientip->setText(ip);
}

void ProtocolForm::on_pb_server_stopcon_clicked()
{
    QModelIndex index = ui->tv_server_client->currentIndex();
    if(!index.isValid())
    {
        return;
    }
    QString ip = index.sibling(index.row(),0).data().toString();
    m_server.stopClient(ip.split(':').first());
    //m_server.stopClient(ip.split(':').first(),QString(ip.split(':').last()).toInt());
}

void ProtocolForm::on_pb_server_opencon_clicked()
{
    QModelIndex index = ui->tv_server_client->currentIndex();
    if(!index.isValid())
    {
        return;
    }
    QString ip = index.sibling(index.row(),0).data().toString();
    m_server.openClient(ip.split(':').first());
}

void ProtocolForm::on_pb_server_delcon_clicked()
{
    QModelIndex index = ui->tv_server_client->currentIndex();
    if(!index.isValid())
    {
        return;
    }
    QString ip = index.sibling(index.row(),0).data().toString();
    QStringList list = ip.split(':');
    QString sip = list.first();
    int port = QString(list.last()).toInt();
    m_server.delClient(sip);
    m_server.delClient(sip, port);
    m_model->removeClient(ip);
}

void ProtocolForm::on_pb_server_write_clicked()
{
    if(ui->edit_server_write->toPlainText().isEmpty())
    {
        return;
    }
    QModelIndex index = ui->tv_server_client->currentIndex();
    if(!index.isValid())
    {
        m_server.writeToClient(ui->edit_server_write->toPlainText().toLocal8Bit(),"");
    }
    else
    {
        QString ip = index.sibling(index.row(),0).data().toString();
        m_server.writeToClient(ui->edit_server_write->toPlainText().toLocal8Bit(),ip);
        m_server.writeToClient(ui->edit_server_write->toPlainText().toLocal8Bit(),ip.split(':').first(), QString(ip.split(':').last()).toInt());
    }
}

void ProtocolForm::on_pb_server_write_clear_clicked()
{
    ui->edit_server_write->clear();
}

void ProtocolForm::on_pb_server_close_clicked()
{
    m_server.closeServer();
    m_server.delClient();
}

void ProtocolForm::on_pb_server_stopallclient_clicked()
{
    m_server.stopClient();
}

void ProtocolForm::on_pb_server_openallclient_clicked()
{
    m_server.openClient();
}

void ProtocolForm::on_pb_server_delallclient_clicked()
{
    m_server.delClient();
    m_model->removeClient();
}

void ProtocolForm::on_pb_client_read_clear_clicked()
{
    ui->edit_client_read->clear();
}

void ProtocolForm::on_pb_client_write_clicked()
{
    if(ui->edit_client_write->toPlainText().isEmpty())
    {
        return;
    }
    QString str = ui->edit_client_write->toPlainText();
    m_client->appendDataToClient(str.toLocal8Bit());
}

void ProtocolForm::on_pb_client_write_clear_clicked()
{
    ui->edit_client_write->clear();
}

void ProtocolForm::on_pb_addToBlackList_clicked()
{
    QModelIndex index = ui->tv_server_client->currentIndex();
    if(!index.isValid())
    {
        return;
    }
    QString ip = index.sibling(index.row(),0).data().toString();
    m_server.addClientToBlackList(ip);
    //m_model->removeClient(ip);
}

void ProtocolForm::on_pb_removeFromBlackList_clicked()
{
    QModelIndex index = ui->tv_server_client->currentIndex();
    if(!index.isValid())
    {
        return;
    }
    QString ip = index.sibling(index.row(),0).data().toString();
    m_server.removeClientFromBlackList(ip);
}

void ProtocolForm::on_pb_clearServerRead_clicked()
{
    ui->edit_server_read->clear();
}
