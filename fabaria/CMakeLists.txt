project(FabariaGest)
cmake_policy(SET CMP0020 NEW)
cmake_minimum_required(VERSION 3.10)

set( CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/modules )

if(WIN32)
SET( CMAKE_CXX_FLAGS  "-fexceptions -std=c++14 -mwindows -fPIC" )
ELSE()
SET( CMAKE_CXX_FLAGS  "-fexceptions -std=c++14 -fPIC" )
ENDIF()

set(FabariaGest "FabariaGest")

set(fabaria_includes
${CMAKE_BINARY_DIR}
${CMAKE_CURRENT_SOURCE_DIR}/../xlsx
${CMAKE_BINARY_DIR}/initdb
${CMAKE_BINARY_DIR}/log_man
)

include_directories(${fabaria_includes} )

set(FabariaGest_moc_hdrs 
	about.h
	articoli.h
	azienda.h
	banche.h
	barra_laterale.h
	lingua.h
	carico_mag.h
	categoria.h
	causali.h
	chiudi_anno_contabile.h
	classe.h
	cod_fisc.h
	comuni.h
	completer.h
	databasesql.cpp
	Debug.h
	ddt.h
	ddt_righe.h
	details_plugin.h
	dialog_fattura.h
	dialog_fattura_acq.h
	distinta_riba.h
	minitutorial.h
	selezionamag.h
	ean13.h
	esci.h
	f_rest.h
	fatt_acq.h
	fatt_new.h
	fattura.h
	fattura_elettronica.h
	fattura_rg.h
	fornitori.h
	frame.h
	image_resize.h
	imagescene.h
	impo_iva_toto.h
	imposta_anno.h
	inserisci_articolo.h
	schermata_documento.h
	documenti.h
	tipi_documento.h
	aggiornamento_db.h
	itdelegato.h
	iva.h
	LineEditDelegate.h
	listino.h
	listaemail.h
	mainwindow.h
	magazzino.h
	misure.h
	ordine.h
	FProcess.h
	ordine_righe.h
	LineEdit.h
	pag.h
	pluginmanager.h
	pref.h
	preventivi.h
	preventivi_rg.h
	print.h
	resizedialog.h
	scadenze.h
	pannello_scadenze.h
	ricalcola_importi.h
	rientro_magazzino.h
	scarico_mag.h
	settingsmanager.h
	splashscreen.h
	user.h
	utils.h
	email_send.h
	ListBox.h
	lista_invio_mail.h
	tema.h
	agenti.h 
	riep_agent.h 
	statistiche.h
	reg_iva.h
	IconFileProvider.h
	defines.h
	inputdialogcombo.h
	fabariaapplication.h
)


qt5_wrap_cpp(FabariaGest_mocs ${FabariaGest_moc_hdrs})


set(FabariaGest_uis 
	ui/about.ui
	ui/articoli.ui
	ui/azienda.ui
	ui/banche.ui
	ui/carico_mag.ui
	ui/categoria.ui
	ui/causali.ui
	ui/chiudi_anno_contabile.ui
	ui/cod_fisc.ui
	ui/comuni.ui
	ui/ddt.ui
	ui/ddt_righe.ui
	ui/details_plugin.ui
	ui/dialog_fattura.ui
	ui/minitutorial.ui
	ui/dialog_fattura_acq.ui
	ui/distinta_riba.ui
	ui/esci.ui
	ui/f_rest.ui
	ui/fatt_acq.ui
	ui/selezionamag.ui
	ui/fatt_new.ui
	ui/fattura.ui
	ui/fattura_elettronica.ui
	ui/fattura_rg.ui
	ui/fornitori.ui
	ui/imposta_anno.ui
	ui/inserisci_articolo.ui
	ui/iva.ui
	ui/listino.ui
	ui/listaemail.ui
	ui/mainwindow.ui
	ui/magazzino.ui
	ui/misure.ui
	ui/ordine.ui
	ui/ordine_righe.ui
	ui/pag.ui
	ui/pluginmanager.ui
	ui/pref.ui
	ui/preventivi.ui
	ui/preventivi_rg.ui
	ui/scadenze.ui
	ui/scarico_mag.ui
	ui/user.ui
	ui/email_send.ui
	ui/lista_invio_mail.ui
	ui/agenti.ui
	ui/reg_iva.ui
	ui/inputdialogcombo.ui
)

qt5_wrap_ui(FabariaGest_ui_hdrs ${FabariaGest_uis})


set(FabariaGest_srcs 
	accesso.cpp
	cifratura.cpp
	gestione_utenti.cpp
	righe_documento.cpp
	modello_html.cpp
	statistiche.cpp
	statistiche_dati.cpp
	grafico_mensile.cpp
	scheda_comune.cpp
	elenco_documento.cpp
	elenco_limitato.cpp
	esportazione.cpp
	aggiornamento_elenchi.cpp
	numeri_riservati.cpp
	codice_qr.cpp
	qrcodegen.cpp
	provvigioni.cpp
	pannello_scadenze.cpp
	ricalcola_importi.cpp
	rientro_magazzino.cpp
	about.cpp
	articoli.cpp
	azienda.cpp
	banche.cpp
	barra_laterale.cpp
	carico_mag.cpp
	categoria.cpp
	causali.cpp
	chiudi_anno_contabile.cpp
	classe.cpp
	cod_fisc.cpp
	comuni.cpp
	completer.cpp
	databasesql.cpp
	Debug.cpp
	ddt.cpp
	ddt_righe.cpp
	details_plugin.cpp
	dialog_fattura.cpp
	dialog_fattura_acq.cpp
	distinta_riba.cpp
	ean13.cpp
	esci.cpp
	minitutorial.cpp
	LineEdit.cpp
	selezionamag.cpp
	f_rest.cpp
	fatt_acq.cpp
	fatt_new.cpp
	fattura.cpp
	fattura_elettronica.cpp
	fatturapa.cpp
	aggiornamenti.cpp
	fatturapa_dati.cpp
	fattura_rg.cpp
	fornitori.cpp
	frame.cpp
	image_resize.cpp
	imagescene.cpp
	impo_iva_toto.cpp
	imposta_anno.cpp
	inserisci_articolo.cpp
	schermata_documento.cpp
	documenti.cpp
	tipi_documento.cpp
	aggiornamento_db.cpp
	itdelegato.cpp
	iva.cpp
	LineEditDelegate.cpp
	listino.cpp
	ListBox.cpp
	listaemail.cpp
	mainwindow.cpp
	magazzino.cpp
	main.cpp
	misure.cpp
	ordine.cpp
	ordine_righe.cpp
	pag.cpp
	pluginmanager.cpp
	pref.cpp
	preventivi.cpp
	preventivi_rg.cpp
	print.cpp
	stampa_comune.cpp
	resizedialog.cpp
	scadenze.cpp
	scarico_mag.cpp
	settingsmanager.cpp
	splashscreen.cpp
	user.cpp
	email_send.cpp
	lista_invio_mail.cpp
	tema.cpp
	FProcess.cpp
	agenti.cpp
	riep_agent.cpp 
	reg_iva.cpp
	defines.cpp
	IconFileProvider.cpp
	inputdialogcombo.cpp
	fabariaapplication.cpp
)

qt5_add_resources(RESOURCE_FILES fabaria.qrc) 

# La traduzione inglese si genera da English.ts durante la compilazione e finisce nel programma
find_package(Qt5 REQUIRED COMPONENTS LinguistTools)
# Cifratura delle copie di sicurezza
find_package(OpenSSL REQUIRED)
set_source_files_properties(language/English.ts PROPERTIES OUTPUT_LOCATION ${CMAKE_CURRENT_BINARY_DIR})
qt5_add_translation(TRADUZIONI_QM language/English.ts)
configure_file(language/traduzioni.qrc ${CMAKE_CURRENT_BINARY_DIR}/traduzioni.qrc COPYONLY)
qt5_add_resources(RISORSE_TRADUZIONI ${CMAKE_CURRENT_BINARY_DIR}/traduzioni.qrc)
list(APPEND RESOURCE_FILES ${RISORSE_TRADUZIONI})


IF(WIN32)
	ENABLE_LANGUAGE(RC)
	SET(WINRC "${CMAKE_CURRENT_SOURCE_DIR}/winicon.rc")
	ADD_DEFINITIONS(-D__USE_MINGW_ANSI_STDIO=1)
ENDIF(WIN32)

if (APPLE)
    set(SOURCE_FILES ${SOURCE_FILES} images/logo4.icns)
    set_source_files_properties(images/logo4.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    ADD_EXECUTABLE(FabariaGest MACOSX_BUNDLE ${FabariaGest_srcs} ${FabariaGest_mocs} ${FabariaGest_ui_hdrs} ${RESOURCE_FILES} ${WINRC} ${SOURCE_FILES})
else()
ADD_EXECUTABLE(FabariaGest ${FabariaGest_srcs} ${FabariaGest_mocs} ${FabariaGest_ui_hdrs} ${RESOURCE_FILES} ${WINRC} ${SOURCE_FILES})
endif()

target_link_libraries( FabariaGest
  anaclogclock_fabaria 
  initdb_fabaria
  log_man_fabaria
  smtp_fabaria
  xlsx_fabaria
  Qt5::Widgets Qt5::Xml
  Qt5::Network Qt5::Gui 
  Qt5::Sql Qt5::Core 
  Qt5::Svg Qt5::PrintSupport 
  Qt5::Quick Qt5::QuickWidgets
  Qt5::Qml 
  OpenSSL::Crypto
)


IF(WIN32)
    # Le librerie di Qt e del compilatore le raccoglie packaging/windows/build.sh
    INSTALL(TARGETS FabariaGest RUNTIME DESTINATION .)
    INSTALL(FILES "images/sito.html" "../README.md" "../LICENSE" "../LICENSE-qrcodegen.txt" "../CHANGELOG"
		DESTINATION . )
    INSTALL(FILES "../windows/gunzip.exe" "../windows/gzip.exe" "../windows/unzip.exe" DESTINATION ./windows )
    INSTALL(FILES "installdb/install_db.sql" DESTINATION ./installdb )
ELSEIF(APPLE)
    # Il pacchetto .app si completa con packaging/macos/build.sh
    INSTALL(TARGETS FabariaGest BUNDLE DESTINATION .)
ELSE()
    INSTALL( TARGETS FabariaGest RUNTIME DESTINATION ${FABARIAGEST_INSTALL_DIR})
    CONFIGURE_FILE("fabaria" "${CMAKE_CURRENT_BINARY_DIR}/avvio/fabaria" @ONLY)
    INSTALL( PROGRAMS "${CMAKE_CURRENT_BINARY_DIR}/avvio/fabaria" DESTINATION bin)
    INSTALL( FILES "images/logo4.png" "images/icona.png" "../LICENSE-qrcodegen.txt" DESTINATION ${FABARIAGEST_INSTALL_DIR})
    CONFIGURE_FILE("desktop/fabaria.desktop" "${CMAKE_CURRENT_BINARY_DIR}/avvio/fabaria.desktop" @ONLY)
    INSTALL( FILES "${CMAKE_CURRENT_BINARY_DIR}/avvio/fabaria.desktop" DESTINATION share/applications )
    INSTALL( FILES "installdb/install_db.sql" DESTINATION ${FABARIAGEST_INSTALL_DIR}/installdb )
    INSTALL( PROGRAMS "../packaging/linux/cifra-database.sh" DESTINATION ${FABARIAGEST_INSTALL_DIR} )
endif()
