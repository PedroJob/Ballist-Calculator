# CMakeLists.txt para testes unitários
cmake_minimum_required(VERSION 3.16)

# Encontrar e configurar framework de testes
find_package(GTest QUIET)

if(NOT GTest_FOUND)
    # Se Google Test não estiver instalado, baixar e compilar
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50cbfe8639f18cdab09e8c06e5bd33.zip
    )
    
    # Para Windows: prevenir sobrescrita de flags de compilação do projeto pai
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

# Incluir diretórios necessários
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Coletar arquivos de teste
file(GLOB TEST_SOURCES "*.cpp")

# Criar executável de testes
add_executable(RunTests ${TEST_SOURCES})

# Linkar com a biblioteca e Google Test
target_link_libraries(RunTests 
    PRIVATE 
        AjustesBalisticos
        gtest_main
        gtest
)

# Configurar propriedades do executável
set_target_properties(RunTests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Adicionar teste ao CTest
add_test(NAME AjustesBalisticosTests COMMAND RunTests)

# Configurações específicas do compilador para testes
if(MSVC)
    target_compile_options(RunTests PRIVATE /W4)
else()
    target_compile_options(RunTests PRIVATE -Wall -Wextra -pedantic)
endif()

# Definir diretório de trabalho para os testes
set_tests_properties(AjustesBalisticosTests PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)