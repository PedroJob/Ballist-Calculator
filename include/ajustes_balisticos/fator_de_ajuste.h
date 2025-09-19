/**
 * @file fator_de_ajuste.h
 * @brief Classe para representar e avaliar fatores de ajuste balístico
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 * 
 * Esta classe representa um fator de ajuste individual (forma ou lift) e
 * fornece métodos para avaliação e interpolação entre diferentes velocidades.
 */

#ifndef AJUSTES_BALISTICOS_FATOR_DE_AJUSTE_H
#define AJUSTES_BALISTICOS_FATOR_DE_AJUSTE_H

#include "tipos_dados.h"
#include <vector>
#include <map>
#include <memory>

namespace AjustesBalisticos {

/**
 * @brief Classe para representar um fator de ajuste balístico
 * 
 * Esta classe armazena polinômios para diferentes velocidades e
 * fornece métodos para calcular o valor do fator para qualquer
 * combinação de ângulo e velocidade através de interpolação.
 * 
 * @details
 * A classe suporta:
 * - Armazenamento de múltiplos polinômios para diferentes velocidades
 * - Interpolação entre velocidades usando splines cúbicas
 * - Avaliação eficiente de fatores para condições específicas
 * - Validação de dados de entrada
 * 
 * @example
 * @code
 * FatorDeAjuste fatorForma(TipoFator::FATOR_DE_FORMA);
 * 
 * // Adicionar polinômio para velocidade de 800 m/s
 * PolinomioCubico poli(0.001, -0.01, 0.05, 0.95);
 * fatorForma.adicionarPolinomio(800.0, poli);
 * 
 * // Calcular fator para elevação de 600 mils e velocidade 800 m/s
 * double valor = fatorForma.calcularValor(600.0, 800.0);
 * @endcode
 */
class FatorDeAjuste {
public:
    /**
     * @brief Construtor padrão
     * @param tipo Tipo do fator de ajuste
     */
    explicit FatorDeAjuste(TipoFator tipo = TipoFator::FATOR_DE_FORMA);
    
    /**
     * @brief Destrutor
     */
    ~FatorDeAjuste();
    
    /**
     * @brief Obtém o tipo do fator
     * @return Tipo do fator de ajuste
     */
    TipoFator obterTipo() const;
    
    /**
     * @brief Define o tipo do fator
     * @param tipo Novo tipo do fator
     */
    void definirTipo(TipoFator tipo);
    
    /**
     * @brief Adiciona um polinômio para uma velocidade específica
     * 
     * @param velocidade Velocidade inicial em m/s
     * @param polinomio Polinômio cúbico para esta velocidade
     * @return StatusCode::SUCESSO se bem-sucedido
     * 
     * @pre velocidade deve estar entre 100 e 2000 m/s
     * @post Polinômio fica disponível para interpolação
     */
    StatusCode adicionarPolinomio(double velocidade, const PolinomioCubico& polinomio);
    
    /**
     * @brief Remove polinômio para uma velocidade específica
     * 
     * @param velocidade Velocidade a ser removida
     * @return StatusCode::SUCESSO se removido com sucesso
     */
    StatusCode removerPolinomio(double velocidade);
    
    /**
     * @brief Verifica se existe polinômio para uma velocidade
     * 
     * @param velocidade Velocidade a verificar
     * @return true se existe polinômio para esta velocidade
     */
    bool temPolinomio(double velocidade) const;
    
    /**
     * @brief Obtém lista de velocidades disponíveis
     * 
     * @return Vetor com velocidades que têm polinômios associados
     */
    std::vector<double> obterVelocidadesDisponiveis() const;
    
    /**
     * @brief Calcula valor do fator para elevação e velocidade específicas
     * 
     * Esta é a função principal da classe. Calcula o valor do fator
     * de ajuste para uma dada elevação e velocidade, usando interpolação
     * se necessário.
     * 
     * @param elevacao Elevação em mils (0-1600)
     * @param velocidade Velocidade inicial em m/s (100-2000)
     * @return Valor do fator de ajuste
     * 
     * @pre Deve haver pelo menos um polinômio registrado
     * @pre elevacao e velocidade devem estar dentro de limites válidos
     * 
     * @post Retorna valor interpolado se necessário
     * 
     * @throws std::invalid_argument Se parâmetros inválidos
     * @throws std::runtime_error Se não há dados suficientes para interpolação
     * 
     * @note Se a velocidade coincide exatamente com uma registrada,
     *       usa o polinômio correspondente diretamente
     * @note Caso contrário, interpola entre velocidades próximas
     */
    double calcularValor(double elevacao, double velocidade) const;
    
    /**
     * @brief Avalia polinômio para uma elevação específica
     * 
     * @param elevacao Elevação em mils
     * @param polinomio Polinômio a ser avaliado
     * @return Valor do polinômio na elevação especificada
     * 
     * @note A elevação é convertida automaticamente para radianos
     */
    static double avaliarPolinomio(double elevacao, const PolinomioCubico& polinomio);
    
    /**
     * @brief Obtém polinômio para uma velocidade específica
     * 
     * @param velocidade Velocidade desejada
     * @return Polinômio correspondente à velocidade
     * @throws std::out_of_range Se velocidade não está registrada
     */
    PolinomioCubico obterPolinomio(double velocidade) const;
    
    /**
     * @brief Limpa todos os polinômios armazenados
     */
    void limpar();
    
    /**
     * @brief Verifica se o fator está vazio (sem polinômios)
     * @return true se não há polinômios registrados
     */
    bool estaVazio() const;
    
    /**
     * @brief Obtém número de velocidades registradas
     * @return Número de polinômios armazenados
     */
    size_t numeroVelocidades() const;
    
    /**
     * @brief Define método de interpolação a ser usado
     * 
     * @param metodo Método de interpolação desejado
     * @return StatusCode::SUCESSO se bem-sucedido
     * 
     * @note O método padrão é SPLINE_CUBICA
     */
    StatusCode definirMetodoInterpolacao(MetodoInterpolacao metodo);
    
    /**
     * @brief Obtém método de interpolação atual
     * @return Método de interpolação em uso
     */
    MetodoInterpolacao obterMetodoInterpolacao() const;
    
    /**
     * @brief Valida parâmetros de entrada
     * 
     * @param elevacao Elevação a validar
     * @param velocidade Velocidade a validar
     * @return StatusCode indicando resultado da validação
     */
    static StatusCode validarParametros(double elevacao, double velocidade);
    
    /**
     * @brief Obtém intervalo de velocidades válido para interpolação
     * 
     * @return Par com velocidade mínima e máxima disponíveis
     * @throws std::runtime_error Se não há polinômios registrados
     */
    std::pair<double, double> obterIntervaloVelocidades() const;

private:
    /**
     * @brief Interpola valor entre duas velocidades conhecidas
     * 
     * @param elevacao Elevação em mils
     * @param velocidade Velocidade desejada
     * @param velocidadeInf Velocidade inferior mais próxima
     * @param velocidadeSup Velocidade superior mais próxima
     * @return Valor interpolado
     */
    double interpolarLinear(double elevacao, double velocidade,
                           double velocidadeInf, double velocidadeSup) const;
    
    /**
     * @brief Interpola usando splines cúbicas entre múltiplas velocidades
     * 
     * @param elevacao Elevação em mils
     * @param velocidade Velocidade desejada
     * @return Valor interpolado por spline
     */
    double interpolarSpline(double elevacao, double velocidade) const;
    
    /**
     * @brief Encontra velocidades mais próximas para interpolação
     * 
     * @param velocidade Velocidade desejada
     * @return Par com velocidades inferior e superior
     * @throws std::out_of_range Se velocidade está fora do intervalo
     */
    std::pair<double, double> encontrarVelocidadesProximas(double velocidade) const;
    
    /**
     * @brief Gera coeficientes de spline cúbica para uma elevação
     * 
     * @param elevacao Elevação em mils
     * @return Coeficientes da spline para interpolação
     */
    std::vector<double> gerarCoeficientesSpline(double elevacao) const;
    
    /**
     * @brief Avalia spline cúbica em um ponto específico
     * 
     * @param velocidade Velocidade onde avaliar
     * @param coeficientes Coeficientes da spline
     * @param velocidades Velocidades de controle da spline
     * @return Valor da spline no ponto especificado
     */
    double avaliarSpline(double velocidade,
                        const std::vector<double>& coeficientes,
                        const std::vector<double>& velocidades) const;

    // Membros privados
    TipoFator tipo_;                                    ///< Tipo do fator de ajuste
    std::map<double, PolinomioCubico> polinomios_;      ///< Polinômios por velocidade
    MetodoInterpolacao metodoInterpolacao_;             ///< Método de interpolação atual
    
    // Cache para otimização
    mutable std::vector<double> cacheVelocidades_;      ///< Cache de velocidades ordenadas
    mutable bool cacheValido_;                          ///< Flag de validade do cache
    
    /**
     * @brief Atualiza cache de velocidades ordenadas
     */
    void atualizarCache() const;
    
    // Constantes de validação
    static constexpr double ELEVACAO_MIN = 0.0;         ///< Elevação mínima válida (mils)
    static constexpr double ELEVACAO_MAX = 1600.0;      ///< Elevação máxima válida (mils)
    static constexpr double VELOCIDADE_MIN = 100.0;     ///< Velocidade mínima válida (m/s)
    static constexpr double VELOCIDADE_MAX = 2000.0;    ///< Velocidade máxima válida (m/s)
    static constexpr double TOLERANCIA_VELOCIDADE = 0.1; ///< Tolerância para comparação de velocidades
};

/**
 * @brief Função utilitária para gerar spline cúbica natural
 * 
 * Implementa o algoritmo de spline cúbica natural conforme descrito
 * em "Numerical Analysis" de Burden & Faires.
 * 
 * @param x Pontos de controle (ordenados)
 * @param y Valores nos pontos de controle
 * @return Coeficientes da spline para cada segmento
 * 
 * @pre x.size() == y.size() >= 2
 * @pre Pontos x devem estar em ordem crescente
 * 
 * @note Cada segmento i é representado por 4 coeficientes [a, b, c, d]
 *       para o polinômio S_i(t) = a + b*t + c*t² + d*t³
 *       onde t = x - x[i]
 */
std::vector<std::vector<double>> gerarSplineCubica(
    const std::vector<double>& x,
    const std::vector<double>& y
);

} // namespace AjustesBalisticos

#endif // AJUSTES_BALISTICOS_FATOR_DE_AJUSTE_H