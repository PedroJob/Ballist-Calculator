/**
 * @file exemplo_basico.cpp
 * @brief Exemplo básico de uso da Biblioteca de Fatores de Ajuste Balístico
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 * 
 * Este exemplo demonstra como usar a biblioteca para:
 * 1. Configurar dados de tiro reais
 * 2. Calcular fatores de ajuste
 * 3. Aplicar fatores em cálculos de trajetória
 * 4. Usar interpolação para velocidades intermediárias
 */

#include "ajustes_balisticos/ajustes_balisticos.h"
#include <iostream>
#include <iomanip>
#include <vector>

using namespace AjustesBalisticos;

/**
 * @brief Função para exibir progresso dos cálculos
 * @param progresso Progresso atual (0.0 a 1.0)
 */
void exibirProgresso(double progresso) {
    int barWidth = 50;
    std::cout << "[";
    int pos = static_cast<int>(barWidth * progresso);
    for (int i = 0; i < barWidth; ++i) {
        if (i < pos) std::cout << "=";
        else if (i == pos) std::cout << ">";
        else std::cout << " ";
    }
    std::cout << "] " << int(progresso * 100.0) << " %\r";
    std::cout.flush();
}

/**
 * @brief Demonstra o uso básico da biblioteca
 */
void exemploBasico() {
    std::cout << "=== Exemplo Básico de Uso ===" << std::endl;
    
    // 1. Criar dados de tiro reais (exemplo com projétil de 155mm)
    std::vector<DadoTiro> dadosTiroReais = {
        {400, 8500, 25},    // elevação 400 mils, alcance 8500m, deriva 25 mils
        {600, 12200, 35},   // elevação 600 mils, alcance 12200m, deriva 35 mils
        {800, 14800, 42},   // elevação 800 mils, alcance 14800m, deriva 42 mils
        {1000, 16300, 55}   // elevação 1000 mils, alcance 16300m, deriva 55 mils
    };
    
    // 2. Configurar parâmetros de cálculo
    ParametrosCalculo parametros;
    parametros.precisao = 1e-6;        // Precisão de convergência
    parametros.passo = 1e-4;           // Passo para derivadas numéricas
    parametros.maxIteracoes = 50;      // Máximo de iterações
    parametros.twist = 18.0;           // Taxa de rotação do cano
    
    // 3. Criar gerenciador de ajustes
    GerenciadorAjustes gerenciador;
    gerenciador.definirParametros(parametros);
    
    // 4. Configurar callback de progresso
    gerenciador.definirCallbackProgresso(exibirProgresso);
    
    // 5. Configurar dados de tiro para tipo de projétil 1 (155mm HE)
    int tipoProjetil = 1;
    double velocidadeInicial = 830.0;  // m/s
    
    std::cout << "Configurando dados de tiro para projétil tipo " << tipoProjetil << "..." << std::endl;
    
    auto status = gerenciador.configurarDadosTiro(tipoProjetil, velocidadeInicial, dadosTiroReais);
    
    std::cout << std::endl; // Nova linha após barra de progresso
    
    if (status == StatusCode::SUCESSO) {
        std::cout << "✓ Fatores de ajuste calculados com sucesso!" << std::endl;
    } else {
        std::cout << "✗ Erro ao calcular fatores de ajuste!" << std::endl;
        return;
    }
    
    // 6. Verificar estatísticas
    auto estatisticas = gerenciador.obterEstatisticas();
    std::cout << "\nEstatísticas:" << std::endl;
    std::cout << "  - Tipos de projétil: " << estatisticas.totalTiposProjetil << std::endl;
    std::cout << "  - Total de velocidades: " << estatisticas.totalVelocidades << std::endl;
    std::cout << "  - Uso de memória: " << estatisticas.usoMemoria << " bytes" << std::endl;
    
    // 7. Calcular trajetória com fatores de ajuste
    std::cout << "\n=== Cálculos de Trajetória ===" << std::endl;
    
    // Teste para diferentes elevações
    std::vector<double> elevacoesTest = {450, 600, 750, 900};
    
    std::cout << std::setw(10) << "Elevação" 
              << std::setw(12) << "Alcance" 
              << std::setw(10) << "Deriva" 
              << std::setw(12) << "Tempo Voo" 
              << std::setw(8) << "Status" << std::endl;
    std::cout << std::string(52, '-') << std::endl;
    
    for (double elevacao : elevacoesTest) {
        auto resultado = gerenciador.calcularTrajetoria(elevacao, velocidadeInicial, tipoProjetil);
        
        std::cout << std::setw(10) << std::fixed << std::setprecision(0) << elevacao
                  << std::setw(12) << std::setprecision(0) << resultado.alcance
                  << std::setw(10) << std::setprecision(1) << resultado.deriva
                  << std::setw(12) << std::setprecision(2) << resultado.tempoVoo
                  << std::setw(8) << (resultado.isValido() ? "✓" : "✗") << std::endl;
    }
}

/**
 * @brief Demonstra interpolação entre diferentes velocidades
 */
void exemploInterpolacao() {
    std::cout << "\n=== Exemplo de Interpolação ===" << std::endl;
    
    GerenciadorAjustes gerenciador;
    
    // Dados para velocidade 800 m/s
    std::vector<DadoTiro> dados800 = {
        {400, 7800, 22},
        {600, 11200, 32},
        {800, 13500, 38},
        {1000, 14800, 48}
    };
    
    // Dados para velocidade 900 m/s
    std::vector<DadoTiro> dados900 = {
        {400, 9200, 28},
        {600, 13200, 38},
        {800, 16100, 46},
        {1000, 17800, 58}
    };
    
    int tipoProjetil = 2;
    
    // Configurar fatores para duas velocidades diferentes
    std::cout << "Configurando fatores para velocidade 800 m/s..." << std::endl;
    gerenciador.configurarDadosTiro(tipoProjetil, 800.0, dados800);
    
    std::cout << "Configurando fatores para velocidade 900 m/s..." << std::endl;
    gerenciador.configurarDadosTiro(tipoProjetil, 900.0, dados900);
    
    // Obter velocidades disponíveis
    auto velocidades = gerenciador.obterVelocidadesDisponiveis(tipoProjetil);
    std::cout << "\nVelocidades disponíveis: ";
    for (auto vel : velocidades) {
        std::cout << vel << " ";
    }
    std::cout << "m/s" << std::endl;
    
    // Testar interpolação para velocidades intermediárias
    std::cout << "\n=== Teste de Interpolação ===" << std::endl;
    std::cout << std::setw(12) << "Velocidade" 
              << std::setw(12) << "Alcance" 
              << std::setw(10) << "Deriva" 
              << std::setw(8) << "Status" << std::endl;
    std::cout << std::string(42, '-') << std::endl;
    
    std::vector<double> velocidadesTest = {800, 820, 850, 880, 900};
    double elevacaoTest = 600; // mils
    
    for (double vel : velocidadesTest) {
        auto resultado = gerenciador.calcularTrajetoria(elevacaoTest, vel, tipoProjetil);
        
        std::cout << std::setw(12) << std::fixed << std::setprecision(0) << vel
                  << std::setw(12) << std::setprecision(0) << resultado.alcance
                  << std::setw(10) << std::setprecision(1) << resultado.deriva
                  << std::setw(8) << (resultado.isValido() ? "✓" : "✗") << std::endl;
    }
}

/**
 * @brief Demonstra cálculo direto de fatores específicos
 */
void exemploFatoresEspecificos() {
    std::cout << "\n=== Exemplo de Fatores Específicos ===" << std::endl;
    
    // Usar dados já configurados no exemplo anterior
    GerenciadorAjustes gerenciador;
    
    std::vector<DadoTiro> dados = {
        {400, 8500, 25},
        {600, 12200, 35},
        {800, 14800, 42},
        {1000, 16300, 55}
    };
    
    int tipoProjetil = 3;
    double velocidade = 830.0;
    
    gerenciador.configurarDadosTiro(tipoProjetil, velocidade, dados);
    
    // Calcular fatores para diferentes elevações
    std::cout << std::setw(10) << "Elevação" 
              << std::setw(12) << "Fator Forma" 
              << std::setw(12) << "Fator Lift" << std::endl;
    std::cout << std::string(34, '-') << std::endl;
    
    std::vector<double> elevacoes = {400, 500, 600, 700, 800, 900, 1000};
    
    for (double elev : elevacoes) {
        try {
            auto fatores = gerenciador.calcularFatoresEspecificos(elev, velocidade, tipoProjetil);
            
            std::cout << std::setw(10) << std::fixed << std::setprecision(0) << elev
                      << std::setw(12) << std::setprecision(4) << fatores.first
                      << std::setw(12) << std::setprecision(4) << fatores.second << std::endl;
                      
        } catch (const std::exception& e) {
            std::cout << std::setw(10) << std::fixed << std::setprecision(0) << elev
                      << std::setw(24) << "Erro: " << e.what() << std::endl;
        }
    }
}

/**
 * @brief Demonstra tratamento de erros e validação
 */
void exemploTratamentoErros() {
    std::cout << "\n=== Exemplo de Tratamento de Erros ===" << std::endl;
    
    GerenciadorAjustes gerenciador;
    
    // 1. Teste com dados insuficientes
    std::cout << "1. Testando com dados insuficientes..." << std::endl;
    std::vector<DadoTiro> dadosInsuficientes = {
        {400, 8500, 25},
        {600, 12200, 35}  // Apenas 2 pontos (mínimo é 4)
    };
    
    auto status = gerenciador.configurarDadosTiro(1, 830.0, dadosInsuficientes);
    std::cout << "   Status: " << (status == StatusCode::SUCESSO ? "✓" : "✗ Erro esperado") << std::endl;
    
    // 2. Teste com dados inválidos
    std::cout << "2. Testando com dados inválidos..." << std::endl;
    std::vector<DadoTiro> dadosInvalidos = {
        {400, 8500, 25},
        {600, 12200, 35},
        {800, -1000, 42},  // Alcance negativo (inválido)
        {1000, 16300, 55}
    };
    
    status = gerenciador.configurarDadosTiro(2, 830.0, dadosInvalidos);
    std::cout << "   Status: " << (status == StatusCode::SUCESSO ? "✓" : "✗ Erro esperado") << std::endl;
    
    // 3. Teste com velocidade inválida
    std::cout << "3. Testando com velocidade inválida..." << std::endl;
    std::vector<DadoTiro> dadosValidos = {
        {400, 8500, 25},
        {600, 12200, 35},
        {800, 14800, 42},
        {1000, 16300, 55}
    };
    
    status = gerenciador.configurarDadosTiro(3, 50.0, dadosValidos); // 50 m/s é muito baixo
    std::cout << "   Status: " << (status == StatusCode::SUCESSO ? "✓" : "✗ Erro esperado") << std::endl;
    
    // 4. Teste de cálculo sem fatores configurados
    std::cout << "4. Testando cálculo sem fatores..." << std::endl;
    auto resultado = gerenciador.calcularTrajetoria(600, 830, 999); // Tipo inexistente
    std::cout << "   Status: " << (resultado.isValido() ? "✓" : "✗ Erro esperado") << std::endl;
}

/**
 * @brief Função principal do exemplo
 */
int main() {
    std::cout << "Biblioteca de Fatores de Ajuste Balístico" << std::endl;
    std::cout << "Versão: " << obterVersao() << std::endl;
    std::cout << "Build: " << obterInfoBuild() << std::endl;
    std::cout << std::string(50, '=') << std::endl;
    
    try {
        // Executar exemplos
        exemploBasico();
        exemploInterpolacao();
        exemploFatoresEspecificos();
        exemploTratamentoErros();
        
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "Todos os exemplos executados com sucesso!" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Erro durante execução: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}