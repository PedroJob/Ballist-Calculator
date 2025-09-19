cmake_minimum_required(VERSION 3.12)
project(ballistics_library VERSION 1.0.0 LANGUAGES CXX)

# Configurações do C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Opções de compilação
option(BUILD_PYTHON_BINDINGS "Build Python bindings" ON)
option(BUILD_TESTS "Build tests" ON)
option(BUILD_EXAMPLES "Build examples" ON)
option(BUILD_DOCS "Build documentation" ON)

# Configurações de compilação
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Flags de compilação
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra -pedantic")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -march=native")

# Incluir diretórios
include_directories(${CMAKE_SOURCE_DIR}/include)

# ============================================================================
# Biblioteca principal (estática)
# ============================================================================

set(BALLISTICS_SOURCES
    src/ballistics.cpp
    src/ballistics_calculator.cpp
)

set(BALLISTICS_HEADERS
    include/ballistics.h
    include/ballistics_calculator.h
)

# Biblioteca estática
add_library(ballistics_static STATIC ${BALLISTICS_SOURCES})
target_include_directories(ballistics_static PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Biblioteca compartilhada (opcional)
add_library(ballistics_shared SHARED ${BALLISTICS_SOURCES})
target_include_directories(ballistics_shared PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Propriedades das bibliotecas
set_target_properties(ballistics_static PROPERTIES
    OUTPUT_NAME ballistics
    VERSION ${PROJECT_VERSION}
    PUBLIC_HEADER "${BALLISTICS_HEADERS}"
)

set_target_properties(ballistics_shared PROPERTIES
    OUTPUT_NAME ballistics
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    PUBLIC_HEADER "${BALLISTICS_HEADERS}"
)

# Alias para uso interno
add_library(ballistics::static ALIAS ballistics_static)
add_library(ballistics::shared ALIAS ballistics_shared)

# ============================================================================
# Bindings Python (opcional)
# ============================================================================

if(BUILD_PYTHON_BINDINGS)
    find_package(pybind11 QUIET)
    
    if(pybind11_FOUND)
        pybind11_add_module(ballistics_py src/python_bindings.cpp)
        target_link_libraries(ballistics_py PRIVATE ballistics_static)
        target_compile_definitions(ballistics_py PRIVATE VERSION_INFO=${PROJECT_VERSION})
        
        # Propriedades do módulo Python
        set_target_properties(ballistics_py PROPERTIES
            CXX_VISIBILITY_PRESET "hidden"
            VISIBILITY_INLINES_HIDDEN YES
        )
        
        message(STATUS "Python bindings enabled")
    else()
        message(WARNING "pybind11 not found, Python bindings disabled")
        set(BUILD_PYTHON_BINDINGS OFF)
    endif()
endif()

# ============================================================================
# Testes (opcional)
# ============================================================================

if(BUILD_TESTS)
    enable_testing()
    
    # Procurar GoogleTest
    find_package(GTest QUIET)
    
    if(GTest_FOUND)
        add_subdirectory(tests)
        message(STATUS "Tests enabled")
    else()
        message(WARNING "GoogleTest not found, tests disabled")
        set(BUILD_TESTS OFF)
    endif()
endif()

# ============================================================================
# Exemplos (opcional)
# ============================================================================

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
    message(STATUS "Examples enabled")
endif()

# ============================================================================
# Documentação (opcional)
# ============================================================================

if(BUILD_DOCS)
    find_package(Doxygen QUIET)
    
    if(Doxygen_FOUND)
        # Configurar Doxygen
        set(DOXYGEN_INPUT_DIR ${CMAKE_SOURCE_DIR}/include)
        set(DOXYGEN_OUTPUT_DIR ${CMAKE_BINARY_DIR}/docs)
        set(DOXYGEN_INDEX_FILE ${DOXYGEN_OUTPUT_DIR}/html/index.html)
        
        configure_file(${CMAKE_SOURCE_DIR}/Doxyfile.in ${CMAKE_BINARY_DIR}/Doxyfile @ONLY)
        
        add_custom_command(OUTPUT ${DOXYGEN_INDEX_FILE}
                          DEPENDS ${BALLISTICS_HEADERS}
                          COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_BINARY_DIR}/Doxyfile
                          MAIN_DEPENDENCY ${CMAKE_BINARY_DIR}/Doxyfile
                          COMMENT "Generating documentation")
        
        add_custom_target(docs ALL DEPENDS ${DOXYGEN_INDEX_FILE})
        
        message(STATUS "Documentation enabled")
    else()
        message(WARNING "Doxygen not found, documentation disabled")
        set(BUILD_DOCS OFF)
    endif()
endif()

# ============================================================================
# Instalação
# ============================================================================

# Instalar bibliotecas
install(TARGETS ballistics_static ballistics_shared
    EXPORT ballistics-targets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
    PUBLIC_HEADER DESTINATION include
)

# Instalar bindings Python
if(BUILD_PYTHON_BINDINGS AND pybind11_FOUND)
    install(TARGETS ballistics_py
        LIBRARY DESTINATION ${CMAKE_INSTALL_PREFIX}/lib/python3/site-packages
    )
endif()

# Instalar arquivos de configuração
install(EXPORT ballistics-targets
    FILE ballistics-targets.cmake
    NAMESPACE ballistics::
    DESTINATION lib/cmake/ballistics
)

include(CMakePackageConfigHelpers)

# Criar arquivo de configuração
configure_package_config_file(
    ${CMAKE_SOURCE_DIR}/cmake/ballistics-config.cmake.in
    ${CMAKE_BINARY_DIR}/ballistics-config.cmake
    INSTALL_DESTINATION lib/cmake/ballistics
)

# Criar arquivo de versão
write_basic_package_version_file(
    ${CMAKE_BINARY_DIR}/ballistics-config-version.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY AnyNewerVersion
)

# Instalar arquivos de configuração
install(FILES
    ${CMAKE_BINARY_DIR}/ballistics-config.cmake
    ${CMAKE_BINARY_DIR}/ballistics-config-version.cmake
    DESTINATION lib/cmake/ballistics
)

# Instalar documentação
if(BUILD_DOCS AND Doxygen_FOUND)
    install(DIRECTORY ${DOXYGEN_OUTPUT_DIR}/html
        DESTINATION share/doc/ballistics
        OPTIONAL
    )
endif()

# ============================================================================
# Empacotamento
# ============================================================================

set(CPACK_PACKAGE_NAME "ballistics")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Biblioteca de Cálculo Balístico 4-DoF")
set(CPACK_PACKAGE_VENDOR "Biblioteca Balística C++")
set(CPACK_PACKAGE_CONTACT "ballistics@example.com")

# Configurações específicas do sistema
if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop;TGZ")
else()
    set(CPACK_GENERATOR "DEB;RPM;TGZ")
endif()

# Configurações DEB
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6 (>= 2.17)")
set(CPACK_DEBIAN_PACKAGE_SECTION "science")

# Configurações RPM
set(CPACK_RPM_PACKAGE_GROUP "Applications/Engineering")
set(CPACK_RPM_PACKAGE_LICENSE "MIT")

include(CPack)

# ============================================================================
# Informações de build
# ============================================================================

message(STATUS "")
message(STATUS "Ballistics Library Configuration:")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "")
message(STATUS "Features:")
message(STATUS "  Python bindings: ${BUILD_PYTHON_BINDINGS}")
message(STATUS "  Tests: ${BUILD_TESTS}")
message(STATUS "  Examples: ${BUILD_EXAMPLES}")
message(STATUS "  Documentation: ${BUILD_DOCS}")
message(STATUS "")