/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo e Calogero Scarna
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**          Calogero Scarnà (calogero.scarna@codelinsoft.it)
**          Team Codelinsoft (info@codelinsoft.it)
**
** This file is part of the project FabariaGest
**
** LGPLv3 License
**
****************************************************************************/
#include "gestione_utenti.h"

#include "accesso.h"
#include "databasesql.h"
#include "defines.h"
#include "settingsmanager.h"
#include "tabelle.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

const int lunghezza_minima = 8;

//Il cerchio con l'iniziale dell'utente; spento se non puo' entrare
QPixmap tondo(const QString &nome, int lato, bool attivo)
{
    QPixmap immagine(lato, lato);
    immagine.fill(Qt::transparent);
    QPainter disegno(&immagine);
    disegno.setRenderHint(QPainter::Antialiasing);
    const QPalette colori = qApp->palette();
    disegno.setPen(Qt::NoPen);
    disegno.setBrush(attivo ? colori.color(QPalette::Highlight) : colori.color(QPalette::Mid));
    disegno.drawEllipse(0, 0, lato, lato);
    QFont carattere = disegno.font();
    carattere.setBold(true);
    carattere.setPixelSize(lato*45/100);
    disegno.setFont(carattere);
    disegno.setPen(colori.color(QPalette::HighlightedText));
    disegno.drawText(immagine.rect(), Qt::AlignCenter, nome.left(1).toUpper());
    return immagine;
}

QLabel *tenue(const QString &testo, QWidget *parent)
{
    QLabel *etichetta = new QLabel(testo, parent);
    etichetta->setProperty("tenue", true);
    etichetta->setWordWrap(true);
    return etichetta;
}

//Titolo con icona e una riga di spiegazione, in cima alle finestre
QLayout *intestazione(const QString &titolo, const QString &spiegazione, QWidget *parent)
{
    QLabel *icona = new QLabel(parent);
    icona->setPixmap(QIcon::fromTheme("utenti").pixmap(40, 40));
    QLabel *nome = new QLabel(titolo, parent);
    nome->setProperty("titolo", true);
    QVBoxLayout *testi = new QVBoxLayout;
    testi->setSpacing(1);
    testi->addWidget(nome);
    testi->addWidget(tenue(spiegazione, parent));
    QHBoxLayout *riga = new QHBoxLayout;
    riga->setSpacing(12);
    riga->addWidget(icona, 0, Qt::AlignTop);
    riga->addLayout(testi, 1);
    return riga;
}

QString spiega_ruolo(Accesso::Ruolo ruolo)
{
    if(ruolo == Accesso::Amministratore)
        return GestioneUtenti::tr("Può fare tutto, compresi utenti, database e impostazioni di tutti.");
    if(ruolo == Accesso::Operatore)
        return GestioneUtenti::tr("Può usare solo ciò che gli assegni. Utenti, aggiornamento e backup del database restano all'amministratore.");
    return GestioneUtenti::tr("Guarda soltanto: non inserisce, non modifica e non elimina nulla.");
}

//Riquadro di un passo dell'attivazione, con il numero in evidenza
QVBoxLayout *passo(const QString &numero, const QString &titolo, const QString &spiegazione, QFrame *scheda)
{
    scheda->setProperty("scheda", true);
    scheda->setFixedWidth(390);
    QLabel *cerchio = new QLabel(scheda);
    cerchio->setPixmap(tondo(numero, 30, true));
    QLabel *nome = new QLabel(titolo, scheda);
    nome->setProperty("titolo", true);
    nome->setWordWrap(true);
    QHBoxLayout *testa = new QHBoxLayout;
    testa->setSpacing(10);
    testa->addWidget(cerchio);
    testa->addWidget(nome, 1);
    QVBoxLayout *colonna = new QVBoxLayout(scheda);
    colonna->setContentsMargins(18, 16, 18, 18);
    colonna->setSpacing(5);
    colonna->addLayout(testa);
    colonna->addWidget(tenue(spiegazione, scheda));
    return colonna;
}

//Aggiunge a un riquadro un campo con il suo nome sopra e l'icona all'interno
void voce(QVBoxLayout *colonna, const QString &nome, QLineEdit *campo, const char *icona)
{
    campo->addAction(QIcon::fromTheme(icona), QLineEdit::LeadingPosition);
    campo->setProperty("grande", true);
    colonna->addSpacing(6);
    colonna->addWidget(new QLabel(nome, campo->parentWidget()));
    colonna->addWidget(campo);
}

QString ultimo_accesso(const QString &nome)
{
    QSqlQuery query = DatabaseSql::selectQueryExec(
            "SELECT MAX(data_ora) FROM accessi_utenti WHERE nome_utente=? AND evento='accesso'",
            QVariantList{nome});
    if(!query.next() || query.value(0).isNull())
        return GestioneUtenti::tr("Non è ancora mai entrato");
    return GestioneUtenti::tr("Ultimo accesso: %1").arg(query.value(0).toDateTime().toString("dd/MM/yyyy HH:mm"));
}

QString nome_evento(const QString &evento)
{
    if(evento == "accesso")
        return GestioneUtenti::tr("Accesso");
    if(evento == "uscita")
        return GestioneUtenti::tr("Uscita");
    if(evento == "bloccato")
        return GestioneUtenti::tr("Tentativo con utente disattivato");
    return GestioneUtenti::tr("Utente o password errati");
}

//Vuoto se la password va bene
QString problema_password(const QString &password, const QString &ripetuta)
{
    if(password.size() < lunghezza_minima)
        return GestioneUtenti::tr("La password deve avere almeno %1 caratteri.").arg(lunghezza_minima);
    if(password != ripetuta)
        return GestioneUtenti::tr("Le due password non coincidono.");
    return QString();
}

void riavvia()
{
    //Il nuovo processo deve sopravvivere alla chiusura di quello corrente
    QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList());
    Accesso::registraUscita();
    exit(0);
}

}

GestioneUtenti::GestioneUtenti(QWidget *parent) :
    QDialog(parent)
{
    setWindowTitle(tr("Utenti e permessi"));
    if(Accesso::attivo())
        prepara_elenco();
    else
        prepara_attivazione();
}

void GestioneUtenti::prepara_attivazione()
{
    const QSqlDatabase corrente = QSqlDatabase::database();
    const QString computer = corrente.hostName().isEmpty() || corrente.hostName() == "localhost"
            ? tr("questo computer") : corrente.hostName();
    QLayout *spiega = intestazione(tr("Attiva gli utenti"),
            tr("All'avvio il programma chiederà utente e password su tutte le postazioni che usano il database %1 su %2.")
                    .arg(corrente.databaseName(), computer), this);

    QFrame *mariadb = new QFrame(this);
    QVBoxLayout *primo = passo("1", tr("Amministratore di MariaDB"),
            tr("Serve solo adesso, per creare l'account: di solito è root. Non basta l'utente con cui si collega "
               "il programma. La sua password non viene salvata."), mariadb);
    QLineEdit *server = new QLineEdit("root", mariadb);
    QLineEdit *segreta = Accesso::campoPassword(mariadb);
    voce(primo, tr("Utente"), server, "utenti");
    voce(primo, tr("Password"), segreta, "tessera");
    primo->addStretch();

    QFrame *programma = new QFrame(this);
    QVBoxLayout *secondo = passo("2", tr("Il tuo amministratore"),
            tr("È l'utente con cui entrerai in FabariaGest: gestisce gli altri utenti, il database e le impostazioni."),
            programma);
    QLineEdit *nome = new QLineEdit("admin", programma);
    QLineEdit *descrizione = new QLineEdit(programma);
    QLineEdit *password = Accesso::campoPassword(programma);
    QLineEdit *ripetuta = Accesso::campoPassword(programma);
    voce(secondo, tr("Utente"), nome, "utenti");
    voce(secondo, tr("Nome e cognome"), descrizione, "modifica");
    voce(secondo, tr("Password"), password, "tessera");
    voce(secondo, tr("Ripeti la password"), ripetuta, "conferma");
    secondo->addStretch();

    server->setPlaceholderText("root");
    nome->setPlaceholderText(tr("lettere minuscole e cifre"));
    descrizione->setPlaceholderText(tr("facoltativo"));
    password->setPlaceholderText(tr("almeno %1 caratteri").arg(lunghezza_minima));

    QPushButton *attiva = new QPushButton(QIcon::fromTheme("avanti"), tr("Attiva gli utenti"), this);
    attiva->setProperty("primario", true);
    attiva->setProperty("grande", true);
    attiva->setDefault(true);
    QPushButton *annulla = new QPushButton(tr("Annulla"), this);
    annulla->setProperty("grande", true);
    annulla->setAutoDefault(false);

    QHBoxLayout *passi = new QHBoxLayout;
    passi->setSpacing(12);
    passi->addWidget(mariadb);
    passi->addWidget(programma);
    QHBoxLayout *pulsanti = new QHBoxLayout;
    pulsanti->addStretch();
    pulsanti->addWidget(annulla);
    pulsanti->addWidget(attiva);

    QVBoxLayout *disposizione = new QVBoxLayout(this);
    disposizione->setContentsMargins(18, 16, 18, 14);
    disposizione->setSpacing(14);
    disposizione->setSizeConstraint(QLayout::SetFixedSize);
    disposizione->addLayout(spiega);
    disposizione->addLayout(passi);
    disposizione->addLayout(pulsanti);
    connect(annulla, &QPushButton::clicked, this, &QDialog::reject);

    connect(attiva, &QPushButton::clicked, this, [=](){
        Accesso::Utente utente;
        utente.nome = nome->text().trimmed().toLower();
        utente.descrizione = descrizione->text().trimmed();
        utente.ruolo = Accesso::Amministratore;
        QString problema = Accesso::nomeValido(utente.nome) ? problema_password(password->text(), ripetuta->text())
                : tr("Il nome utente va da 2 a 28 caratteri: lettere minuscole, cifre, punto, trattino.");
        if(!problema.isEmpty()){
            QMessageBox::warning(this, "FabariaGest", problema);
            return;
        }

        const QSqlDatabase in_uso = QSqlDatabase::database();
        const QString collegamento = "attivazione_utenti";
        bool collegato = false, riuscito = false;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL", collegamento);
            db.setHostName(in_uso.hostName());
            db.setPort(in_uso.port());
            db.setDatabaseName(in_uso.databaseName());
            db.setUserName(server->text().trimmed());
            db.setPassword(segreta->text());
            collegato = DatabaseSql::apri(db);
            if(!collegato)
                problema = db.lastError().text();
            else{
                //Il modulo del metodo robusto per le password; se c'e' gia' o manca non importa
                QString ignorato;
                DatabaseSql::comandoServer(db, "INSTALL SONAME 'auth_ed25519'", &ignorato);
                riuscito = Accesso::salva(db, utente, password->text(), &problema);
                if(riuscito)
                    DatabaseSql::cifra_account_rete(db);
            }
            db.close();
        }
        QSqlDatabase::removeDatabase(collegamento);

        if(riuscito){
            settingsManager->setGeneralValue("Database/accesso_utenti", true);
            settingsManager->setGeneralValue("Accesso/ultimo_utente", utente.nome);
            QMessageBox::information(this, "FabariaGest",
                    tr("Utenti attivati. Il programma si riavvia: entra con l'utente %1.").arg(utente.nome));
            riavvia();
        }
        if(collegato){
            QMessageBox::warning(this, "FabariaGest", tr("Creazione dell'amministratore non riuscita.")+"\n\n"
                    +tr("Come amministratore di MariaDB serve un utente che possa crearne altri, di solito root: "
                        "non basta quello con cui si collega il programma.")+"\n\n"+problema);
            return;
        }
        //Su Linux l'amministratore di MariaDB di solito entra solo dal terminale
        QDialog comandi(this);
        comandi.setWindowTitle("FabariaGest");
        QLabel *testo = new QLabel(tr("Il collegamento come %1 non è riuscito:\n%2\n\nSul computer del database puoi "
                                      "eseguire questi comandi da terminale con \"sudo mariadb\", poi riavvia "
                                      "FabariaGest. Contengono la password: non salvarli in un file.")
                                   .arg(server->text(), problema), &comandi);
        testo->setWordWrap(true);
        QPlainTextEdit *elenco = new QPlainTextEdit(
                Accesso::comandiUtente(in_uso, utente, password->text(), false).join(";\n")+";", &comandi);
        elenco->setReadOnly(true);
        QDialogButtonBox *chiudi = new QDialogButtonBox(QDialogButtonBox::Close, &comandi);
        chiudi->button(QDialogButtonBox::Close)->setText(tr("Chiudi"));
        connect(chiudi, &QDialogButtonBox::rejected, &comandi, &QDialog::reject);
        QVBoxLayout *sotto = new QVBoxLayout(&comandi);
        sotto->addWidget(testo);
        sotto->addWidget(elenco);
        sotto->addWidget(chiudi);
        comandi.resize(720, 420);
        comandi.exec();
    });
}

void GestioneUtenti::prepara_elenco()
{
    auto pulsante = [this](const QString &testo, const char *icona){
        QPushButton *p = new QPushButton(QIcon::fromTheme(icona), testo, this);
        p->setAutoDefault(false);
        return p;
    };
    QPushButton *nuovo = pulsante(tr("Nuovo utente"), "nuovo");
    nuovo->setProperty("primario", true);
    nuovo->setProperty("grande", true);

    QPushButton *registro = pulsante(tr("Registro accessi"), "documento");
    registro->setProperty("grande", true);

    QHBoxLayout *cima = new QHBoxLayout;
    cima->addLayout(intestazione(tr("Utenti e permessi"),
                                 tr("Chi può entrare nel programma e che cosa può fare."), this), 1);
    cima->addWidget(registro, 0, Qt::AlignVCenter);
    cima->addWidget(nuovo, 0, Qt::AlignVCenter);

    QHBoxLayout *riquadri = new QHBoxLayout;
    totale = Tabelle::riquadro(riquadri, tr("Utenti"));
    amministratori = Tabelle::riquadro(riquadri, tr("Amministratori"));
    operatori = Tabelle::riquadro(riquadri, tr("Operatori"));
    consultazione = Tabelle::riquadro(riquadri, tr("Consultazione"));

    lista = new QListWidget(this);
    lista->setProperty("utenti", true);
    lista->setIconSize(QSize(38, 38));
    lista->setSpacing(1);
    lista->setMinimumWidth(260);

    QFrame *scheda = new QFrame(this);
    scheda->setProperty("scheda", true);
    iniziale = new QLabel(scheda);
    nome_scelto = new QLabel(scheda);
    nome_scelto->setProperty("titolo", true);
    dettaglio = tenue(QString(), scheda);
    ruolo_scelto = new QLabel(scheda);
    ruolo_scelto->setProperty("etichetta", true);
    cambia = pulsante(tr("Modifica"), "modifica");
    togli = pulsante(tr("Elimina"), "elimina");
    stato = pulsante(tr("Disattiva utente"), "rimuovi");
    accessi = pulsante(tr("Accessi"), "documento");

    QVBoxLayout *chi = new QVBoxLayout;
    chi->setSpacing(2);
    chi->addWidget(nome_scelto);
    chi->addWidget(dettaglio);
    QHBoxLayout *testa = new QHBoxLayout;
    testa->setSpacing(12);
    testa->addWidget(iniziale, 0, Qt::AlignTop);
    testa->addLayout(chi, 1);
    testa->addWidget(ruolo_scelto, 0, Qt::AlignTop);

    QStringList titoli(tr("Sezione"));
    //Qui lo spazio e' poco: il titolo lungo schiaccerebbe la colonna delle sezioni
    for(const QString &azione : Accesso::azioni())
        titoli << (azione == "modifica" ? tr("Modifica") : Accesso::nomeAzione(azione));
    riassunto = Tabelle::crea(titoli, 0, scheda);
    riassunto->setSelectionMode(QAbstractItemView::NoSelection);
    riassunto->setFocusPolicy(Qt::NoFocus);

    QHBoxLayout *comandi = new QHBoxLayout;
    comandi->addWidget(accessi);
    comandi->addStretch();
    comandi->addWidget(stato);
    comandi->addWidget(cambia);
    comandi->addWidget(togli);
    QVBoxLayout *dentro = new QVBoxLayout(scheda);
    dentro->setContentsMargins(16, 16, 16, 16);
    dentro->setSpacing(12);
    dentro->addLayout(testa);
    dentro->addWidget(riassunto, 1);
    dentro->addLayout(comandi);

    QSplitter *centro = new QSplitter(this);
    centro->addWidget(lista);
    centro->addWidget(scheda);
    centro->setChildrenCollapsible(false);
    centro->setStretchFactor(0, 2);
    centro->setStretchFactor(1, 5);

    QPushButton *blocca = pulsante(tr("Blocca l'account di rete senza utente"), "conferma");
    QPushButton *sblocca = pulsante(tr("Sblocca"), "aggiorna");
    QPushButton *via = pulsante(tr("Rimuovi tutti gli utenti..."), "rimuovi");
    QPushButton *chiudi = pulsante(tr("Chiudi"), "esci");
    QHBoxLayout *sotto = new QHBoxLayout;
    sotto->addWidget(blocca);
    sotto->addWidget(sblocca);
    sotto->addWidget(via);
    sotto->addStretch();
    sotto->addWidget(chiudi);

    QVBoxLayout *disposizione = new QVBoxLayout(this);
    disposizione->setContentsMargins(18, 16, 18, 14);
    disposizione->setSpacing(12);
    disposizione->addLayout(cima);
    disposizione->addLayout(riquadri);
    disposizione->addWidget(centro, 1);
    disposizione->addLayout(sotto);
    resize(1040, 680);

    connect(nuovo, &QPushButton::clicked, this, [this](){ modifica(QString()); });
    connect(cambia, &QPushButton::clicked, this, [this](){ if(!scelto().isEmpty()) modifica(scelto()); });
    connect(lista, &QListWidget::itemDoubleClicked, this, [this](){ if(!scelto().isEmpty()) modifica(scelto()); });
    connect(lista, &QListWidget::currentRowChanged, this, [this](){ mostra_scelto(); });
    connect(togli, &QPushButton::clicked, this, [this](){ elimina_scelto(); });
    connect(stato, &QPushButton::clicked, this, [this](){ cambia_stato(); });
    connect(accessi, &QPushButton::clicked, this, [this](){ mostra_accessi(scelto()); });
    connect(registro, &QPushButton::clicked, this, [this](){ mostra_accessi(QString()); });
    connect(blocca, &QPushButton::clicked, this, [this](){ blocca_condiviso(true); });
    connect(sblocca, &QPushButton::clicked, this, [this](){ blocca_condiviso(false); });
    connect(via, &QPushButton::clicked, this, [this](){ disattiva(); });
    connect(chiudi, &QPushButton::clicked, this, &QDialog::accept);
    leggi();
}

void GestioneUtenti::leggi()
{
    const QString prima = scelto().isEmpty() ? Accesso::corrente().nome : scelto();
    const QList<Accesso::Utente> utenti = Accesso::elenco();
    int per_ruolo[3] = {0, 0, 0};
    int riga = 0;
    {
        const QSignalBlocker fermo(lista);
        lista->clear();
        for(const Accesso::Utente &u : utenti){
            ++per_ruolo[u.ruolo];
            QString sotto = Accesso::nomeRuolo(u.ruolo);
            if(!u.attivo)
                sotto += " - "+tr("disattivato");
            QListWidgetItem *voce = new QListWidgetItem(QIcon(tondo(u.nome, 38, u.attivo)), u.nome+"\n"+sotto, lista);
            voce->setData(Qt::UserRole, u.nome);
            if(u.nome == prima)
                riga = lista->count()-1;
        }
    }
    totale->setText(QString::number(utenti.size()));
    amministratori->setText(QString::number(per_ruolo[Accesso::Amministratore]));
    operatori->setText(QString::number(per_ruolo[Accesso::Operatore]));
    consultazione->setText(QString::number(per_ruolo[Accesso::Consultazione]));
    lista->setCurrentRow(riga);
    mostra_scelto();
}

void GestioneUtenti::mostra_scelto()
{
    Accesso::Utente u;
    for(const Accesso::Utente &voce : Accesso::elenco())
        if(voce.nome == scelto())
            u = voce;
    const bool presente = !u.nome.isEmpty();
    iniziale->setPixmap(presente ? tondo(u.nome, 52, u.attivo) : QPixmap());
    nome_scelto->setText(u.nome);
    dettaglio->setText(!presente ? QString()
            : (u.descrizione.isEmpty() ? QString() : u.descrizione+"\n")
              +(u.attivo ? tr("Può entrare nel programma") : tr("Disattivato: non può entrare"))
              +"\n"+ultimo_accesso(u.nome));
    stato->setText(u.attivo ? tr("Disattiva utente") : tr("Riattiva utente"));
    stato->setIcon(QIcon::fromTheme(u.attivo ? "rimuovi" : "conferma"));
    //Non ci si puo' disattivare da soli: si resterebbe senza amministratore
    stato->setEnabled(presente && u.nome != Accesso::corrente().nome);
    accessi->setEnabled(presente);
    ruolo_scelto->setText(Accesso::nomeRuolo(u.ruolo));
    ruolo_scelto->setVisible(presente);
    cambia->setEnabled(presente);
    togli->setEnabled(presente && u.nome != Accesso::corrente().nome);

    const QStringList azioni = Accesso::azioni();
    riassunto->setRowCount(0);
    if(!presente)
        return;
    for(const Accesso::Sezione &sezione : Accesso::sezioni()){
        QList<QTableWidgetItem*> celle{new QTableWidgetItem(sezione.nome)};
        celle.first()->setToolTip(sezione.nome);
        for(const QString &azione : azioni){
            QString segno;
            if(sezione.azioni.contains(azione))
                segno = u.ruolo == Accesso::Amministratore || u.permessi.contains(azione+"."+sezione.codice)
                        ? QString::fromUtf8("\u2714") : QString::fromUtf8("\u2013");
            QTableWidgetItem *cella = new QTableWidgetItem(segno);
            cella->setTextAlignment(Qt::AlignCenter);
            celle << cella;
        }
        Tabelle::aggiungi(riassunto, celle);
    }
}

QString GestioneUtenti::scelto() const
{
    const QListWidgetItem *voce = lista->currentItem();
    return voce ? voce->data(Qt::UserRole).toString() : QString();
}

void GestioneUtenti::modifica(const QString &nome)
{
    const bool nuovo = nome.isEmpty();
    Accesso::Utente prima;
    prima.permessi = Accesso::predefiniti(prima.ruolo);
    for(const Accesso::Utente &u : Accesso::elenco())
        if(u.nome == nome)
            prima = u;
    //Chi sta lavorando non puo' togliersi i permessi di amministratore
    const bool se_stesso = !nuovo && nome == Accesso::corrente().nome;

    QDialog scheda(this);
    scheda.setWindowTitle(nuovo ? tr("Nuovo utente") : tr("Utente %1").arg(nome));
    QLayout *cima = intestazione(nuovo ? tr("Nuovo utente") : tr("Utente %1").arg(nome),
                                 tr("Scegli il ruolo e, sezione per sezione, che cosa può fare."), &scheda);
    QLineEdit *utente = new QLineEdit(prima.nome, &scheda);
    utente->setReadOnly(!nuovo);
    QLineEdit *descrizione = new QLineEdit(prima.descrizione, &scheda);
    //I ruoli sono tutti in vista; il numero di ogni scelta e' il ruolo
    QButtonGroup *ruolo = new QButtonGroup(&scheda);
    QVBoxLayout *scelte = new QVBoxLayout;
    scelte->setSpacing(4);
    for(Accesso::Ruolo r : {Accesso::Amministratore, Accesso::Operatore, Accesso::Consultazione}){
        QRadioButton *scelta = new QRadioButton(Accesso::nomeRuolo(r), &scheda);
        scelta->setChecked(r == prima.ruolo);
        scelta->setEnabled(!se_stesso);
        ruolo->addButton(scelta, int(r));
        scelte->addWidget(scelta);
    }
    QCheckBox *attivo = new QCheckBox(tr("Può entrare nel programma"), &scheda);
    attivo->setChecked(prima.attivo);
    attivo->setEnabled(!se_stesso);
    QLineEdit *password = Accesso::campoPassword(&scheda);
    QLineEdit *ripetuta = Accesso::campoPassword(&scheda);
    utente->setPlaceholderText(tr("lettere minuscole e cifre"));
    password->setPlaceholderText(tr("almeno %1 caratteri").arg(lunghezza_minima));
    if(!nuovo)
        password->setPlaceholderText(tr("Vuota: resta quella attuale"));
    QLabel *che_cosa = tenue(QString(), &scheda);

    QFormLayout *dati = new QFormLayout;
    dati->setRowWrapPolicy(QFormLayout::WrapAllRows);
    dati->setVerticalSpacing(6);
    dati->addRow(tr("Utente"), utente);
    dati->addRow(tr("Nome e cognome"), descrizione);
    dati->addRow(tr("Ruolo"), scelte);
    dati->addRow(QString(), che_cosa);
    dati->addRow(QString(), attivo);
    dati->addRow(tr("Password"), password);
    dati->addRow(tr("Ripeti la password"), ripetuta);

    //Una riga per sezione, una colonna per azione
    QGroupBox *permessi = new QGroupBox(tr("Permessi"), &scheda);
    QWidget *foglio = new QWidget;
    QGridLayout *griglia = new QGridLayout(foglio);
    const QStringList azioni = Accesso::azioni();
    //Titoli su due righe e sezioni a capo: la finestra deve stare anche negli schermi piccoli
    for(int colonna = 0; colonna < azioni.size(); ++colonna){
        const QString &azione = azioni.at(colonna);
        QLabel *testa = new QLabel(azione == "vedi" ? tr("Vede\no usa")
                                   : azione == "modifica" ? tr("Inserisce\ne modifica")
                                   : Accesso::nomeAzione(azione), foglio);
        testa->setAlignment(Qt::AlignCenter);
        griglia->addWidget(testa, 0, colonna+1, Qt::AlignHCenter);
    }
    const int larghezza_sezioni = 270;
    QList<QPair<QString,QCheckBox*> > caselle;
    int riga = 1;
    for(const Accesso::Sezione &sezione : Accesso::sezioni()){
        QLabel *titolo = new QLabel(sezione.nome, foglio);
        titolo->setWordWrap(true);
        titolo->setFixedWidth(larghezza_sezioni);
        titolo->ensurePolished();
        titolo->setMinimumHeight(qMax(24, titolo->heightForWidth(larghezza_sezioni)));
        griglia->addWidget(titolo, riga, 0);
        for(const QString &azione : sezione.azioni){
            QCheckBox *c = new QCheckBox(foglio);
            c->setToolTip(sezione.nome+": "+Accesso::nomeAzione(azione));
            griglia->addWidget(c, riga, azioni.indexOf(azione)+1, Qt::AlignHCenter);
            caselle << qMakePair(azione+"."+sezione.codice, c);
        }
        ++riga;
    }
    griglia->setRowStretch(riga, 1);
    griglia->setColumnStretch(0, 1);
    QScrollArea *scorrimento = new QScrollArea(permessi);
    scorrimento->setWidget(foglio);
    scorrimento->setWidgetResizable(true);
    scorrimento->setMinimumSize(foglio->sizeHint().width()+30, 300);
    QPushButton *tutto = new QPushButton(tr("Seleziona tutto"), permessi);
    QPushButton *niente = new QPushButton(tr("Togli tutto"), permessi);
    tutto->setAutoDefault(false);
    niente->setAutoDefault(false);
    QHBoxLayout *rapidi = new QHBoxLayout;
    rapidi->addWidget(tutto);
    rapidi->addWidget(niente);
    rapidi->addStretch();
    QVBoxLayout *riquadro = new QVBoxLayout(permessi);
    riquadro->addWidget(scorrimento);
    riquadro->addLayout(rapidi);

    //L'amministratore puo' tutto; chi consulta non modifica; senza "vede" il resto non vale
    auto abilita = [&](){
        const Accesso::Ruolo r = Accesso::Ruolo(ruolo->checkedId());
        che_cosa->setText(spiega_ruolo(r));
        QStringList visibili;
        for(const auto &voce : qAsConst(caselle))
            if(voce.first.startsWith("vedi.") && (r == Accesso::Amministratore || voce.second->isChecked()))
                visibili << voce.first.section('.', 1);
        for(const auto &voce : qAsConst(caselle)){
            const bool vietato = r == Accesso::Consultazione
                    && (voce.first.startsWith("modifica.") || voce.first.startsWith("elimina.")
                        || Accesso::scrive(voce.first.section('.', 1)));
            const bool possibile = !vietato && (voce.first.startsWith("vedi.")
                                                || visibili.contains(voce.first.section('.', 1)));
            voce.second->setEnabled(r != Accesso::Amministratore && possibile);
            if(r == Accesso::Amministratore)
                voce.second->setChecked(true);
            else if(!possibile)
                voce.second->setChecked(false);
        }
    };
    auto mostra = [&](const QStringList &scelti){
        for(const auto &voce : qAsConst(caselle))
            voce.second->setChecked(scelti.contains(voce.first));
        abilita();
    };
    mostra(prima.permessi);
    for(QAbstractButton *scelta : ruolo->buttons())
        connect(scelta, &QAbstractButton::toggled, &scheda, [&](bool scelto){
            if(scelto)
                mostra(Accesso::predefiniti(Accesso::Ruolo(ruolo->checkedId())));
        });
    for(const auto &voce : qAsConst(caselle))
        if(voce.first.startsWith("vedi."))
            connect(voce.second, &QCheckBox::clicked, &scheda, [&](){ abilita(); });
    connect(tutto, &QPushButton::clicked, &scheda, [&](){
        QStringList scelti;
        for(const auto &voce : qAsConst(caselle))
            scelti << voce.first;
        mostra(scelti);
    });
    connect(niente, &QPushButton::clicked, &scheda, [&](){ mostra(QStringList()); });

    QDialogButtonBox *pulsanti = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &scheda);
    pulsanti->button(QDialogButtonBox::Save)->setText(tr("Salva"));
    pulsanti->button(QDialogButtonBox::Save)->setProperty("primario", true);
    pulsanti->button(QDialogButtonBox::Cancel)->setText(tr("Annulla"));
    //I dati a sinistra, i permessi a destra
    QGroupBox *anagrafica = new QGroupBox(tr("Utente"), &scheda);
    anagrafica->setLayout(dati);
    anagrafica->setFixedWidth(360);
    QHBoxLayout *centro = new QHBoxLayout;
    centro->setSpacing(12);
    centro->addWidget(anagrafica);
    centro->addWidget(permessi, 1);
    QVBoxLayout *disposizione = new QVBoxLayout(&scheda);
    disposizione->setContentsMargins(18, 16, 18, 14);
    disposizione->setSpacing(12);
    disposizione->addLayout(cima);
    disposizione->addLayout(centro, 1);
    disposizione->addWidget(pulsanti);
    scheda.resize(1060, 700);
    connect(pulsanti, &QDialogButtonBox::rejected, &scheda, &QDialog::reject);
    connect(pulsanti, &QDialogButtonBox::accepted, &scheda, [&](){
        Accesso::Utente dopo;
        dopo.nome = utente->text().trimmed().toLower();
        dopo.descrizione = descrizione->text().trimmed();
        dopo.ruolo = Accesso::Ruolo(ruolo->checkedId());
        dopo.attivo = attivo->isChecked();
        for(const auto &voce : qAsConst(caselle))
            if(voce.second->isChecked())
                dopo.permessi << voce.first;

        QString problema;
        if(!Accesso::nomeValido(dopo.nome))
            problema = tr("Il nome utente va da 2 a 28 caratteri: lettere minuscole, cifre, punto, trattino.");
        else if(nuovo || !password->text().isEmpty() || !ripetuta->text().isEmpty())
            problema = problema_password(password->text(), ripetuta->text());
        if(problema.isEmpty() && nuovo)
            for(const Accesso::Utente &u : Accesso::elenco())
                if(u.nome == dopo.nome)
                    problema = tr("Questo utente esiste già.");
        if(problema.isEmpty()){
            const QSqlDatabase db = QSqlDatabase::database();
            if(!Accesso::salva(db, dopo, password->text(), &problema))
                problema = tr("Salvataggio non riuscito.")+"\n\n"+problema;
        }
        if(!problema.isEmpty()){
            QMessageBox::warning(&scheda, "FabariaGest", problema);
            return;
        }
        scheda.accept();
    });

    if(scheda.exec() == QDialog::Accepted){
        leggi();
        QMessageBox::information(this, "FabariaGest", tr("Le modifiche valgono dal prossimo accesso dell'utente."));
    }
}

void GestioneUtenti::elimina_scelto()
{
    const QString nome = scelto();
    if(nome.isEmpty())
        return;
    if(nome == Accesso::corrente().nome){
        QMessageBox::warning(this, "FabariaGest", tr("Non puoi eliminare l'utente con cui sei entrato."));
        return;
    }
    if(QMessageBox::question(this, "FabariaGest", tr("Eliminare l'utente %1?").arg(nome),
                             QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    QString errore;
    if(!Accesso::elimina(QSqlDatabase::database(), nome, &errore))
        QMessageBox::warning(this, "FabariaGest", tr("Eliminazione non riuscita.")+"\n\n"+errore);
    leggi();
}

void GestioneUtenti::cambia_stato()
{
    Accesso::Utente u;
    for(const Accesso::Utente &voce : Accesso::elenco())
        if(voce.nome == scelto())
            u = voce;
    if(u.nome.isEmpty() || u.nome == Accesso::corrente().nome)
        return;
    u.attivo = !u.attivo;
    if(!u.attivo && QMessageBox::question(this, "FabariaGest",
            tr("Disattivare l'utente %1? Non potrà più entrare finché non lo riattivi. Se in questo momento "
               "sta lavorando, il blocco vale dal suo prossimo accesso.").arg(u.nome),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    const QSqlDatabase db = QSqlDatabase::database();
    QString errore;
    if(!Accesso::esegui(db, Accesso::comandiUtente(db, u, QString()), &errore))
        QMessageBox::warning(this, "FabariaGest", tr("Salvataggio non riuscito.")+"\n\n"+errore);
    leggi();
}

void GestioneUtenti::mostra_accessi(const QString &nome)
{
    QDialog finestra(this);
    finestra.setWindowTitle(tr("Registro accessi"));
    QLayout *cima = intestazione(tr("Registro accessi"),
            tr("Chi è entrato e uscito, da quale computer, e i tentativi rifiutati. I tentativi rifiutati compaiono "
               "dopo il primo accesso riuscito dallo stesso computer."), &finestra);

    QComboBox *chi = new QComboBox(&finestra);
    chi->addItem(tr("Tutti gli utenti"), QString());
    QSqlQuery nomi = DatabaseSql::selectQueryExec(
            "SELECT nome_utente FROM accessi_utenti UNION SELECT nome_utente FROM utenti_programma ORDER BY 1");
    while(nomi.next())
        chi->addItem(nomi.value(0).toString(), nomi.value(0).toString());
    chi->setCurrentIndex(qMax(0, chi->findData(nome)));
    chi->setMinimumWidth(200);
    QDateEdit *dal = new QDateEdit(QDate::currentDate().addDays(-30), &finestra);
    QDateEdit *al = new QDateEdit(QDate::currentDate(), &finestra);
    for(QDateEdit *data : {dal, al}){
        data->setCalendarPopup(true);
        data->setDisplayFormat("dd/MM/yyyy");
    }

    QHBoxLayout *filtri = new QHBoxLayout;
    filtri->addWidget(new QLabel(tr("Utente"), &finestra));
    filtri->addWidget(chi);
    filtri->addSpacing(10);
    filtri->addWidget(new QLabel(tr("Dal"), &finestra));
    filtri->addWidget(dal);
    filtri->addWidget(new QLabel(tr("Al"), &finestra));
    filtri->addWidget(al);
    filtri->addStretch();

    QTableWidget *tabella = Tabelle::crea({tr("Data e ora"), tr("Utente"), tr("Computer"), tr("Evento")}, 2, &finestra);
    QLabel *quanti = tenue(QString(), &finestra);
    QDialogButtonBox *chiudi = new QDialogButtonBox(QDialogButtonBox::Close, &finestra);
    chiudi->button(QDialogButtonBox::Close)->setText(tr("Chiudi"));
    connect(chiudi, &QDialogButtonBox::rejected, &finestra, &QDialog::reject);

    auto carica = [&](){
        const int massimo = 1000;
        QString testo = "SELECT data_ora,nome_utente,computer,evento FROM accessi_utenti WHERE data_ora>=? AND data_ora<?";
        QVariantList valori{dal->date().toString("yyyy-MM-dd"), al->date().addDays(1).toString("yyyy-MM-dd")};
        if(!chi->currentData().toString().isEmpty()){
            testo += " AND nome_utente=?";
            valori << chi->currentData().toString();
        }
        testo += " ORDER BY data_ora DESC,id DESC LIMIT "+QString::number(massimo);
        tabella->setRowCount(0);
        QSqlQuery query = DatabaseSql::selectQueryExec(testo, valori);
        while(query.next()){
            const QString evento = query.value(3).toString();
            const QList<QTableWidgetItem*> celle{
                new QTableWidgetItem(query.value(0).toDateTime().toString("dd/MM/yyyy HH:mm:ss")),
                new QTableWidgetItem(query.value(1).toString()),
                new QTableWidgetItem(query.value(2).toString()),
                new QTableWidgetItem(nome_evento(evento))};
            //I tentativi rifiutati devono saltare all'occhio
            if(evento != "accesso" && evento != "uscita")
                for(QTableWidgetItem *cella : celle)
                    cella->setForeground(QColor("#dc2626"));
            Tabelle::aggiungi(tabella, celle);
        }
        quanti->setText(tabella->rowCount() < massimo ? tr("Righe: %1").arg(tabella->rowCount())
                        : tr("Sono mostrate le ultime %1 righe: restringi il periodo.").arg(massimo));
    };
    connect(chi, QOverload<int>::of(&QComboBox::currentIndexChanged), &finestra, [&](){ carica(); });
    connect(dal, &QDateEdit::dateChanged, &finestra, [&](){ carica(); });
    connect(al, &QDateEdit::dateChanged, &finestra, [&](){ carica(); });
    carica();

    QVBoxLayout *disposizione = new QVBoxLayout(&finestra);
    disposizione->setContentsMargins(18, 16, 18, 14);
    disposizione->setSpacing(12);
    disposizione->addLayout(cima);
    disposizione->addLayout(filtri);
    disposizione->addWidget(tabella, 1);
    disposizione->addWidget(quanti);
    disposizione->addWidget(chiudi);
    finestra.resize(900, 600);
    finestra.exec();
}

//L'account comune creato dall'installazione per gli altri computer: finche' e' aperto,
//chi ne conosce la password entra nel database senza essere un utente
void GestioneUtenti::blocca_condiviso(bool blocca)
{
    if(blocca && QMessageBox::question(this, "FabariaGest",
            tr("L'account \"fabaria_rete\" non potrà più collegarsi: ogni postazione dovrà entrare con un utente. Continuare?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    QString errore;
    if(Accesso::esegui(QSqlDatabase::database(),
                       {QString("ALTER USER 'fabaria_rete'@'%' ACCOUNT ")+(blocca ? "LOCK" : "UNLOCK")}, &errore))
        QMessageBox::information(this, "FabariaGest", blocca ? tr("Account bloccato.") : tr("Account sbloccato."));
    else
        QMessageBox::warning(this, "FabariaGest",
                             tr("Operazione non riuscita: l'account potrebbe non esistere su questo server.")+"\n\n"+errore);
}

void GestioneUtenti::disattiva()
{
    if(QMessageBox::warning(this, "FabariaGest",
            tr("Tutti gli utenti vengono eliminati e il programma torna a collegarsi senza chiedere l'accesso. "
               "Le postazioni in rete dovranno avere di nuovo l'utente e la password del database. Continuare?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    const QSqlDatabase db = QSqlDatabase::database();
    QString errore, ignorato;
    //Puo' non esistere
    Accesso::esegui(db, {"ALTER USER 'fabaria_rete'@'%' ACCOUNT UNLOCK"}, &ignorato);
    const QString io = Accesso::corrente().nome;
    for(const Accesso::Utente &u : Accesso::elenco()){
        if(u.nome != io && !Accesso::elimina(db, u.nome, &errore)){
            QMessageBox::warning(this, "FabariaGest", tr("Eliminazione non riuscita.")+"\n\n"+errore);
            leggi();
            return;
        }
    }
    //Il proprio utente per ultimo, e prima la riga: eliminato l'account non si puo' piu' scrivere
    const QString mio = Defines::testoSql(Accesso::utenteDatabase(io));
    if(!Accesso::esegui(db, {"DELETE FROM utenti_programma", "DROP USER IF EXISTS '"+mio+"'@'%', '"+mio+"'@'localhost'"},
                        &errore)){
        QMessageBox::warning(this, "FabariaGest", tr("Eliminazione non riuscita.")+"\n\n"+errore);
        return;
    }
    settingsManager->setGeneralValue("Database/accesso_utenti", false);
    riavvia();
}
