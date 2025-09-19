/**
 * @file debug_exemplo.cpp
 * @brief Debug para verificar onde a inicialização está falhando
 */

#include "ajustes_balisticos/ajustes_balisticos.h"
#include <iostream>

using namespace AjustesBalisticos;

int main() {
    std::cout << "=== DEBUG: Inicialização Automática ===" << std::endl;
    
    try {
        std::cout << "1. Criando gerenciador..." << std::endl;
        GerenciadorAjustes gerenciador;
        
        std::cout << "2. Verificando quantos projéteis foram carregados..." << std::endl;
        auto tipos = gerenciador.obterTiposProjetilDisponiveis();
        std::cout << "   Tipos encontrados: " << tipos.size() << std::endl;
        
        if (tipos.empty()) {
            std::cout << "   PROBLEMA: Nenhum tipo de projétil foi carregado!" << std::endl;
            std::cout << "   Vamos tentar carregar dados manualmente para debug..." << std::endl;
            
            // Tentar carregar um dado simples manualmente
            std::vector<DadoTiro> dadosSimples = {
                {10.0, 100.0, 0.1},
                {20.0, 200.0, 0.2},
                {30.0, 300.0, 0.3},
                {40.0, 400.0, 0.4}
            };
            
            std::cout << "   Tentando configurar dados de tiro..." << std::endl;
            StatusCode status = gerenciador.configurarDadosTiro(105, 200.0, dadosSimples);
            
            std::cout << "   Status do configurarDadosTiro: " << static_cast<int>(status) << std::endl;
            
            if (status == StatusCode::SUCESSO) {
                std::cout << "   ✓ Dados configurados com sucesso!" << std::endl;
                
                auto tipos_apos = gerenciador.obterTiposProjetilDisponiveis();
                std::cout << "   Tipos agora: " << tipos_apos.size() << std::endl;
                for (auto tipo : tipos_apos) {
                    std::cout << "     - " << tipo << "mm" << std::endl;
                }
            } else {
                std::cout << "   ✗ Falha na configuração de dados!" << std::endl;
            }
        } else {
            std::cout << "   Tipos de projétil carregados:" << std::endl;
            for (auto tipo : tipos) {
                std::cout << "     - " << tipo << "mm" << std::endl;
                
                auto velocidades = gerenciador.obterVelocidadesDisponiveis(tipo);
                std::cout << "       Velocidades: " << velocidades.size() << std::endl;
            }
        }
        
    } catch (const std::exception& e) {
        std::cout << "ERRO: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}