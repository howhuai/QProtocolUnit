#include "udpform.h"
#include "ui_udpform.h"
#include "udpthread.h"
#include <QDebug>
#include "httpclient.h"
#include <QNetworkInterface>

UDPForm::UDPForm(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::UDPForm)
{
    ui->setupUi(this);
    ui->le_ip->setText("192.168.0.208");
    ui->le_port->setText("8880");
    ui->le_localport->setText("8881");
    m_udpthread = new UDPThread;
    //
    auto netList = QNetworkInterface::allInterfaces();
    ui->cb_netInterface->addItem("默认");
    for(auto& net : netList){
        ui->cb_netInterface->addItem(net.humanReadableName());
       // qDebug() << "++++ net: ++++ " << net.name() << QNetworkInterface::interfaceFromName(net.humanReadableName()).index();
        ui->cb_netInterface->setProperty(net.humanReadableName().toLocal8Bit().data(), net.name());
    }
}

UDPForm::~UDPForm()
{
    delete ui;
}

void UDPForm::on_pb_init_clicked()
{
    if(ui->le_ip->text().isEmpty() || ui->le_port->text().isEmpty() || ui->le_localport->text().isEmpty())
    {
        return;
    }
    bool ret = m_udpthread->setClient(NULL,ui->le_ip->text(),ui->le_port->text().toInt(),ui->le_localport->text().toInt());
    if(ret)
    {
        ui->te_readdata->append(tr("初始化成功"));
    }
    connect(m_udpthread,SIGNAL(sig_receiveData(QString,QByteArray)),this,SLOT(slot_recvdata(QString,QByteArray)));
    m_udpthread->createThread();
    m_udpthread->startThread();
}

void UDPForm::on_pb_send_clicked()
{
    if(ui->te_writedata->toPlainText().isEmpty())
    {
        return;
    }
    m_udpthread->appendDataToClient((ui->te_writedata->toPlainText()+"\r\n").toLocal8Bit());
}

void UDPForm::slot_recvdata(QString host, QByteArray data)
{
    // qDebug()<<"read data " << __FUNCTION__ <<host<<data;
    // ui->te_readdata->append(QString::fromLocal8Bit(data));
    static quint64 cnt = 0;
    ui->te_readdata->setText(QString::number(++cnt));
}

void UDPForm::on_pb_join_clicked()
{
    if(ui->le_multiaddress->text().isEmpty() || ui->le_multiport->text().isEmpty()){
        return;
    }

    QNetworkInterface net;
    if(ui->cb_netInterface->currentText() != tr("默认")){
        net = QNetworkInterface::interfaceFromName(ui->cb_netInterface->property(ui->cb_netInterface->currentText().toLocal8Bit().data()).toString());
    }
    qDebug() << "add udp group net: " << net.humanReadableName();
    bool ret = m_udpthread->setClient(NULL,ui->le_multiaddress->text(),ui->le_multiport->text().toInt(),
                                      ui->le_multiport->text().toInt(), 2, net);
    if(ret)
    {
        ui->te_readdata->append(tr("初始化成功"));
    }
    connect(m_udpthread,SIGNAL(sig_receiveData(QString,QByteArray)),this,SLOT(slot_recvdata(QString,QByteArray)));
    m_udpthread->createThread();
    m_udpthread->startThread();
}

