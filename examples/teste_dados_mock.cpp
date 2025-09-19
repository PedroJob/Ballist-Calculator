/**
 * @file teste_dados_mock.cpp
 * @brief Teste da inicialização com dados mock de tabelas de tiro
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 * 
 * Este programa demonstra como usar a funcionalidade de dados mock
 * que replica características de tabelas de tiro reais.
 */

#include "ajustes_balisticos/ajustes_balisticos.h"
#include <iostream>
#include <iomanip>

using namespace AjustesBalisticos;

void exibirProgresso(double progresso) {
    int barWidth = 40;
    std::cout << "[";
    int pos = static_cast<int>(barWidth * progresso);
    for (int i = 0; i < barWidth; ++i) {
        if (i < pos) std::cout << "=";
        else if (i == pos) std::cout << ">";
        else std::cout << " ";
    }
    std::cout << "] " << int(progresso * 100.0) << "%\r";
    std::cout.flush();
}

int main() {
    std::cout << "=============================================" << std::endl;
    std::cout << "  Teste de Dados Mock - Tabelas de Tiro" << std::endl;
    std::cout << "=============================================" << std::endl;
    
    try {
        // 1. Criar gerenciador
        GerenciadorAjustes gerenciador;
        gerenciador.definirCallbackProgresso(exibirProgresso);
        
        std::cout << "\n1. Inicializando com dados mock..." << std::endl;
        
        // 2. Inicializar com dados mock (105mm e 155mm)
        auto status = gerenciador.inicializarComDadosMock(true, true);
        
        if (status != StatusCode::SUCESSO) {
            std::cerr << "Erro ao inicializar dados mock!" << std::endl;
            return 1;
        }
        
        // 3. Verificar tipos de projétil disponíveis
        auto tipos = gerenciador.obterTiposProjetilDisponiveis();
        std::cout << "\n2. Tipos de projétil disponíveis: ";
        for (auto tipo : tipos) {
            std::cout << tipo << "mm ";
        }
        std::cout << std::endl;
        
        // 4. Testar 105mm
        std::cout << "\n3. Testando projétil 105mm:" << std::endl;
        
        auto velocidades105 = gerenciador.obterVelocidadesDisponiveis(105);
        std::cout << "   Velocidades disponíveis: ";
        for (auto vel : velocidades105) {
            std::cout << vel << " ";
        }
        std::cout << "m/s" << std::endl;
        
        // Teste de trajetórias para 105mm
        std::cout << "\n   Tabela de trajetórias (105mm):" << std::endl;
        std::cout << std::setw(12) << "Velocidade"
                  << std::setw(10) << "Elev50"
                  << std::setw(12) << "Alcance50"
                  << std::setw(10) << "Elev100"
                  << std::setw(12) << "Alcance100" << std::endl;
        std::cout << std::string(56, '-') << std::endl;
        
        for (double vel : velocidades105) {
            // Testar para elevações que devem dar alcances próximos de 500m e 1000m
            auto resultado50 = gerenciador.calcularTrajetoria(50, vel, 105);
            auto resultado100 = gerenciador.calcularTrajetoria(100, vel, 105);
            
            std::cout << std::setw(12) << std::fixed << std::setprecision(1) << vel
                      << std::setw(10) << std::setprecision(0) << 50
                      << std::setw(12) << std::setprecision(0) << resultado50.alcance
                      << std::setw(10) << std::setprecision(0) << 100
                      << std::setw(12) << std::setprecision(0) << resultado100.alcance
                      << std::endl;
        }
        
        // 5. Testar interpolação para 105mm
        std::cout << "\n4. Teste de interpolação (105mm):" << std::endl;
        if (velocidades105.size() >= 2) {
            double velMin = velocidades105.front();
            double velMax = velocidades105.back();
            double velMedio = (velMin + velMax) / 2.0;
            
            std::cout << "   Interpolando para velocidade " << velMedio << " m/s" << std::endl;
            
            auto resultado = gerenciador.calcularTrajetoria(75, velMedio, 105);
            std::cout << "   Elevação: 75 mils" << std::endl;
            std::cout << "   Alcance: " << resultado.alcance << " m" << std::endl;
            std::cout << "   Deriva: " << resultado.deriva << " mils" << std::endl;
            std::cout << "   Status: " << (resultado.isValido() ? "✓" : "✗") << std::endl;
        }
        
        // 6. Testar 155mm se disponível
        if (gerenciador.temFatoresDisponiveis(155)) {
            std::cout << "\n5. Testando projétil 155mm:" << std::endl;
            
            auto velocidades155 = gerenciador.obterVelocidadesDisponiveis(155);
            std::cout << "   Velocidades disponíveis: ";
            for (auto vel : velocidades155) {
                std::cout << vel << " ";
            }
            std::cout << "m/s" << std::endl;
            
            // Teste rápido de trajetórias para 155mm
            std::cout << "\n   Teste de alcance (155mm, elevação 600 mils):" << std::endl;
            for (double vel : velocidades155) {
                auto resultado = gerenciador.calcularTrajetoria(600, vel, 155);
                std::cout << "   V=" << vel << " m/s -> " << resultado.alcance 
                          << " m (deriva: " << resultado.deriva << " mils)" << std::endl;
            }
        }
        
        // 7. Comparação entre calibres
        std::cout << "\n6. Comparação entre calibres (elevação 50 mils):" << std::endl;
        std::cout << std::setw(10) << "Projétil"
                  << std::setw(12) << "Velocidade"
                  << std::setw(12) << "Alcance"
                  << std::setw(10) << "Deriva" << std::endl;
        std::cout << std::string(44, '-') << std::endl;
        
        // Comparar velocidades similares se possível
        auto resultado105 = gerenciador.calcularTrajetoria(50, 300, 105);
        std::cout << std::setw(10) << "105mm"
                  << std::setw(12) << std::setprecision(0) << 300
                  << std::setw(12) << std::setprecision(0) << resultado105.alcance
                  << std::setw(10) << std::setprecision(1) << resultado105.deriva
                  << std::endl;
        
        if (gerenciador.temFatoresDisponiveis(155)) {
            auto resultado155 = gerenciador.calcularTrajetoria(50, 550, 155);
            std::cout << std::setw(10) << "155mm"
                      << std::setw(12) << std::setprecision(0) << 550
                      << std::setw(12) << std::setprecision(0) << resultado155.alcance
                      << std::setw(10) << std::setprecision(1) << resultado155.deriva
                      << std::endl;
        }
        
        // 8. Estatísticas finais
        auto estatisticas = gerenciador.obterEstatisticas();
        std::cout << "\n7. Estatísticas da biblioteca:" << std::endl;
        std::cout << "   - Tipos de projétil: " << estatisticas.totalTiposProjetil << std::endl;
        std::cout << "   - Velocidades carregadas: " << estatisticas.totalVelocidades << std::endl;
        std::cout << "   - Cálculos realizados: " << estatisticas.totalCalculos << std::endl;
        std::cout << "   - Tempo médio: " << estatisticas.tempoMedioCalculo * 1000 << " ms" << std::endl;
        std::cout << "   - Uso de memória: " << estatisticas.usoMemoria << " bytes" << std::endl;
        
        std::cout << "\n=============================================" << std::endl;
        std::cout << "Teste concluído com sucesso!" << std::endl;
        std::cout << "=============================================" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Erro durante execução: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}