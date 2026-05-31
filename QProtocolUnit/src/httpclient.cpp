#include "httpclient.h"
#include <QDebug>
#include <QEventLoop>
#include <QThread>
#include <QNetworkCookie>
#include <QNetworkCookieJar>
#include <QByteArray>
#include "logmanager.h"
#include <QSharedPointer>
HttpClient::HttpClient(QObject *parent) : QObject(parent)
{

    m_httpMagr =  nullptr;
    //m_httpMagr = new QNetworkAccessManager;
    m_magrp = QSharedPointer<QNetworkAccessManager>(new QNetworkAccessManager);
    m_httpReply = NULL;
    m_httpRequest = NULL;
    m_buffer.clear();
    //qDebug()<<"+++++++++++++++++++++ httpmagr"<<QThread::currentThread()<<m_httpMagr;
    QThread* _cthread = new QThread;
    //m_client->moveToThread(_cthread);
    this->moveToThread(_cthread);
    _cthread->start();


}

HttpClient::~HttpClient()
{
    //qDebug()<<"httpclient release ++++++++++++++++++++++++++++++++++++++++++++++ "<<m_httpMagr;
    //delete m_httpMagr;

}


bool HttpClient::httpClientGetData(QString url)
{
    QMutexLocker lock(&m_mutex);
    if(url.trimmed().isEmpty())
    {
        return false;
    }
    if(!m_httpMagr)
    {
        return false;
    }
    QNetworkRequest req;
    req.setUrl(url);
    m_httpReply = m_httpMagr->get(req);
    if(!m_httpReply)
    {
        return false;
    }
    LOG_INFO()<<"http request get url "<<url<<m_httpReply->thread()<<QThread::currentThread();
    connect(m_httpReply,SIGNAL(readyRead()),this,SLOT(slot_readReply()),Qt::UniqueConnection);
    connect(m_httpReply,SIGNAL(finished()),this,SLOT(slot_readFinish()),Qt::UniqueConnection);
    return true;
}

bool HttpClient::httpClientPostData(QString url, QByteArray data)
{
    if(url.trimmed().isEmpty())
    {
        return false;
    }
    QNetworkRequest request;
    //request.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("multipart/form-data"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "multipart/form-data; boundary=----WebKitFormBoundarytoHka8LUGjq34sBN");
    request.setHeader(QNetworkRequest::ContentLengthHeader, QString::number(data.size()).toLatin1 ());
    request.setUrl(QUrl(url));
    m_httpReply = m_httpMagr->post(request,data);
    connect(m_httpReply,SIGNAL(readyRead()),this,SLOT(slot_readReply()),Qt::UniqueConnection);
    connect(m_httpReply,SIGNAL(finished()),this,SLOT(slot_readFinish()),Qt::UniqueConnection);
    LOG_INFO()<<"http request post url "<<url<<m_httpReply->thread()<<QThread::currentThread();
    return true;
}

QByteArray HttpClient::httpClientPost(QString url, QByteArray data)
{
    if(url.trimmed().isEmpty())
    {
        return "";
    }
    QNetworkRequest request;
    request.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("multipart/form-data"));
    //    request.setHeader(QNetworkRequest::ContentTypeHeader, "multipart/form-data; boundary=----WebKitFormBoundarytoHka8LUGjq34sBN");
    //    request.setHeader(QNetworkRequest::ContentLengthHeader, QString::number(data.size()).toLatin1 ());
    request.setUrl(QUrl(url));
    QEventLoop loop;

    m_httpMagr = new QNetworkAccessManager;
    connect(m_httpMagr,&QNetworkAccessManager::destroyed,[]{
        //qDebug()<<"del magr ------------------------------";
    });
    m_httpMagr->setCookieJar(&m_cookies);
    QNetworkReply* reply =  m_httpMagr->post(request, data);
    connect(reply,SIGNAL(finished()),&loop,SLOT(quit()));
    m_httpMagr->moveToThread(this->thread());

    loop.exec();
    int http_status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (http_status != 200)
    {
        //qDebug() << http_status << endl;
        reply->deleteLater();
        return QByteArray();
    }
    QByteArray rep = reply->readAll();
    reply->deleteLater();
    return rep;
}

QByteArray HttpClient::post(QString url, QMap<QString, QString> headers, QByteArray data)
{
    if(url.trimmed().isEmpty())
        return "";
    QNetworkRequest request;
    request.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("multipart/form-data"));
    QList<QString> keys = headers.keys();
    foreach(QString header, keys) {
        request.setRawHeader(header.toLocal8Bit(), headers.value(header).toLocal8Bit());
    }
    request.setUrl(QUrl(url));
    QEventLoop loop;
    m_httpMagr = new QNetworkAccessManager;
    connect(m_httpMagr,&QNetworkAccessManager::destroyed,[]{
        //qDebug()<<"del magr ------------------------------";
    });
    QNetworkReply *reply = m_httpMagr->post(request, data);
    m_httpMagr->setCookieJar(&m_cookies);
    connect(reply,SIGNAL(finished()),&loop,SLOT(quit()));
    m_httpMagr->moveToThread(this->thread());

    loop.exec();
    int http_status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (http_status != 200)
    {
        //LOG_INFO() << http_status;
        reply->deleteLater();
        return QByteArray();
    }
    QByteArray rep = reply->readAll();
    reply->deleteLater();
    //以下两种方法得到的cookie相同 正确性有待验证
    //QList<QNetworkCookie> cookies = m_httpMagr->cookieJar()->cookiesForUrl(QUrl(url));
    //LOG_INFO()<<tr("get current cookies ")<<cookies;
    //LOG_INFO()<<tr("get another cookies")<<m_cookies.getCookies();
    return rep;
}

QByteArray HttpClient::get(QString url, QMap<QString, QString> headers)
{
    if(url.trimmed().isEmpty())
        return "";
    QNetworkRequest request;
    //request.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("multipart/form-data"));
    QList<QString> keys = headers.keys();
    foreach(QString header, keys) {
        request.setRawHeader(header.toLocal8Bit(), headers.value(header).toLocal8Bit());
    }
    request.setUrl(QUrl(url));
    QEventLoop loop;
    m_httpMagr = new QNetworkAccessManager;
    connect(m_httpMagr,&QNetworkAccessManager::destroyed,[]{
        //qDebug()<<"del magr ------------------------------";
    });
    QNetworkReply *reply = m_httpMagr->get(request);
    connect(reply,SIGNAL(finished()),&loop,SLOT(quit()));
    m_httpMagr->moveToThread(this->thread());
    loop.exec();
    int http_status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (http_status != 200)
    {
        LOG_INFO() << http_status;
        reply->deleteLater();
        return QByteArray();
    }
    QByteArray rep = reply->readAll();
    reply->deleteLater();
    return rep;
}

bool HttpClient::readDataFromHttp(QByteArray &data)
{
    QMutexLocker lock(&m_mutex);
    if(!m_httpReply || !m_httpMagr)
    {
        //qDebug()<<"http null ----------- ";
        return false;
    }
    data.clear();
    if(!m_httpReply->isReadable())
    {
        //qDebug()<<"reply is not readable +++++++++++++++++ ";
        return false;
    }
    if(m_httpReply->bytesAvailable() <= 0)
    {
        //qDebug()<<"http wait data false  +++++++ "<<m_httpReply->isReadable();
        if(!m_httpReply->waitForReadyRead(3000))
        {
            //qDebug()<<"http wait read false +++++++++ ";
            //return false;
        }
    }
    data = m_httpReply->readAll();
    return true;
}

void HttpClient::slot_Request(QString url)
{
    httpClientGetData(url);
}

void HttpClient::slot_Request(QString url, QByteArray data)
{
    httpClientPostData(url,data);
}

void HttpClient::slot_del()
{
    //qDebug()<<"+++++++++++++++++++++++++++++ del";
    if(m_httpMagr)
    {
        m_httpMagr->deleteLater();
        m_httpMagr = NULL;
        qApp->processEvents();
    }
    this->thread()->requestInterruption();
    this->thread()->quit();
    delete this;
}


void HttpClient::slot_readReply()
{
    QByteArray data = m_httpReply->readAll();
    m_buffer.append(data);
    LOG_INFO()<<"read data "<<m_buffer.size();
}

void HttpClient::slot_readFinish()
{
    if(QString::fromLocal8Bit(m_buffer.data()).trimmed().isEmpty())
    {
        return;
    }
    emit sig_reply(m_buffer);
    m_buffer.clear();
    //QList<QNetworkCookie> cookies = m_httpMagr->cookieJar()->cookiesForUrl(QUrl("https://search.jd.com/Search?keyword=头盔&enc=utf-8&wq=头盔&pvid=b834b5ed76ff4f6b949ecdec5a48254a"));
    //LOG_INFO()<<tr("get current cookies ")<<cookies;
}


HttpClient *getHttpClient()
{
    static HttpClient* s = NULL;
    if(s == NULL)
    {
        s = new HttpClient;
    }
    return s;
}

HttpClientHandler::HttpClientHandler()
{

    m_client = nullptr;

}

HttpClientHandler::~HttpClientHandler()
{
    //qDebug()<<"------------------------------------";
    emit sig_release();
}

void HttpClientHandler::getData(QString url)
{
    emit sig_clientRequest(url);
}

QByteArray HttpClientHandler::postData(QString url, QByteArray data)
{
    m_client = new HttpClient;
    connect(m_client,SIGNAL(sig_reply(QByteArray)),this,SLOT(slot_clientReply(QByteArray)));
    connect(this,SIGNAL(sig_clientRequest(QString)),m_client,SLOT(slot_Request(QString)));
    connect(this,SIGNAL(sig_clientRequest(QString,QByteArray)),m_client,SLOT(slot_Request(QString,QByteArray)));
    connect(this,SIGNAL(sig_release()),m_client,SLOT(slot_del()));
    return m_client->httpClientPost(url, data);
}

QByteArray HttpClientHandler::post(QString url, QMap<QString, QString> headers)
{
    m_client = new HttpClient;
    connect(m_client,SIGNAL(sig_reply(QByteArray)),this,SLOT(slot_clientReply(QByteArray)));
    connect(this,SIGNAL(sig_clientRequest(QString)),m_client,SLOT(slot_Request(QString)));
    connect(this,SIGNAL(sig_clientRequest(QString,QByteArray)),m_client,SLOT(slot_Request(QString,QByteArray)));
    connect(this,SIGNAL(sig_release()),m_client,SLOT(slot_del()));
    return m_client->post(url, headers);
}
QByteArray HttpClientHandler::get(QString url, QMap<QString, QString> headers)
{
    m_client = new HttpClient;
    connect(m_client,SIGNAL(sig_reply(QByteArray)),this,SLOT(slot_clientReply(QByteArray)));
    connect(this,SIGNAL(sig_clientRequest(QString)),m_client,SLOT(slot_Request(QString)));
    connect(this,SIGNAL(sig_clientRequest(QString,QByteArray)),m_client,SLOT(slot_Request(QString,QByteArray)));
    connect(this,SIGNAL(sig_release()),m_client,SLOT(slot_del()));
    return m_client->get(url, headers);
}

void HttpClientHandler::release()
{
    //qDebug()<<"release ++++++++++++++++++++++++++++ "<<this<<this->thread();
    emit sig_release();
}

void HttpClientHandler::slot_clientReply(QByteArray data)
{
    //
    if(data.size() <= 0)
    {
        return;
    }
    LOG_INFO()<<"handle reply data "<<data.data();
}

HttpClientHandler *getClientHandler()
{
    static HttpClientHandler* h = NULL;
    if(h == NULL)
    {
        h = new HttpClientHandler;
    }
    return h;
}

HttpClientHandler *getClientHandler_tow()
{
    static HttpClientHandler* h = NULL;
    if(h == NULL)
    {
        h = new HttpClientHandler;
    }
    return h;
}

HttpCookies::HttpCookies(QObject *parent): QNetworkCookieJar(parent)
{

}

QList<QNetworkCookie> HttpCookies::getCookies()
{
    return allCookies();
}

void HttpCookies::setCookies(const QList<QNetworkCookie> &cookieList)
{
    setAllCookies(cookieList);
}
