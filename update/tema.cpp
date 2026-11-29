#include "tema.h"

#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QTextEdit>
#include <algorithm>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QMap>
#include <QPalette>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QWidget>

namespace {

const char CHIARO[] = "Chiaro";
const char SCURO[] = "Scuro";

//Colori con il nome usato in tema.qss (@nome)
QMap<QString,QString> colori(bool scuro)
{
    if(scuro)
        return {{"sfondo","#15181e"}, {"pannello","#1d2128"}, {"campo","#12151a"}, {"testo","#e5e9f0"},
                {"tenue","#98a2b3"}, {"bordo","#323945"}, {"griglia","#2a303a"}, {"alternato","#1a1e25"},
                {"accento","#6ea8ff"}, {"su_accento","#0b1220"}, {"sopra","#262d39"}, {"selezione","#27405f"},
                {"disattivo","#1a1d23"}, {"errore","#f87171"}, {"errore_sfondo","#4a2026"}, {"icone","scuro"}};
    return {{"sfondo","#f3f5f8"}, {"pannello","#ffffff"}, {"campo","#ffffff"}, {"testo","#1f2933"},
            {"tenue","#5f6b7a"}, {"bordo","#d5dbe4"}, {"griglia","#e6eaf0"}, {"alternato","#f8fafc"},
            {"accento","#2563eb"}, {"su_accento","#ffffff"}, {"sopra","#edf3ff"}, {"selezione","#d7e5ff"},
            {"disattivo","#eef0f4"}, {"errore","#dc2626"}, {"errore_sfondo","#fde4e4"}, {"icone","chiaro"}};
}

QPalette tavolozza(const QMap<QString,QString> &c)
{
    auto colore = [&](const char *nome){ return QColor(c.value(nome)); };

    QPalette p;
    p.setColor(QPalette::Window, colore("sfondo"));
    p.setColor(QPalette::WindowText, colore("testo"));
    p.setColor(QPalette::Base, colore("campo"));
    p.setColor(QPalette::AlternateBase, colore("alternato"));
    p.setColor(QPalette::Text, colore("testo"));
    p.setColor(QPalette::PlaceholderText, colore("tenue"));
    p.setColor(QPalette::Button, colore("pannello"));
    p.setColor(QPalette::ButtonText, colore("testo"));
    p.setColor(QPalette::Highlight, colore("accento"));
    p.setColor(QPalette::HighlightedText, colore("su_accento"));
    p.setColor(QPalette::ToolTipBase, colore("pannello"));
    p.setColor(QPalette::ToolTipText, colore("testo"));
    p.setColor(QPalette::Link, colore("accento"));
    p.setColor(QPalette::Light, colore("pannello"));
    p.setColor(QPalette::Midlight, colore("sopra"));
    p.setColor(QPalette::Mid, colore("bordo"));
    p.setColor(QPalette::Dark, colore("bordo"));
    p.setColor(QPalette::Shadow, colore("bordo"));
    for(QPalette::ColorRole ruolo : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, ruolo, colore("tenue"));
    return p;
}

//Il file delle preferenze e' lo stesso di SettingsManager
QString fileImpostazioni()
{
#ifdef Q_OS_WIN
    return QDir::homePath()+"/fabaria/config.conf";
#else
    return QDir::homePath()+"/.fabaria/config.conf";
#endif
}

}

QStringList Tema::nomi()
{
    return {CHIARO, SCURO};
}

QString Tema::normalizza(const QString &nome)
{
    return nome.compare(SCURO, Qt::CaseInsensitive) == 0 ? SCURO : CHIARO;
}

void Tema::applica(const QString &nome)
{
    const QString tema = normalizza(nome);
    const QMap<QString,QString> c = colori(tema == SCURO);

    QFile file(":/tema/tema.qss");
    file.open(QIODevice::ReadOnly);
    QString stile = QString::fromUtf8(file.readAll());
    //Prima i nomi piu' lunghi: @errore_sfondo non deve diventare @errore
    QStringList chiavi = c.keys();
    std::sort(chiavi.begin(), chiavi.end(), [](const QString &a, const QString &b){ return a.size() > b.size(); });
    for(const QString &chiave : chiavi)
        stile.replace("@"+chiave, c.value(chiave));

    QIcon::setThemeSearchPaths(QStringList() << ":/icone");
    QIcon::setThemeName(c.value("icone"));
    qApp->setStyle(QStyleFactory::create("Fusion"));
    qApp->setPalette(tavolozza(c));
    qApp->setStyleSheet(stile);

    QSettings(fileImpostazioni(), QSettings::IniFormat).setValue("Interfaccia/tema", tema);
}

QString Tema::salvato()
{
    return normalizza(QSettings(fileImpostazioni(), QSettings::IniFormat).value("Interfaccia/tema").toString());
}

void Tema::segnalaCampo(QWidget *campo, bool errore)
{
    campo->setProperty("errore", errore);
    if(errore && !campo->property("seguito").toBool()){
        campo->setProperty("seguito", true);
        auto correggi = [campo](){ segnalaCampo(campo, false); };
        if(auto *riga = qobject_cast<QLineEdit*>(campo))
            QObject::connect(riga, &QLineEdit::textEdited, campo, correggi);
        else if(auto *scelta = qobject_cast<QComboBox*>(campo)){
            QObject::connect(scelta, QOverload<int>::of(&QComboBox::activated), campo, correggi);
            QObject::connect(scelta, &QComboBox::editTextChanged, campo, correggi);
        }
        else if(auto *testo = qobject_cast<QTextEdit*>(campo))
            QObject::connect(testo, &QTextEdit::textChanged, campo, correggi);
    }
    //La proprieta' e' letta dal foglio di stile solo se si ricalcola
    campo->style()->unpolish(campo);
    campo->style()->polish(campo);
    campo->update();
}
