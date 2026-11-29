project(initdb)
cmake_policy(SET CMP0020 NEW)
cmake_minimum_required(VERSION 3.10)

set( CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/modules )
SET( CMAKE_CXX_FLAGS  "-fexceptions -std=c++14 -fPIC" )

set(initdb "initdb")


include_directories(${Qt5Widgets_INCLUDE_DIRS} ${Qt5Gui_INCLUDE_DIRS} 
					${Qt5Core_INCLUDE_DIRS} ${Qt5Sql_INCLUDE_DIRS} )
FIND_PACKAGE(Qt5Widgets REQUIRED)
FIND_PACKAGE(Qt5Gui REQUIRED)
FIND_PACKAGE(Qt5Core REQUIRED)
FIND_PACKAGE(Qt5Sql REQUIRED)


set(initdb_includes
${CMAKE_BINARY_DIR}
)

include_directories(${initdb_includes})

set(initdb_uis 
	connessione.ui
)


qt5_wrap_ui(initdb_ui_hdrs ${initdb_uis})


set(initdb_moc_hdrs 
	connessione.h
	settingsmanager.h
	../fabaria/databasesql.h
	../fabaria/defines.h
	../fabaria/queryexception.h
	../fabaria/FProcess.h
)


qt5_wrap_cpp(initdb_mocs ${initdb_moc_hdrs})


set(initdb_srcs 
	connessione.cpp
	settingsmanager.cpp
	../fabaria/databasesql.cpp
	../fabaria/defines.cpp
	../fabaria/FProcess.cpp
	../fabaria/tema.cpp
)

#Il file delle risorse ha un nome proprio: con due "images.qrc" le risorse di una
#libreria nascondono quelle dell'altra, e lo script di installazione non si trova
qt5_add_resources(RESOURCE_FILES initdb.qrc) 

IF(WIN32)
    LINK_LIBRARIES(-lws2_32 -lwtsapi32 -lnetapi32 -luserenv -ladvapi32 ${QT_LIBRARIES})
    SET(CMAKE_MODULE_LINKER_FLAGS -Wl,-export-all-symbols)
endif(WIN32)

IF(WIN64)
ADD_DEFINITIONS(-D_X64)
ENDIF(WIN64)


LINK_LIBRARIES(-lpthread xlsx_fabaria Qt5::Widgets Qt5::Gui Qt5::Core Qt5::Sql  )


ADD_LIBRARY( initdb_fabaria SHARED ${initdb_srcs} ${initdb_ui_hdrs} ${initdb_mocs} ${RESOURCE_FILES})

IF(WIN32)
    INSTALL( TARGETS initdb_fabaria RUNTIME DESTINATION .)
else()
    INSTALL( TARGETS initdb_fabaria LIBRARY DESTINATION ${LIB_DIR})
endif()
