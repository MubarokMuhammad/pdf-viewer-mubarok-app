cmake_minimum_required(VERSION 3.16)
project(PDFViewerMubarok VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Qt packages
find_package(Qt6 REQUIRED COMPONENTS 
    Core 
    Widgets 
    Pdf 
    PdfWidgets
)

# Find PoDoFo
find_package(PkgConfig REQUIRED)
pkg_check_modules(PODOFO REQUIRED libpodofo)

qt6_standard_project_setup()

# Source files
set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/zoomselector.cpp
    src/zoomselector.h
    src/pageselector.cpp
    src/pageselector.h
    src/pdfeditor.cpp
    src/pdfeditor.h
    src/custompdfview.cpp
    src/custompdfview.h
)

# Create executable
qt6_add_executable(PDFViewerMubarok ${SOURCES})

# Link Qt libraries and PoDoFo
target_link_libraries(PDFViewerMubarok PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Pdf
    Qt6::PdfWidgets
    ${PODOFO_LIBRARIES}
)

# Include PoDoFo directories
target_include_directories(PDFViewerMubarok PRIVATE ${PODOFO_INCLUDE_DIRS})
target_compile_options(PDFViewerMubarok PRIVATE ${PODOFO_CFLAGS_OTHER})

# Set target properties
set_target_properties(PDFViewerMubarok PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# Installation
install(TARGETS PDFViewerMubarok
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)