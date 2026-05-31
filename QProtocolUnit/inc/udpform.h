#ifndef UDPFORM_H
#define UDPFORM_H

#include <QWidget>
class UDPThread;
namespace Ui {
class UDPForm;
}

class UDPForm : public QWidget
{
    Q_OBJECT

public:
    explicit UDPForm(QWidget *parent = 0);
    ~UDPForm();

private slots:
    void on_pb_init_clicked();

    void on_pb_send_clicked();
    void slot_recvdata(QString host,QByteArray data);
    void on_pb_join_clicked();

private:
    Ui::UDPForm *ui;
    UDPThread* m_udpthread;
};

#endif // UDPFORM_H
