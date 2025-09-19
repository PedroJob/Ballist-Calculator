/**
 * @file tipos_dados.h
 * @brief Definições de tipos e estruturas de dados para fatores de ajuste balístico
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 * 
 * Este arquivo contém todas as definições de tipos, enums e estruturas
 * utilizadas pela biblioteca de fatores de ajuste balístico.
 */

#ifndef AJUSTES_BALISTICOS_TIPOS_DADOS_H
#define AJUSTES_BALISTICOS_TIPOS_DADOS_H

#include <vector>
#include <cstdint>

namespace AjustesBalisticos {

/**
 * @brief Constantes matemáticas utilizadas nos cálculos
 */
namespace Constantes {
    constexpr double PI = 3.14159265358979323846;          ///< Valor de PI
    constexpr double RADMIL = 0.000981747704;              ///< Conversão de radianos para mils
    constexpr double MILRAD = 1019.716212977928;           ///< Conversão de mils para radianos
    constexpr double RAIO_TERRA = 6371000.0;               ///< Raio da Terra em metros
}

/**
 * @brief Códigos de erro para operações da biblioteca
 */
enum class StatusCode : int32_t {
    SUCESSO = 0,                    ///< Operação bem-sucedida
    ERRO_PARAMETROS_INVALIDOS = -1, ///< Parâmetros de entrada inválidos
    ERRO_CALCULO = -2,              ///< Erro durante cálculos matemáticos
    ERRO_CONVERGENCIA = -3,         ///< Falha na convergência do algoritmo
    ERRO_DADOS_INSUFICIENTES = -4,  ///< Dados insuficientes para cálculo
    ERRO_MEMORIA = -5,              ///< Erro de alocação de memória
    ERRO_CONFIGURACAO = -6          ///< Erro de configuração
};

/**
 * @brief Tipos de fatores de ajuste disponíveis
 */
enum class TipoFator : uint8_t {
    FATOR_DE_FORMA = 0,    ///< Fator que afeta principalmente o alcance
    FATOR_DE_LIFT = 1,     ///< Fator que afeta principalmente a deriva
    FATOR_DE_YAW_DRAG = 2  ///< Fator de arrasto por ângulo de ataque
};

/**
 * @brief Métodos de interpolação disponíveis
 */
enum class MetodoInterpolacao : uint8_t {
    LAGRANGE = 0,       ///< Interpolação polinomial de Lagrange
    NEWTON = 1,         ///< Método de diferenças divididas de Newton
    SPLINE_CUBICA = 2   ///< Interpolação por splines cúbicas
};

/**
 * @brief Estrutura para representar um dado de tiro real
 * 
 * Esta estrutura armazena os dados medidos de um tiro real,
 * utilizados para calibração dos fatores de ajuste.
 */
struct DadoTiro {
    double elevacao;    ///< Elevação do tiro em mils (0-1600)
    double alcance;     ///< Alcance medido em metros
    double deriva;      ///< Deriva medida em mils
    
    /**
     * @brief Construtor padrão
     */
    DadoTiro() : elevacao(0.0), alcance(0.0), deriva(0.0) {}
    
    /**
     * @brief Construtor com parâmetros
     * @param elev Elevação em mils
     * @param alc Alcance em metros
     * @param der Deriva em mils
     */
    DadoTiro(double elev, double alc, double der) 
        : elevacao(elev), alcance(alc), deriva(der) {}
        
    /**
     * @brief Valida se os dados estão dentro de limites aceitáveis
     * @return true se os dados são válidos, false caso contrário
     */
    bool isValido() const {
        return (elevacao >= 0.0 && elevacao <= 1600.0) &&
               (alcance > 0.0 && alcance <= 50000.0) &&
               (deriva >= -200.0 && deriva <= 200.0);
    }
};

/**
 * @brief Estrutura para representar um polinômio cúbico
 * 
 * Representa um polinômio da forma: f(x) = a3*x³ + a2*x² + a1*x + a0
 */
struct PolinomioCubico {
    double a3;  ///< Coeficiente do termo cúbico
    double a2;  ///< Coeficiente do termo quadrático
    double a1;  ///< Coeficiente do termo linear
    double a0;  ///< Termo constante
    
    /**
     * @brief Construtor padrão (polinômio zero)
     */
    PolinomioCubico() : a3(0.0), a2(0.0), a1(0.0), a0(0.0) {}
    
    /**
     * @brief Construtor com coeficientes
     * @param coef3 Coeficiente cúbico
     * @param coef2 Coeficiente quadrático
     * @param coef1 Coeficiente linear
     * @param coef0 Termo constante
     */
    PolinomioCubico(double coef3, double coef2, double coef1, double coef0)
        : a3(coef3), a2(coef2), a1(coef1), a0(coef0) {}
    
    /**
     * @brief Avalia o polinômio para um dado valor de x
     * @param x Valor da variável independente
     * @return Valor do polinômio em x
     */
    double avaliar(double x) const {
        return a3 * x * x * x + a2 * x * x + a1 * x + a0;
    }
    
    /**
     * @brief Converte o polinômio para um vetor de coeficientes
     * @return Vetor com coeficientes [a0, a1, a2, a3]
     */
    std::vector<double> paraVetor() const {
        return {a0, a1, a2, a3};
    }
};

/**
 * @brief Estrutura para parâmetros de configuração dos cálculos
 */
struct ParametrosCalculo {
    double precisao;          ///< Precisão para convergência (padrão: 1e-6)
    double passo;             ///< Passo para derivadas numéricas (padrão: 1e-4)
    int maxIteracoes;         ///< Máximo de iterações para convergência (padrão: 50)
    double twist;             ///< Taxa de rotação do cano em cal/rev (padrão: 18)
    
    /**
     * @brief Construtor com valores padrão
     */
    ParametrosCalculo() 
        : precisao(1e-6), passo(1e-4), maxIteracoes(50), twist(18.0) {}
        
    /**
     * @brief Valida se os parâmetros estão dentro de limites aceitáveis
     * @return true se os parâmetros são válidos, false caso contrário
     */
    bool isValido() const {
        return (precisao > 1e-10 && precisao < 1e-2) &&
               (passo > 1e-6 && passo < 1e-1) &&
               (maxIteracoes > 0 && maxIteracoes <= 1000) &&
               (twist > 5.0 && twist < 100.0);
    }
};

/**
 * @brief Estrutura para resultados de cálculo de trajetória
 */
struct ResultadoTrajetoria {
    double alcance;      ///< Alcance calculado em metros
    double deriva;       ///< Deriva calculada em mils
    double tempoVoo;     ///< Tempo de voo em segundos
    StatusCode status;   ///< Status da operação
    
    /**
     * @brief Construtor padrão
     */
    ResultadoTrajetoria() 
        : alcance(0.0), deriva(0.0), tempoVoo(0.0), status(StatusCode::ERRO_CALCULO) {}
        
    /**
     * @brief Construtor com parâmetros
     * @param alc Alcance em metros
     * @param der Deriva em mils
     * @param tempo Tempo de voo em segundos
     * @param stat Status da operação
     */
    ResultadoTrajetoria(double alc, double der, double tempo, StatusCode stat)
        : alcance(alc), deriva(der), tempoVoo(tempo), status(stat) {}
        
    /**
     * @brief Verifica se o resultado é válido
     * @return true se o cálculo foi bem-sucedido, false caso contrário
     */
    bool isValido() const {
        return status == StatusCode::SUCESSO;
    }
};

/**
 * @brief Estrutura para representar fatores de ajuste calculados
 */
struct FatoresCalculados {
    std::vector<double> fatoresForma;  ///< Fatores de forma para cada elevação
    std::vector<double> fatoresLift;   ///< Fatores de lift para cada elevação
    PolinomioCubico polinomioForma;    ///< Polinômio para fator de forma
    PolinomioCubico polinomioLift;     ///< Polinômio para fator de lift
    double velocidade;                 ///< Velocidade inicial correspondente
    StatusCode status;                 ///< Status do cálculo
    
    /**
     * @brief Construtor padrão
     */
    FatoresCalculados() : velocidade(0.0), status(StatusCode::ERRO_CALCULO) {}
    
    /**
     * @brief Verifica se os fatores são válidos
     * @return true se os fatores foram calculados com sucesso
     */
    bool isValido() const {
        return status == StatusCode::SUCESSO && 
               !fatoresForma.empty() && 
               !fatoresLift.empty();
    }
};

} // namespace AjustesBalisticos

#endif // AJUSTES_BALISTICOS_TIPOS_DADOS_H