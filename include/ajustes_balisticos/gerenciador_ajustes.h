/**
 * @file gerenciador_ajustes.h
 * @brief Classe principal para gerenciar fatores de ajuste balístico
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 * 
 * Esta classe atua como interface principal da biblioteca, coordenando
 * o cálculo, armazenamento e aplicação dos fatores de ajuste.
 */

#ifndef AJUSTES_BALISTICOS_GERENCIADOR_AJUSTES_H
#define AJUSTES_BALISTICOS_GERENCIADOR_AJUSTES_H

#include "tipos_dados.h"
#include "calculador_fator.h"
#include "fator_de_ajuste.h"
#include <memory>
#include <map>
#include <functional>

namespace AjustesBalisticos {

/**
 * @brief Classe principal para gerenciar fatores de ajuste balístico
 * 
 * Esta classe fornece uma interface completa para calcular e gerenciar
 * fatores de ajuste balístico baseados no padrão STANAG 4144.
 * 
 * A biblioteca agora inicializa automaticamente com dados mock baseados
 * em tabelas de tiro reais do 105mm M101 Howitzer e 155mm, incluindo
 * múltiplas cargas de propelente. Não é necessário carregar dados externos.
 * 
 * Funcionalidades principais:
 * - ✅ Inicialização automática com dados mock de tabelas reais
 * - ✅ Cálculo de fatores de forma e lift a partir de dados de tiro
 * - ✅ Interpolação avançada (spline cúbica, Lagrange, Newton)
 * - ✅ Suporte a múltiplos tipos de projétil simultaneamente
 * - ✅ Cache inteligente para otimização de performance
 * - ✅ Callbacks de progresso para operações longas
 * - ✅ Sistema robusto de tratamento de erros
 * - ✅ Estatísticas detalhadas de uso
 * 
 * Exemplo de uso básico:
 * @code
 * GerenciadorAjustes gerenciador;  // Já vem com dados 105mm e 155mm
 * 
 * // Verificar dados disponíveis
 * auto tipos = gerenciador.obterTiposProjetilDisponiveis();  // [105, 155]
 * auto velocidades = gerenciador.obterVelocidadesDisponiveis(105);
 * 
 * // Calcular trajetória
 * auto resultado = gerenciador.calcularTrajetoria(75, 350, 105);
 * @endcode
 */
class GerenciadorAjustes {
public:
    /**
     * @brief Construtor padrão
     */
    GerenciadorAjustes();
    
    /**
     * @brief Destrutor
     */
    ~GerenciadorAjustes();
    
    /**
     * @brief Configuração e Dados de Tiro
     * @{
     */
    
    /**
     * @brief Configura dados de tiro reais para um tipo de projétil
     * 
     * Esta função processa dados de tiros reais e calcula os fatores
     * de ajuste correspondentes, armazenando-os para uso posterior.
     * 
     * @param tipoProjetil Identificador do tipo de projétil
     * @param velocidadeInicial Velocidade inicial em m/s
     * @param dadosTiro Dados de tiros reais (mínimo 4 pontos)
     * @return StatusCode::SUCESSO se processado com sucesso
     * 
     * @pre dadosTiro.size() >= 4
     * @pre Todos os dados devem ser válidos
     * @pre velocidadeInicial entre 100 e 2000 m/s
     * 
     * @post Fatores ficam disponíveis para cálculos de trajetória
     * 
     * @note Esta operação pode demorar alguns segundos
     * @note Sobrescreve fatores existentes para a mesma combinação
     */
    StatusCode configurarDadosTiro(int tipoProjetil, 
                                  double velocidadeInicial,
                                  const std::vector<DadoTiro>& dadosTiro);
    
    /**
     * @brief Adiciona fatores pré-calculados
     * 
     * @param tipoProjetil Identificador do tipo de projétil
     * @param fatores Fatores já calculados
     * @return StatusCode::SUCESSO se adicionado com sucesso
     */
    StatusCode adicionarFatores(int tipoProjetil, const FatoresCalculados& fatores);
    
    /**
     * @brief Remove fatores para um tipo de projétil e velocidade
     * 
     * @param tipoProjetil Identificador do tipo de projétil
     * @param velocidadeInicial Velocidade específica (opcional)
     * @return StatusCode::SUCESSO se removido com sucesso
     * 
     * @note Se velocidadeInicial < 0, remove todos os fatores do projétil
     */
    StatusCode removerFatores(int tipoProjetil, double velocidadeInicial = -1);
    
    /**
     * @brief Inicializa com dados de tabela de tiro mock baseados em dados reais
     * 
     * Esta função carrega dados simulados que replicam características de 
     * tabelas de tiro reais, incluindo dados típicos de obuseiros 105mm e 155mm.
     * 
     * @param incluir105mm Se true, inclui dados do obus 105mm M101
     * @param incluir155mm Se true, inclui dados do obus 155mm
     * @return StatusCode::SUCESSO se inicializado com sucesso
     * 
     * @note O gerenciador já inicializa automaticamente com dados mock
     * @note Esta função é útil para reinicializar ou carregar dados adicionais
     * @note Sobrescreve dados existentes para os tipos especificados
     */
    StatusCode inicializarComDadosMock(bool incluir105mm = true, bool incluir155mm = false);
    
    /** @} */
    
    /**
     * @brief Cálculos de Trajetória
     * @{
     */
    
    /**
     * @brief Calcula trajetória balística com fatores de ajuste
     * 
     * Esta é a função principal para cálculo de trajetórias ajustadas.
     * Aplica automaticamente os fatores apropriados baseados no tipo
     * de projétil e velocidade.
     * 
     * @param elevacao Elevação do tiro em mils (0-1600)
     * @param velocidadeInicial Velocidade inicial em m/s
     * @param tipoProjetil Identificador do tipo de projétil
     * @return Resultado da trajetória calculada
     * 
     * @pre Devem existir fatores para o tipo de projétil
     * @pre Parâmetros devem estar dentro de limites válidos
     * 
     * @post Retorna trajetória ajustada se fatores disponíveis
     * @post Retorna erro se não há fatores ou parâmetros inválidos
     * 
     * @note Se não há fatores exatos para a velocidade, interpola automaticamente
     * @note Retorna erro se velocidade está fora do intervalo disponível
     */
    ResultadoTrajetoria calcularTrajetoria(double elevacao,
                                         double velocidadeInicial,
                                         int tipoProjetil) const;
    
    /**
     * @brief Calcula apenas os fatores para condições específicas
     * 
     * @param elevacao Elevação em mils
     * @param velocidadeInicial Velocidade em m/s
     * @param tipoProjetil Tipo de projétil
     * @return Par com fatores [forma, lift]
     * 
     * @throws std::runtime_error Se não há fatores disponíveis
     */
    std::pair<double, double> calcularFatoresEspecificos(double elevacao,
                                                        double velocidadeInicial,
                                                        int tipoProjetil) const;
    
    /** @} */
    
    /**
     * @brief Consultas e Verificações
     * @{
     */
    
    /**
     * @brief Verifica se há fatores disponíveis para um projétil
     * 
     * @param tipoProjetil Tipo de projétil a verificar
     * @param velocidadeInicial Velocidade específica (opcional)
     * @return true se há fatores disponíveis
     * 
     * @note Se velocidadeInicial < 0, verifica se há qualquer fator para o projétil
     * @note Caso contrário, verifica se há fatores para a velocidade específica
     */
    bool temFatoresDisponiveis(int tipoProjetil, double velocidadeInicial = -1) const;
    
    /**
     * @brief Obtém lista de tipos de projétil com fatores disponíveis
     * 
     * @return Vetor com identificadores dos tipos de projétil
     */
    std::vector<int> obterTiposProjetilDisponiveis() const;
    
    /**
     * @brief Obtém lista de velocidades disponíveis para um tipo de projétil
     * 
     * @param tipoProjetil Tipo de projétil
     * @return Vetor com velocidades que têm fatores calculados
     * @throws std::invalid_argument Se tipo de projétil não existe
     */
    std::vector<double> obterVelocidadesDisponiveis(int tipoProjetil) const;
    
    /**
     * @brief Obtém intervalo de velocidades válido para um projétil
     * 
     * @param tipoProjetil Tipo de projétil
     * @return Par com velocidade mínima e máxima
     * @throws std::invalid_argument Se tipo de projétil não existe
     */
    std::pair<double, double> obterIntervaloVelocidades(int tipoProjetil) const;
    
    /** @} */
    
    /**
     * @brief Configuração e Parâmetros
     * @{
     */
    
    /**
     * @brief Define parâmetros de cálculo globais
     * 
     * @param parametros Novos parâmetros de configuração
     * @return StatusCode::SUCESSO se bem-sucedido
     */
    StatusCode definirParametros(const ParametrosCalculo& parametros);
    
    /**
     * @brief Obtém parâmetros de cálculo atuais
     * 
     * @return Parâmetros atualmente em uso
     */
    ParametrosCalculo obterParametros() const;
    
    /**
     * @brief Define método de interpolação padrão
     * 
     * @param metodo Método de interpolação a usar
     * @return StatusCode::SUCESSO se bem-sucedido
     */
    StatusCode definirMetodoInterpolacao(MetodoInterpolacao metodo);
    
    /**
     * @brief Obtém método de interpolação atual
     * 
     * @return Método de interpolação em uso
     */
    MetodoInterpolacao obterMetodoInterpolacao() const;
    
    /**
     * @brief Define callback para progresso de operações longas
     * 
     * @param callback Função a ser chamada com progresso (0.0-1.0)
     */
    void definirCallbackProgresso(std::function<void(double)> callback);
    
    /** @} */
    
    /**
     * @brief Utilitários e Estatísticas
     * @{
     */
    
    /**
     * @brief Obtém estatísticas de uso da biblioteca
     * 
     * @return Estrutura com estatísticas detalhadas
     */
    struct EstatisticasUso {
        int totalTiposProjetil;        ///< Número de tipos de projétil registrados
        int totalVelocidades;          ///< Número total de velocidades registradas
        int totalCalculos;             ///< Número de cálculos realizados
        double tempoMedioCalculo;      ///< Tempo médio de cálculo em ms
        size_t usoMemoria;             ///< Uso estimado de memória em bytes
    };
    
    /**
     * @brief Obtém estatísticas de uso
     * 
     * @return Estatísticas atuais da biblioteca
     */
    EstatisticasUso obterEstatisticas() const;
    
    /**
     * @brief Limpa todos os fatores armazenados
     * 
     * @note Esta operação não pode ser desfeita
     */
    void limparTudo();
    
    /**
     * @brief Valida integridade dos fatores armazenados
     * 
     * @return StatusCode indicando resultado da validação
     */
    StatusCode validarIntegridade() const;
    
    /** @} */

private:
    /**
     * @brief Estrutura para armazenar fatores de um tipo de projétil
     */
    struct DadosProjetil {
        std::unique_ptr<FatorDeAjuste> fatorForma;   ///< Fator de forma
        std::unique_ptr<FatorDeAjuste> fatorLift;    ///< Fator de lift
        std::map<double, FatoresCalculados> cache;   ///< Cache de fatores calculados
        
        DadosProjetil();
        ~DadosProjetil();
    };
    
    /**
     * @brief Simula trajetória balística básica
     * 
     * @param elevacao Elevação em radianos
     * @param velocidadeInicial Velocidade inicial
     * @param fatores Fatores de ajuste [forma, lift]
     * @return Resultado da simulação [alcance, deriva, tempo]
     */
    std::tuple<double, double, double> simularTrajetoriaBasica(
        double elevacao,
        double velocidadeInicial,
        const std::pair<double, double>& fatores
    ) const;
    
    /**
     * @brief Obtém ou cria dados para um tipo de projétil
     * 
     * @param tipoProjetil Tipo de projétil
     * @return Referência para dados do projétil
     */
    DadosProjetil& obterDadosProjetil(int tipoProjetil);
    
    /**
     * @brief Obtém dados de um tipo de projétil (const)
     * 
     * @param tipoProjetil Tipo de projétil
     * @return Ponteiro para dados (nullptr se não existe)
     */
    const DadosProjetil* obterDadosProjetil(int tipoProjetil) const;
    
    /**
     * @brief Atualiza estatísticas de uso
     * 
     * @param tempoCalculo Tempo gasto no último cálculo
     */
    void atualizarEstatisticas(double tempoCalculo) const;
    
    /**
     * @brief Inicializa automaticamente com dados mock no construtor
     * 
     * Este método é chamado automaticamente no construtor para carregar
     * dados simulados baseados em tabelas de tiro reais (105mm e 155mm).
     */
    void inicializarDadosMockAutomaticamente();
    
    // Membros privados
    std::map<int, std::unique_ptr<DadosProjetil>> projetis_;  ///< Dados por tipo de projétil
    std::unique_ptr<CalculadorFator> calculador_;            ///< Calculador de fatores
    ParametrosCalculo parametros_;                           ///< Parâmetros de configuração
    MetodoInterpolacao metodoInterpolacao_;                  ///< Método de interpolação padrão
    std::function<void(double)> callbackProgresso_;          ///< Callback de progresso
    
    // Estatísticas (mutable para permitir atualização em métodos const)
    mutable EstatisticasUso estatisticas_;                   ///< Estatísticas de uso
    mutable std::chrono::steady_clock::time_point ultimoCalculo_; ///< Timestamp do último cálculo
};

} // namespace AjustesBalisticos

#endif // AJUSTES_BALISTICOS_GERENCIADOR_AJUSTES_H