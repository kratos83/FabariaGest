project(xlsx)

cmake_minimum_required(VERSION 3.10)

set( CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/modules )

SET( CMAKE_CXX_FLAGS  "-fexceptions -std=c++14" )
if(WIN32)
	ADD_DEFINITIONS(-DQT_BUILD_XLSX_LIB)
ENDIF()

include_directories(${Qt5Widgets_INCLUDE_DIRS} ${Qt5Gui_INCLUDE_DIRS} 
		    ${Qt5Core_INCLUDE_DIRS} ${Qt5Gui_PRIVATE_INCLUDE_DIRS})
FIND_PACKAGE(Qt5Widgets REQUIRED)
FIND_PACKAGE(Qt5Gui REQUIRED)
FIND_PACKAGE(Qt5Core REQUIRED)

set(xlsx "xlsx")

set(xlsx_includes
${CMAKE_BINARY_DIR}/xlsx
)

include_directories(${xlsx_includes})

set(xlsx_moc_hdrs 
	xlsxdocpropscore_p.h 
    xlsxdocpropsapp_p.h 
    xlsxrelationships_p.h 
    xlsxutility_p.h 
    xlsxsharedstrings_p.h 
    xlsxcontenttypes_p.h 
    xlsxtheme_p.h 
    xlsxformat.h 
    xlsxworkbook.h 
    xlsxstyles_p.h 
    xlsxabstractsheet.h 
    xlsxabstractsheet_p.h 
    xlsxworksheet.h 
    xlsxworksheet_p.h 
    xlsxchartsheet.h 
    xlsxchartsheet_p.h 
    xlsxzipwriter_p.h 
    xlsxworkbook_p.h 
    xlsxformat_p.h 
    xlsxglobal.h 
    xlsxdrawing_p.h 
    xlsxzipreader_p.h 
    xlsxdocument.h 
    xlsxdocument_p.h 
    xlsxcell.h 
    xlsxcell_p.h 
    xlsxdatavalidation.h 
    xlsxdatavalidation_p.h 
    xlsxcellreference.h 
    xlsxcellrange.h 
    xlsxrichstring_p.h 
    xlsxrichstring.h 
    xlsxconditionalformatting.h 
    xlsxconditionalformatting_p.h 
    xlsxcolor_p.h 
    xlsxnumformatparser_p.h 
    xlsxdrawinganchor_p.h 
    xlsxmediafile_p.h 
    xlsxabstractooxmlfile.h 
    xlsxabstractooxmlfile_p.h 
    xlsxchart.h 
    xlsxchart_p.h 
    xlsxsimpleooxmlfile_p.h 
    xlsxcellformula.h 
    xlsxcellformula_p.h
)

qt5_wrap_cpp(xlsx_mocs ${xlsx_moc_hdrs})


set(xlsx_srcs 
	xlsxdocpropscore.cpp 
    xlsxdocpropsapp.cpp 
    xlsxrelationships.cpp 
    xlsxutility.cpp 
    xlsxsharedstrings.cpp 
    xlsxcontenttypes.cpp 
    xlsxtheme.cpp 
    xlsxformat.cpp 
    xlsxstyles.cpp 
    xlsxworkbook.cpp 
    xlsxabstractsheet.cpp 
    xlsxworksheet.cpp 
    xlsxchartsheet.cpp 
    xlsxzipwriter.cpp 
    xlsxdrawing.cpp 
    xlsxzipreader.cpp 
    xlsxdocument.cpp 
    xlsxcell.cpp 
    xlsxdatavalidation.cpp 
    xlsxcellreference.cpp 
    xlsxcellrange.cpp 
    xlsxrichstring.cpp 
    xlsxconditionalformatting.cpp 
    xlsxcolor.cpp 
    xlsxnumformatparser.cpp 
    xlsxdrawinganchor.cpp 
    xlsxmediafile.cpp 
    xlsxabstractooxmlfile.cpp 
    xlsxchart.cpp 
    xlsxsimpleooxmlfile.cpp 
    xlsxcellformula.cpp
)

LINK_LIBRARIES(-lpthread)

IF(WIN32)
    LINK_LIBRARIES(-lws2_32 -lwtsapi32 -lnetapi32 -luserenv -ladvapi32 ${QT_LIBRARIES})
    SET(CMAKE_MODULE_LINKER_FLAGS -Wl,-export-all-symbols)
endif(WIN32)

IF(WIN64)
ADD_DEFINITIONS(-D_X64)
ENDIF(WIN64)

LINK_LIBRARIES(-lpthread Qt5::Widgets Qt5::Gui Qt5::Core  )

ADD_LIBRARY(xlsx_fabaria SHARED ${xlsx_srcs} ${xlsx_mocs})


IF(WIN32)
    INSTALL( TARGETS xlsx_fabaria RUNTIME DESTINATION .)
else()
    INSTALL( TARGETS xlsx_fabaria LIBRARY DESTINATION ${LIB_DIR})
endif()
