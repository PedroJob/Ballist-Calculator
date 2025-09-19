/**
 * @file exemplo_automatico.cpp
 * @brief Exemplo com inicialização automática de dados mock
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 * 
 * Este exemplo demonstra como o gerenciador agora inicializa
 * automaticamente com dados mock baseados em tabelas de tiro reais.
 */

#include "ajustes_balisticos/ajustes_balisticos.h"
#include <iostream>
#include <iomanip>

using namespace AjustesBalisticos;

int main() {
    std::cout << "=============================================" << std::endl;
    std::cout << "  Biblioteca com Inicialização Automática" << std::endl;
    std::cout << "=============================================" << std::endl;
    
    try {
        // 1. Criar gerenciador - agora inicializa automaticamente com dados mock
        std::cout << "\n1. Criando gerenciador (inicialização automática)..." << std::endl;
        GerenciadorAjustes gerenciador;
        
        // 2. Verificar que já tem dados disponíveis
        auto tipos = gerenciador.obterTiposProjetilDisponiveis();
        std::cout << "   ✓ Tipos de projétil disponíveis: ";
        for (auto tipo : tipos) {
            std::cout << tipo << "mm ";
        }
        std::cout << std::endl;
        
        // 3. Testar dados do 105mm
        if (gerenciador.temFatoresDisponiveis(105)) {
            std::cout << "\n2. Dados 105mm carregados automaticamente:" << std::endl;
            
            auto velocidades105 = gerenciador.obterVelocidadesDisponiveis(105);
            std::cout << "   Velocidades: ";
            for (auto vel : velocidades105) {
                std::cout << vel << " ";
            }
            std::cout << "m/s" << std::endl;
            
            // Testar alguns cálculos
            std::cout << "\n   Teste rápido de trajetórias:" << std::endl;
            std::cout << std::setw(12) << "Velocidade"
                      << std::setw(10) << "Elevação"
                      << std::setw(12) << "Alcance"
                      << std::setw(10) << "Deriva" << std::endl;
            std::cout << std::string(44, '-') << std::endl;
            
            for (size_t i = 0; i < std::min(size_t(3), velocidades105.size()); ++i) {
                double vel = velocidades105[i];
                auto resultado = gerenciador.calcularTrajetoria(50, vel, 105);
                
                std::cout << std::setw(12) << std::fixed << std::setprecision(1) << vel
                          << std::setw(10) << "50"
                          << std::setw(12) << std::setprecision(0) << resultado.alcance
                          << std::setw(10) << std::setprecision(2) << resultado.deriva
                          << std::endl;
            }
        }
        
        // 4. Testar dados do 155mm
        if (gerenciador.temFatoresDisponiveis(155)) {
            std::cout << "\n3. Dados 155mm carregados automaticamente:" << std::endl;
            
            auto velocidades155 = gerenciador.obterVelocidadesDisponiveis(155);
            std::cout << "   Velocidades: ";
            for (auto vel : velocidades155) {
                std::cout << vel << " ";
            }
            std::cout << "m/s" << std::endl;
            
            // Teste rápido
            auto resultado = gerenciador.calcularTrajetoria(600, 830, 155);
            std::cout << "   Exemplo: Elev=600mils, V=830m/s -> " 
                      << resultado.alcance << "m (deriva: " << resultado.deriva << "mils)" << std::endl;
        }
        
        // 5. Demonstrar interpolação automática
        std::cout << "\n4. Teste de interpolação automática (105mm):" << std::endl;
        auto resultado_interp = gerenciador.calcularTrajetoria(75, 350, 105);
        std::cout << "   Interpolando para V=350m/s, Elev=75mils" << std::endl;
        std::cout << "   Resultado: " << resultado_interp.alcance << "m (deriva: " 
                  << resultado_interp.deriva << "mils)" << std::endl;
        std::cout << "   Status: " << (resultado_interp.isValido() ? "✓ Válido" : "✗ Erro") << std::endl;
        
        // 6. Estatísticas
        auto estatisticas = gerenciador.obterEstatisticas();
        std::cout << "\n5. Estatísticas automáticas:" << std::endl;
        std::cout << "   - Projéteis carregados: " << estatisticas.totalTiposProjetil << std::endl;
        std::cout << "   - Velocidades totais: " << estatisticas.totalVelocidades << std::endl;
        std::cout << "   - Cálculos realizados: " << estatisticas.totalCalculos << std::endl;
        
        std::cout << "\n=============================================" << std::endl;
        std::cout << "✓ Biblioteca pronta para uso imediato!" << std::endl;
        std::cout << "  Agora não precisa carregar dados externos," << std::endl;
        std::cout << "  já vem com tabelas de tiro 105mm e 155mm." << std::endl;
        std::cout << "=============================================" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Erro: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}