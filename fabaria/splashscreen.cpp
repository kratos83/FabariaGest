#include "splashscreen.h"
#include <QGuiApplication>
#include <QScreen>
#include "defines.h"
#include <QtCore>
#include <QtWidgets>

using namespace Defines;

SplashScreen::SplashScreen(QPixmap image, QWidget *parent) :
    QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowFlags(Qt::FramelessWindowHint);
    //Centro la schermata
    QRect reale = QGuiApplication::primaryScreen()->geometry();
    int x = (reale.width()-width())/2;
    int y = (reale.height()-height())/2;
    move(x,y);
    img = image;
    interfaccia();
}

void SplashScreen::interfaccia()
{
    gridLayout = new QGridLayout(this);
    labelSplash = new QLabel(this);
    gridLayout->addWidget(labelSplash, 0, 0, 1, 1);
    labelMessage = new QLabel(this);
    gridLayout->addWidget(labelMessage, 1, 0, 1, 1);
    labelSplash->setPixmap(img);
    barra = new QProgressBar(this);
    barra->setRange(0, 100);
    barra->setValue(0);
    barra->setTextVisible(false);
    barra->setFixedHeight(8);
    gridLayout->addWidget(barra, 2, 0, 1, 1);
}

void SplashScreen::showMessages(QString message)
{
    labelMessage->setText(message);
}

void SplashScreen::avanzamento(const QString &message, int percento)
{
    showMessages(message);
    barra->setValue(percento);
    //Il lavoro che segue occupa il programma: la finestra va disegnata ora
    QApplication::processEvents();
    repaint();
    QApplication::processEvents();
}

void SplashScreen::finish(QWidget* window)
{
    if(window->isVisible())
        hide();
}

void SplashScreen::setPixmap(QPixmap images)
{
    labelSplash->setPixmap(images);
}
