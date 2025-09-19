/**
 * @file test_calculador.cpp
 * @brief Testes unitários para a classe CalculadorFator
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 */

#include <gtest/gtest.h>
#include "ajustes_balisticos/calculador_fator.h"
#include "ajustes_balisticos/tipos_dados.h"
#include <vector>
#include <cmath>

using namespace AjustesBalisticos;

/**
 * @brief Classe de teste para CalculadorFator
 */
class CalculadorFatorTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Configurar dados de teste conhecidos
        dadosTesteValidos = {
            {400, 8500, 25},
            {600, 12200, 35},
            {800, 14800, 42},
            {1000, 16300, 55}
        };
        
        velocidadeTeste = 830.0;
        
        // Configurar parâmetros de teste
        parametrosTeste.precisao = 1e-6;
        parametrosTeste.passo = 1e-4;
        parametrosTeste.maxIteracoes = 50;
        parametrosTeste.twist = 18.0;
        
        calculador = std::make_unique<CalculadorFator>(parametrosTeste);
    }
    
    void TearDown() override {
        calculador.reset();
    }
    
    std::unique_ptr<CalculadorFator> calculador;
    std::vector<DadoTiro> dadosTesteValidos;
    double velocidadeTeste;
    ParametrosCalculo parametrosTeste;
};

/**
 * @brief Teste de construção e configuração básica
 */
TEST_F(CalculadorFatorTest, ConstrucaoEConfiguracaoBasica) {
    // Teste construtor padrão
    CalculadorFator calculadorPadrao;
    auto parametrosPadrao = calculadorPadrao.obterParametros();
    
    EXPECT_GT(parametrosPadrao.precisao, 0);
    EXPECT_GT(parametrosPadrao.passo, 0);
    EXPECT_GT(parametrosPadrao.maxIteracoes, 0);
    EXPECT_GT(parametrosPadrao.twist, 0);
    
    // Teste configuração de parâmetros
    ParametrosCalculo novosParametros;
    novosParametros.precisao = 1e-5;
    novosParametros.passo = 1e-3;
    novosParametros.maxIteracoes = 100;
    novosParametros.twist = 20.0;
    
    auto status = calculador->definirParametros(novosParametros);
    EXPECT_EQ(status, StatusCode::SUCESSO);
    
    auto parametrosObtidos = calculador->obterParametros();
    EXPECT_DOUBLE_EQ(parametrosObtidos.precisao, novosParametros.precisao);
    EXPECT_DOUBLE_EQ(parametrosObtidos.passo, novosParametros.passo);
    EXPECT_EQ(parametrosObtidos.maxIteracoes, novosParametros.maxIteracoes);
    EXPECT_DOUBLE_EQ(parametrosObtidos.twist, novosParametros.twist);
}

/**
 * @brief Teste de validação de dados
 */
TEST_F(CalculadorFatorTest, ValidacaoDados) {
    // Dados válidos
    auto status = calculador->validarDados(dadosTesteValidos);
    EXPECT_EQ(status, StatusCode::SUCESSO);
    
    // Dados insuficientes
    std::vector<DadoTiro> dadosInsuficientes = {
        {400, 8500, 25},
        {600, 12200, 35}
    };
    status = calculador->validarDados(dadosInsuficientes);
    EXPECT_EQ(status, StatusCode::ERRO_DADOS_INSUFICIENTES);
    
    // Dados com elevações desordenadas
    std::vector<DadoTiro> dadosDesordenados = {
        {600, 12200, 35},
        {400, 8500, 25},
        {800, 14800, 42},
        {1000, 16300, 55}
    };
    status = calculador->validarDados(dadosDesordenados);
    EXPECT_EQ(status, StatusCode::ERRO_PARAMETROS_INVALIDOS);
    
    // Dados com valores inválidos
    std::vector<DadoTiro> dadosInvalidos = {
        {400, 8500, 25},
        {600, 12200, 35},
        {800, -1000, 42},  // Alcance negativo
        {1000, 16300, 55}
    };
    status = calculador->validarDados(dadosInvalidos);
    EXPECT_EQ(status, StatusCode::ERRO_PARAMETROS_INVALIDOS);
}

/**
 * @brief Teste de cálculo de fatores com dados válidos
 */
TEST_F(CalculadorFatorTest, CalculoFatoresValidos) {
    auto resultado = calculador->calcularFatores(dadosTesteValidos, velocidadeTeste);
    
    EXPECT_TRUE(resultado.isValido());
    EXPECT_EQ(resultado.status, StatusCode::SUCESSO);
    EXPECT_DOUBLE_EQ(resultado.velocidade, velocidadeTeste);
    
    // Verificar se foram calculados fatores para todas as elevações
    EXPECT_EQ(resultado.fatoresForma.size(), dadosTesteValidos.size());
    EXPECT_EQ(resultado.fatoresLift.size(), dadosTesteValidos.size());
    
    // Verificar se os fatores estão dentro de limites razoáveis
    for (double fator : resultado.fatoresForma) {
        EXPECT_GT(fator, 0.5);  // Fatores muito baixos são suspeitos
        EXPECT_LT(fator, 2.0);  // Fatores muito altos são suspeitos
    }
    
    for (double fator : resultado.fatoresLift) {
        EXPECT_GT(fator, 0.5);
        EXPECT_LT(fator, 2.0);
    }
}

/**
 * @brief Teste de geração de polinômios interpoladores
 */
TEST_F(CalculadorFatorTest, GeracaoPolinomios) {
    // Dados de teste para polinômio
    std::vector<double> elevacoes = {0.4, 0.6, 0.8, 1.0};  // em radianos
    std::vector<double> fatores = {0.95, 1.02, 1.05, 1.08};
    
    auto polinomio = calculador->gerarPolinomioInterpolador(elevacoes, fatores);
    
    // Verificar se o polinômio interpola corretamente nos pontos conhecidos
    const double tolerancia = 1e-10;
    for (size_t i = 0; i < elevacoes.size(); ++i) {
        double valorCalculado = polinomio.avaliar(elevacoes[i]);
        EXPECT_NEAR(valorCalculado, fatores[i], tolerancia);
    }
    
    // Teste de interpolação em ponto intermediário
    double elevacaoIntermediaria = 0.7;
    double valorInterpolado = polinomio.avaliar(elevacaoIntermediaria);
    EXPECT_GT(valorInterpolado, 1.0);  // Deve estar entre os valores conhecidos
    EXPECT_LT(valorInterpolado, 1.1);
}

/**
 * @brief Teste de cálculo para elevação específica
 */
TEST_F(CalculadorFatorTest, CalculoElevacaoEspecifica) {
    DadoTiro dadoEspecifico = {600, 12200, 35};
    std::pair<double, double> fatoresIniciais = {1.0, 1.0};
    
    auto fatoresCalculados = calculador->calcularFatorElevacao(
        dadoEspecifico, velocidadeTeste, fatoresIniciais);
    
    // Verificar se os fatores são razoáveis
    EXPECT_GT(fatoresCalculados.first, 0.5);   // Fator de forma
    EXPECT_LT(fatoresCalculados.first, 2.0);
    EXPECT_GT(fatoresCalculados.second, 0.5);  // Fator de lift
    EXPECT_LT(fatoresCalculados.second, 2.0);
}

/**
 * @brief Teste de tratamento de erros
 */
TEST_F(CalculadorFatorTest, TratamentoErros) {
    // Teste com velocidade inválida
    auto resultado = calculador->calcularFatores(dadosTesteValidos, 50.0);  // Muito baixa
    EXPECT_FALSE(resultado.isValido());
    
    resultado = calculador->calcularFatores(dadosTesteValidos, 3000.0);  // Muito alta
    EXPECT_FALSE(resultado.isValido());
    
    // Teste com dados vazios
    std::vector<DadoTiro> dadosVazios;
    resultado = calculador->calcularFatores(dadosVazios, velocidadeTeste);
    EXPECT_FALSE(resultado.isValido());
}

/**
 * @brief Teste de callback de progresso
 */
TEST_F(CalculadorFatorTest, CallbackProgresso) {
    std::vector<double> progressoRecebido;
    
    calculador->definirCallbackProgresso([&progressoRecebido](double progresso) {
        progressoRecebido.push_back(progresso);
    });
    
    auto resultado = calculador->calcularFatores(dadosTesteValidos, velocidadeTeste);
    
    EXPECT_TRUE(resultado.isValido());
    EXPECT_FALSE(progressoRecebido.empty());
    
    // Verificar se o progresso vai de 0 a 1
    if (!progressoRecebido.empty()) {
        EXPECT_GE(progressoRecebido.front(), 0.0);
        EXPECT_LE(progressoRecebido.back(), 1.0);
    }
}

/**
 * @brief Teste de estatísticas de cálculo
 */
TEST_F(CalculadorFatorTest, EstatisticasCalculo) {
    auto resultado = calculador->calcularFatores(dadosTesteValidos, velocidadeTeste);
    EXPECT_TRUE(resultado.isValido());
    
    auto estatisticas = calculador->obterEstatisticas();
    
    EXPECT_GT(estatisticas.totalIteracoes, 0);
    EXPECT_GE(estatisticas.erroFinal, 0.0);
    EXPECT_GT(estatisticas.tempoCalculo, 0.0);
    EXPECT_TRUE(estatisticas.convergiu);
    EXPECT_FALSE(estatisticas.errosPorIteracao.empty());
}

/**
 * @brief Teste de parâmetros inválidos
 */
TEST_F(CalculadorFatorTest, ParametrosInvalidos) {
    ParametrosCalculo parametrosInvalidos;
    
    // Precisão muito baixa
    parametrosInvalidos.precisao = 1e-15;
    auto status = calculador->definirParametros(parametrosInvalidos);
    EXPECT_EQ(status, StatusCode::ERRO_PARAMETROS_INVALIDOS);
    
    // Passo muito alto
    parametrosInvalidos = ParametrosCalculo();  // Reset
    parametrosInvalidos.passo = 1.0;
    status = calculador->definirParametros(parametrosInvalidos);
    EXPECT_EQ(status, StatusCode::ERRO_PARAMETROS_INVALIDOS);
    
    // Iterações inválidas
    parametrosInvalidos = ParametrosCalculo();  // Reset
    parametrosInvalidos.maxIteracoes = 0;
    status = calculador->definirParametros(parametrosInvalidos);
    EXPECT_EQ(status, StatusCode::ERRO_PARAMETROS_INVALIDOS);
    
    // Twist inválido
    parametrosInvalidos = ParametrosCalculo();  // Reset
    parametrosInvalidos.twist = 0;
    status = calculador->definirParametros(parametrosInvalidos);
    EXPECT_EQ(status, StatusCode::ERRO_PARAMETROS_INVALIDOS);
}

/**
 * @brief Teste de consistência física dos dados
 */
TEST_F(CalculadorFatorTest, ConsistenciaFisica) {
    // Dados fisicamente inconsistentes (alcance diminui drasticamente com elevação)
    std::vector<DadoTiro> dadosInconsistentes = {
        {400, 16000, 25},   // Alcance muito alto para baixa elevação
        {600, 8000, 35},    // Alcance cai drasticamente
        {800, 4000, 42},    // Continua caindo
        {1000, 2000, 55}    // Muito baixo para alta elevação
    };
    
    auto status = calculador->validarDados(dadosInconsistentes);
    EXPECT_EQ(status, StatusCode::ERRO_PARAMETROS_INVALIDOS);
}