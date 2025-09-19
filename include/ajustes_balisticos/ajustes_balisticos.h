/**
 * @file ajustes_balisticos.h
 * @brief Header principal da Biblioteca de Fatores de Ajuste Balístico
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 * 
 * @mainpage Biblioteca de Fatores de Ajuste Balístico
 * 
 * @section intro_sec Introdução
 * 
 * Esta biblioteca implementa o cálculo e aplicação de fatores de ajuste balístico
 * conforme especificado no STANAG 4144, para projéteis não assistidos e
 * estabilizados por rotação.
 * 
 * @section features_sec Funcionalidades Principais
 * 
 * - Cálculo de fatores de forma e lift usando método de Newton
 * - Geração de polinômios interpoladores de Lagrange
 * - Interpolação entre velocidades usando splines cúbicas
 * - Aplicação de fatores em cálculos balísticos
 * - Validação rigorosa de dados de entrada
 * - Interface simples e bem documentada
 * 
 * @section usage_sec Uso Básico
 * 
 * @code
 * #include "ajustes_balisticos/ajustes_balisticos.h"
 * 
 * using namespace AjustesBalisticos;
 * 
 * // Criar dados de tiro reais
 * std::vector<DadoTiro> dados = {
 *     {400, 8500, 25},   // elevação, alcance, deriva
 *     {600, 12200, 35},
 *     {800, 14800, 42},
 *     {1000, 16300, 55}
 * };
 * 
 * // Calcular fatores
 * CalculadorFator calculador;
 * auto resultado = calculador.calcularFatores(dados, 830.0);
 * 
 * if (resultado.isValido()) {
 *     // Usar fatores para cálculo de trajetória
 *     GerenciadorAjustes gerenciador;
 *     gerenciador.adicionarFatores(resultado);
 *     
 *     auto trajetoria = gerenciador.calcularTrajetoria(600, 830);
 *     std::cout << "Alcance: " << trajetoria.alcance << " m" << std::endl;
 * }
 * @endcode
 * 
 * @section install_sec Instalação
 * 
 * Para usar esta biblioteca em seu projeto:
 * 
 * 1. Copie os headers para seu diretório de include
 * 2. Compile os arquivos .cpp junto com seu projeto
 * 3. Link a biblioteca estática resultante
 * 
 * @section requirements_sec Requisitos
 * 
 * - C++17 ou superior
 * - Compilador compatível (GCC 7+, MSVC 2017+, Clang 6+)
 * - CMake 3.16+ (para build)
 * 
 * @section license_sec Licença
 * 
 * Esta biblioteca está licenciada sob os termos definidos pelo projeto.
 * 
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 */

#ifndef AJUSTES_BALISTICOS_H
#define AJUSTES_BALISTICOS_H

/**
 * @brief Namespace principal da biblioteca
 * 
 * Contém todas as classes, funções e definições da biblioteca
 * de fatores de ajuste balístico.
 */
namespace AjustesBalisticos {

// Versão da biblioteca
#define AJUSTES_BALISTICOS_VERSION_MAJOR 1    ///< Versão principal
#define AJUSTES_BALISTICOS_VERSION_MINOR 0    ///< Versão secundária
#define AJUSTES_BALISTICOS_VERSION_PATCH 0    ///< Versão de correção

/**
 * @brief Obtém string com versão da biblioteca
 * @return String no formato "major.minor.patch"
 */
const char* obterVersao();

/**
 * @brief Obtém informações de build da biblioteca
 * @return String com data e hora de compilação
 */
const char* obterInfoBuild();

} // namespace AjustesBalisticos

// Incluir todos os headers públicos
#include "ajustes_balisticos/tipos_dados.h"
#include "ajustes_balisticos/calculador_fator.h"
#include "ajustes_balisticos/fator_de_ajuste.h"
#include "ajustes_balisticos/gerenciador_ajustes.h"

#endif // AJUSTES_BALISTICOS_H