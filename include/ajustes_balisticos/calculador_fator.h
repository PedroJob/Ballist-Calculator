/**
 * @file calculador_fator.h
 * @brief Classe principal para cálculo de fatores de ajuste balístico
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 * 
 * Esta classe implementa os algoritmos para cálculo dos fatores de forma e lift
 * utilizando o método de Newton para funções vetoriais, conforme especificado
 * no STANAG 4144.
 */

#ifndef AJUSTES_BALISTICOS_CALCULADOR_FATOR_H
#define AJUSTES_BALISTICOS_CALCULADOR_FATOR_H

#include "tipos_dados.h"
#include <vector>
#include <memory>
#include <functional>

namespace AjustesBalisticos {

/**
 * @brief Classe responsável pelo cálculo dos fatores de ajuste balístico
 * 
 * Esta classe implementa o método de Newton para funções vetoriais para
 * determinar os fatores de forma e lift que minimizam a diferença entre
 * valores calculados e medidos de alcance e deriva.
 * 
 * @details
 * O algoritmo utiliza:
 * - Método de Newton multivariável para cálculo dos fatores
 * - Interpolação polinomial de Lagrange para geração de polinômios
 * - Validação rigorosa de dados de entrada
 * - Controle de convergência com limites configuráveis
 * 
 * @example
 * @code
 * CalculadorFator calculador;
 * std::vector<DadoTiro> dados = {
 *     {400, 8500, 25}, {600, 12200, 35}, 
 *     {800, 14800, 42}, {1000, 16300, 55}
 * };
 * 
 * auto resultado = calculador.calcularFatores(dados, 830.0);
 * if (resultado.isValido()) {
 *     std::cout << "Fatores calculados com sucesso!" << std::endl;
 * }
 * @endcode
 */
class CalculadorFator {
public:
    /**
     * @brief Construtor padrão
     * 
     * Inicializa o calculador com parâmetros padrão adequados para
     * a maioria dos casos de uso.
     */
    CalculadorFator();
    
    /**
     * @brief Construtor com parâmetros personalizados
     * @param parametros Parâmetros de configuração dos cálculos
     * @throws std::invalid_argument Se os parâmetros são inválidos
     */
    explicit CalculadorFator(const ParametrosCalculo& parametros);
    
    /**
     * @brief Destrutor
     */
    ~CalculadorFator();
    
    /**
     * @brief Define os parâmetros de cálculo
     * @param parametros Novos parâmetros de configuração
     * @return StatusCode::SUCESSO se bem-sucedido
     */
    StatusCode definirParametros(const ParametrosCalculo& parametros);
    
    /**
     * @brief Obtém os parâmetros atuais
     * @return Parâmetros de configuração atualmente em uso
     */
    ParametrosCalculo obterParametros() const;
    
    /**
     * @brief Calcula fatores de ajuste para um conjunto de dados de tiro
     * 
     * Esta é a função principal da classe. Ela processa um conjunto de
     * dados de tiro reais e calcula os fatores de forma e lift correspondentes,
     * gerando também os polinômios interpoladores.
     * 
     * @param dadosTiro Vetor com dados de tiros reais (mínimo 4 pontos)
     * @param velocidadeInicial Velocidade inicial do projétil em m/s
     * @return Estrutura com fatores calculados e status da operação
     * 
     * @pre dadosTiro.size() >= 4
     * @pre Todos os dados devem ser válidos (DadoTiro::isValido())
     * @pre velocidadeInicial deve estar entre 100 e 2000 m/s
     * 
     * @post Se bem-sucedido, retorna fatores válidos e polinômios gerados
     * 
     * @note O cálculo pode demorar alguns segundos dependendo da complexidade
     * @warning Dados inconsistentes podem resultar em falha de convergência
     */
    FatoresCalculados calcularFatores(const std::vector<DadoTiro>& dadosTiro, 
                                     double velocidadeInicial);
    
    /**
     * @brief Calcula fator para uma elevação específica
     * 
     * Calcula os fatores de forma e lift para uma elevação específica,
     * utilizando os dados de tiro fornecidos.
     * 
     * @param dadosTiro Dados de tiro para esta elevação
     * @param velocidadeInicial Velocidade inicial em m/s
     * @param fatoresIniciais Estimativa inicial dos fatores [forma, lift]
     * @return Par com fatores calculados [forma, lift]
     * 
     * @throws std::runtime_error Se o método não convergir
     */
    std::pair<double, double> calcularFatorElevacao(
        const DadoTiro& dadosTiro,
        double velocidadeInicial,
        const std::pair<double, double>& fatoresIniciais = {1.0, 1.0}
    );
    
    /**
     * @brief Gera polinômio interpolador para um conjunto de fatores
     * 
     * Utiliza o método de interpolação de Lagrange para gerar um polinômio
     * cúbico que representa os fatores em função da elevação.
     * 
     * @param elevacoes Elevações correspondentes aos fatores (em radianos)
     * @param fatores Valores dos fatores para cada elevação
     * @return Polinômio cúbico interpolador
     * 
     * @pre elevacoes.size() == fatores.size() == 4
     * @pre Elevações devem estar em ordem crescente
     * 
     * @note O polinômio é válido apenas no intervalo das elevações fornecidas
     */
    PolinomioCubico gerarPolinomioInterpolador(
        const std::vector<double>& elevacoes,
        const std::vector<double>& fatores
    );
    
    /**
     * @brief Valida um conjunto de dados de tiro
     * 
     * Verifica se os dados atendem aos requisitos mínimos para
     * cálculo dos fatores de ajuste.
     * 
     * @param dadosTiro Dados a serem validados
     * @return StatusCode indicando o resultado da validação
     * 
     * @details Verificações realizadas:
     * - Mínimo de 4 pontos de dados
     * - Dados individuais válidos (DadoTiro::isValido())
     * - Elevações distintas e em ordem crescente
     * - Consistência física dos dados (alcance vs. elevação)
     */
    StatusCode validarDados(const std::vector<DadoTiro>& dadosTiro) const;
    
    /**
     * @brief Obtém estatísticas do último cálculo realizado
     * 
     * @return Estrutura com informações sobre convergência, iterações, etc.
     */
    struct EstatisticasCalculo {
        int totalIteracoes;           ///< Total de iterações realizadas
        double erroFinal;            ///< Erro final de convergência
        double tempoCalculo;         ///< Tempo de cálculo em segundos
        bool convergiu;              ///< Se o algoritmo convergiu
        std::vector<double> errosPorIteracao;  ///< Histórico de erros
    };
    
    /**
     * @brief Obtém estatísticas do último cálculo
     * @return Estatísticas detalhadas do cálculo
     */
    EstatisticasCalculo obterEstatisticas() const;
    
    /**
     * @brief Configura função de callback para progresso
     * 
     * Permite monitorar o progresso dos cálculos para operações longas.
     * 
     * @param callback Função a ser chamada com progresso (0.0-1.0)
     * 
     * @example
     * @code
     * calculador.definirCallbackProgresso([](double progresso) {
     *     std::cout << "Progresso: " << (progresso * 100) << "%" << std::endl;
     * });
     * @endcode
     */
    void definirCallbackProgresso(std::function<void(double)> callback);

private:
    /**
     * @brief Implementação do método de Newton para funções vetoriais
     * 
     * @param fatoresIniciais Estimativa inicial [forma, lift]
     * @param dadoTiro Dados de tiro para esta iteração
     * @param velocidadeInicial Velocidade inicial
     * @return Fatores calculados [forma, lift]
     */
    std::pair<double, double> metodoNewtonVetorial(
        std::pair<double, double> fatoresIniciais,
        const DadoTiro& dadoTiro,
        double velocidadeInicial
    );
    
    /**
     * @brief Calcula a matriz Jacobiana para o método de Newton
     * 
     * @param fatores Fatores atuais [forma, lift]
     * @param dadoTiro Dados de tiro
     * @param velocidadeInicial Velocidade inicial
     * @return Matriz Jacobiana 2x2
     */
    std::vector<std::vector<double>> calcularJacobiana(
        const std::pair<double, double>& fatores,
        const DadoTiro& dadoTiro,
        double velocidadeInicial
    );
    
    /**
     * @brief Calcula o vetor função objetivo F(x)
     * 
     * @param fatores Fatores atuais [forma, lift]
     * @param dadoTiro Dados de tiro esperados
     * @param velocidadeInicial Velocidade inicial
     * @return Vetor função [erro_alcance, erro_deriva]
     */
    std::pair<double, double> calcularFuncaoObjetivo(
        const std::pair<double, double>& fatores,
        const DadoTiro& dadoTiro,
        double velocidadeInicial
    );
    
    /**
     * @brief Simula trajetória balística com fatores aplicados
     * 
     * @param elevacao Elevação em radianos
     * @param velocidadeInicial Velocidade inicial em m/s
     * @param fatores Fatores de ajuste [forma, lift]
     * @return Resultado da simulação [alcance, deriva]
     */
    std::pair<double, double> simularTrajetoria(
        double elevacao,
        double velocidadeInicial,
        const std::pair<double, double>& fatores
    );
    
    /**
     * @brief Resolve sistema linear Ax = b usando eliminação de Gauss
     * 
     * @param A Matriz do sistema (2x2)
     * @param b Vetor do lado direito
     * @return Solução do sistema
     */
    std::pair<double, double> resolverSistemaLinear(
        const std::vector<std::vector<double>>& A,
        const std::pair<double, double>& b
    );
    
    /**
     * @brief Verifica consistência física dos dados
     * 
     * @param dadosTiro Dados a serem verificados
     * @return true se os dados são fisicamente consistentes
     */
    bool verificarConsistenciaFisica(const std::vector<DadoTiro>& dadosTiro) const;

    // Membros privados
    ParametrosCalculo parametros_;                    ///< Parâmetros de configuração
    mutable EstatisticasCalculo ultimasEstatisticas_; ///< Estatísticas do último cálculo
    std::function<void(double)> callbackProgresso_;   ///< Callback de progresso
    
    // Constantes para validação
    static constexpr double VELOCIDADE_MIN = 100.0;   ///< Velocidade mínima válida (m/s)
    static constexpr double VELOCIDADE_MAX = 2000.0;  ///< Velocidade máxima válida (m/s)
    static constexpr double ELEVACAO_MIN = 0.0;       ///< Elevação mínima válida (mils)
    static constexpr double ELEVACAO_MAX = 1600.0;    ///< Elevação máxima válida (mils)
};

} // namespace AjustesBalisticos

#endif // AJUSTES_BALISTICOS_CALCULADOR_FATOR_H