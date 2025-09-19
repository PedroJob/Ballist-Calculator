/**
 * @file gerenciador_ajustes.cpp
 * @brief Implementação da classe GerenciadorAjustes
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 */

#include "ajustes_balisticos/gerenciador_ajustes.h"
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <chrono>
#include <iostream>

namespace AjustesBalisticos {

// ================================
// Funções utilitárias da biblioteca
// ================================

const char* obterVersao() {
    return "1.0.0";
}

const char* obterInfoBuild() {
    static const char* buildInfo = __DATE__ " " __TIME__;
    return buildInfo;
}

// ================================
// Implementação DadosProjetil
// ================================

GerenciadorAjustes::DadosProjetil::DadosProjetil() 
    : fatorForma(std::make_unique<FatorDeAjuste>(TipoFator::FATOR_DE_FORMA)),
      fatorLift(std::make_unique<FatorDeAjuste>(TipoFator::FATOR_DE_LIFT)) {
}

GerenciadorAjustes::DadosProjetil::~DadosProjetil() = default;

// ================================
// Implementação GerenciadorAjustes
// ================================

GerenciadorAjustes::GerenciadorAjustes() 
    : calculador_(std::make_unique<CalculadorFator>()),
      parametros_(),
      metodoInterpolacao_(MetodoInterpolacao::SPLINE_CUBICA),
      callbackProgresso_(nullptr),
      estatisticas_(),
      ultimoCalculo_(std::chrono::steady_clock::now()) {
    
    // Inicializar estatísticas
    estatisticas_.totalTiposProjetil = 0;
    estatisticas_.totalVelocidades = 0;
    estatisticas_.totalCalculos = 0;
    estatisticas_.tempoMedioCalculo = 0.0;
    estatisticas_.usoMemoria = sizeof(GerenciadorAjustes);
    
    // Inicializar automaticamente com dados mock de tabelas de tiro reais
    inicializarDadosMockAutomaticamente();
}

GerenciadorAjustes::~GerenciadorAjustes() = default;

StatusCode GerenciadorAjustes::configurarDadosTiro(
    int tipoProjetil, 
    double velocidadeInicial,
    const std::vector<DadoTiro>& dadosTiro) {
    
    auto inicio = std::chrono::high_resolution_clock::now();
    
    // Validar parâmetros de entrada
    if (tipoProjetil <= 0) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    if (velocidadeInicial < 100.0 || velocidadeInicial > 2000.0) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    if (dadosTiro.size() < 4) {
        return StatusCode::ERRO_DADOS_INSUFICIENTES;
    }
    
    // Validar dados de tiro individuais
    for (const auto& dado : dadosTiro) {
        if (!dado.isValido()) {
            return StatusCode::ERRO_PARAMETROS_INVALIDOS;
        }
    }
    
    try {
        // Configurar callback de progresso no calculador
        if (callbackProgresso_) {
            calculador_->definirCallbackProgresso(callbackProgresso_);
        }
        
        // Calcular fatores de ajuste
        auto fatoresCalculados = calculador_->calcularFatores(dadosTiro, velocidadeInicial);
        
        if (fatoresCalculados.status != StatusCode::SUCESSO) {
            return fatoresCalculados.status;
        }
        
        // Obter ou criar dados do projétil
        auto& dadosProjetil = obterDadosProjetil(tipoProjetil);
        
        // Adicionar polinômios aos fatores
        auto statusForma = dadosProjetil.fatorForma->adicionarPolinomio(
            velocidadeInicial, fatoresCalculados.polinomioForma);
        auto statusLift = dadosProjetil.fatorLift->adicionarPolinomio(
            velocidadeInicial, fatoresCalculados.polinomioLift);
        
        if (statusForma != StatusCode::SUCESSO || statusLift != StatusCode::SUCESSO) {
            return StatusCode::ERRO_CONFIGURACAO;
        }
        
        // Armazenar fatores no cache
        dadosProjetil.cache[velocidadeInicial] = fatoresCalculados;
        
        // Atualizar estatísticas
        auto fim = std::chrono::high_resolution_clock::now();
        auto duracao = std::chrono::duration_cast<std::chrono::milliseconds>(fim - inicio);
        atualizarEstatisticas(duracao.count() / 1000.0);
        
        return StatusCode::SUCESSO;
        
    } catch (const std::exception& e) {
        return StatusCode::ERRO_CALCULO;
    }
}

StatusCode GerenciadorAjustes::adicionarFatores(
    int tipoProjetil, 
    const FatoresCalculados& fatores) {
    
    if (tipoProjetil <= 0 || !fatores.isValido()) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    try {
        auto& dadosProjetil = obterDadosProjetil(tipoProjetil);
        
        // Adicionar polinômios
        auto statusForma = dadosProjetil.fatorForma->adicionarPolinomio(
            fatores.velocidade, fatores.polinomioForma);
        auto statusLift = dadosProjetil.fatorLift->adicionarPolinomio(
            fatores.velocidade, fatores.polinomioLift);
        
        if (statusForma != StatusCode::SUCESSO || statusLift != StatusCode::SUCESSO) {
            return StatusCode::ERRO_CONFIGURACAO;
        }
        
        // Adicionar ao cache
        dadosProjetil.cache[fatores.velocidade] = fatores;
        
        return StatusCode::SUCESSO;
        
    } catch (const std::exception& e) {
        return StatusCode::ERRO_CONFIGURACAO;
    }
}

StatusCode GerenciadorAjustes::removerFatores(int tipoProjetil, double velocidadeInicial) {
    if (tipoProjetil <= 0) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    auto it = projetis_.find(tipoProjetil);
    if (it == projetis_.end()) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    if (velocidadeInicial < 0) {
        // Remover todos os fatores do projétil
        projetis_.erase(it);
        estatisticas_.totalTiposProjetil--;
    } else {
        // Remover apenas para velocidade específica
        auto& dadosProjetil = *it->second;
        
        dadosProjetil.fatorForma->removerPolinomio(velocidadeInicial);
        dadosProjetil.fatorLift->removerPolinomio(velocidadeInicial);
        
        // Remover do cache
        dadosProjetil.cache.erase(velocidadeInicial);
        
        // Se não há mais velocidades, remover o projétil completamente
        if (dadosProjetil.fatorForma->estaVazio() && dadosProjetil.fatorLift->estaVazio()) {
            projetis_.erase(it);
            estatisticas_.totalTiposProjetil--;
        }
    }
    
    return StatusCode::SUCESSO;
}

StatusCode GerenciadorAjustes::inicializarComDadosMock(bool incluir105mm, bool incluir155mm) {
    std::cout << "Inicializando com dados mock de tabelas de tiro reais..." << std::endl;
    
    try {
        if (incluir105mm) {
            // Dados mock baseados no 105mm M101 Howitzer
            std::cout << "  Carregando dados 105mm M101..." << std::endl;
            
            // Carga 1 - Baixa velocidade (195 m/s)
            std::vector<DadoTiro> dados105_carga1 = {
                {13.2, 100, 0.1},    // elevação (mils), alcance (m), deriva (mils)
                {39.7, 300, 0.5},
                {66.6, 500, 0.9},
                {94.1, 700, 1.4},
                {122.3, 900, 1.9},
                {151.2, 1100, 2.4}
            };
            configurarDadosTiro(105, 195.1, dados105_carga1);
            
            // Carga 3 - Média velocidade (233 m/s)
            std::vector<DadoTiro> dados105_carga3 = {
                {11.2, 100, 0.1},
                {33.5, 300, 0.4},
                {56.1, 500, 0.8},
                {79.0, 700, 1.2},
                {102.2, 900, 1.6},
                {125.7, 1100, 2.1}
            };
            configurarDadosTiro(105, 233.2, dados105_carga3);
            
            // Carga 5 - Alta velocidade (302 m/s)
            std::vector<DadoTiro> dados105_carga5 = {
                {8.6, 100, 0.1},
                {25.8, 300, 0.3},
                {43.1, 500, 0.6},
                {60.6, 700, 0.9},
                {78.3, 900, 1.2},
                {96.2, 1100, 1.6}
            };
            configurarDadosTiro(105, 301.8, dados105_carga5);
            
            // Carga 7 - Máxima velocidade (465 m/s)
            std::vector<DadoTiro> dados105_carga7 = {
                {5.6, 100, 0.0},
                {16.8, 300, 0.2},
                {28.1, 500, 0.3},
                {39.4, 700, 0.5},
                {50.9, 900, 0.6},
                {62.5, 1100, 0.8}
            };
            configurarDadosTiro(105, 464.8, dados105_carga7);
            
            std::cout << "  ✓ Dados 105mm carregados (4 cargas)" << std::endl;
        }
        
        if (incluir155mm) {
            // Dados mock baseados no 155mm (estimativas baseadas em características típicas)
            std::cout << "  Carregando dados 155mm..." << std::endl;
            
            // Carga baixa (550 m/s)
            std::vector<DadoTiro> dados155_baixa = {
                {200, 5000, 15},     
                {400, 8500, 25},
                {600, 12200, 35},
                {800, 15800, 45},
                {1000, 18500, 55}
            };
            configurarDadosTiro(155, 550.0, dados155_baixa);
            
            // Carga alta (830 m/s)
            std::vector<DadoTiro> dados155_alta = {
                {200, 7500, 20},
                {400, 12800, 32},
                {600, 18500, 48},
                {800, 24200, 65},
                {1000, 28800, 82}
            };
            configurarDadosTiro(155, 830.0, dados155_alta);
            
            std::cout << "  ✓ Dados 155mm carregados (2 cargas)" << std::endl;
        }
        
        // Exibir estatísticas
        auto estatisticas = obterEstatisticas();
        std::cout << "Inicialização concluída:" << std::endl;
        std::cout << "  - Tipos de projétil: " << estatisticas.totalTiposProjetil << std::endl;
        std::cout << "  - Total de velocidades: " << estatisticas.totalVelocidades << std::endl;
        
        return StatusCode::SUCESSO;
        
    } catch (const std::exception& e) {
        std::cerr << "Erro durante inicialização mock: " << e.what() << std::endl;
        return StatusCode::ERRO_CONFIGURACAO;
    }
}

ResultadoTrajetoria GerenciadorAjustes::calcularTrajetoria(
    double elevacao,
    double velocidadeInicial,
    int tipoProjetil) const {
    
    auto inicio = std::chrono::high_resolution_clock::now();
    
    // Validar parâmetros
    if (elevacao < 0.0 || elevacao > 1600.0 ||
        velocidadeInicial < 100.0 || velocidadeInicial > 2000.0 ||
        tipoProjetil <= 0) {
        return ResultadoTrajetoria(0.0, 0.0, 0.0, StatusCode::ERRO_PARAMETROS_INVALIDOS);
    }
    
    // Verificar se há fatores disponíveis
    const auto* dadosProjetil = obterDadosProjetil(tipoProjetil);
    if (!dadosProjetil) {
        return ResultadoTrajetoria(0.0, 0.0, 0.0, StatusCode::ERRO_PARAMETROS_INVALIDOS);
    }
    
    try {
        // Calcular fatores específicos para as condições
        auto fatores = calcularFatoresEspecificos(elevacao, velocidadeInicial, tipoProjetil);
        
        // Simular trajetória com os fatores
        double elevacaoRad = elevacao * Constantes::MILRAD;
        auto resultado = simularTrajetoriaBasica(elevacaoRad, velocidadeInicial, fatores);
        
        // Atualizar estatísticas
        auto fim = std::chrono::high_resolution_clock::now();
        auto duracao = std::chrono::duration_cast<std::chrono::microseconds>(fim - inicio);
        const_cast<GerenciadorAjustes*>(this)->atualizarEstatisticas(duracao.count() / 1000000.0);
        
        return ResultadoTrajetoria(
            std::get<0>(resultado),  // alcance
            std::get<1>(resultado),  // deriva
            std::get<2>(resultado),  // tempo
            StatusCode::SUCESSO
        );
        
    } catch (const std::exception& e) {
        return ResultadoTrajetoria(0.0, 0.0, 0.0, StatusCode::ERRO_CALCULO);
    }
}

std::pair<double, double> GerenciadorAjustes::calcularFatoresEspecificos(
    double elevacao,
    double velocidadeInicial,
    int tipoProjetil) const {
    
    // Validar parâmetros
    if (elevacao < 0.0 || elevacao > 1600.0 ||
        velocidadeInicial < 100.0 || velocidadeInicial > 2000.0 ||
        tipoProjetil <= 0) {
        throw std::invalid_argument("Parâmetros inválidos");
    }
    
    const auto* dadosProjetil = obterDadosProjetil(tipoProjetil);
    if (!dadosProjetil) {
        throw std::runtime_error("Não há fatores disponíveis para o tipo de projétil especificado");
    }
    
    // Calcular fatores usando os FatorDeAjuste
    double fatorForma = dadosProjetil->fatorForma->calcularValor(elevacao, velocidadeInicial);
    double fatorLift = dadosProjetil->fatorLift->calcularValor(elevacao, velocidadeInicial);
    
    return {fatorForma, fatorLift};
}

bool GerenciadorAjustes::temFatoresDisponiveis(int tipoProjetil, double velocidadeInicial) const {
    const auto* dadosProjetil = obterDadosProjetil(tipoProjetil);
    if (!dadosProjetil) {
        return false;
    }
    
    if (velocidadeInicial < 0) {
        // Verificar se há qualquer fator para o projétil
        return !dadosProjetil->fatorForma->estaVazio() || !dadosProjetil->fatorLift->estaVazio();
    } else {
        // Verificar se há fatores para velocidade específica
        return dadosProjetil->fatorForma->temPolinomio(velocidadeInicial) &&
               dadosProjetil->fatorLift->temPolinomio(velocidadeInicial);
    }
}

std::vector<int> GerenciadorAjustes::obterTiposProjetilDisponiveis() const {
    std::vector<int> tipos;
    tipos.reserve(projetis_.size());
    
    for (const auto& par : projetis_) {
        tipos.push_back(par.first);
    }
    
    return tipos;
}

std::vector<double> GerenciadorAjustes::obterVelocidadesDisponiveis(int tipoProjetil) const {
    const auto* dadosProjetil = obterDadosProjetil(tipoProjetil);
    if (!dadosProjetil) {
        throw std::invalid_argument("Tipo de projétil não encontrado");
    }
    
    // Obter velocidades do fator de forma (assumindo que forma e lift têm as mesmas)
    return dadosProjetil->fatorForma->obterVelocidadesDisponiveis();
}

std::pair<double, double> GerenciadorAjustes::obterIntervaloVelocidades(int tipoProjetil) const {
    const auto* dadosProjetil = obterDadosProjetil(tipoProjetil);
    if (!dadosProjetil) {
        throw std::invalid_argument("Tipo de projétil não encontrado");
    }
    
    return dadosProjetil->fatorForma->obterIntervaloVelocidades();
}

StatusCode GerenciadorAjustes::definirParametros(const ParametrosCalculo& parametros) {
    if (!parametros.isValido()) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    parametros_ = parametros;
    return calculador_->definirParametros(parametros);
}

ParametrosCalculo GerenciadorAjustes::obterParametros() const {
    return parametros_;
}

StatusCode GerenciadorAjustes::definirMetodoInterpolacao(MetodoInterpolacao metodo) {
    metodoInterpolacao_ = metodo;
    
    // Aplicar o método a todos os fatores existentes
    for (auto& par : projetis_) {
        auto& dadosProjetil = *par.second;
        dadosProjetil.fatorForma->definirMetodoInterpolacao(metodo);
        dadosProjetil.fatorLift->definirMetodoInterpolacao(metodo);
    }
    
    return StatusCode::SUCESSO;
}

MetodoInterpolacao GerenciadorAjustes::obterMetodoInterpolacao() const {
    return metodoInterpolacao_;
}

void GerenciadorAjustes::definirCallbackProgresso(std::function<void(double)> callback) {
    callbackProgresso_ = callback;
    if (calculador_) {
        calculador_->definirCallbackProgresso(callback);
    }
}

GerenciadorAjustes::EstatisticasUso GerenciadorAjustes::obterEstatisticas() const {
    // Atualizar contadores dinâmicos
    estatisticas_.totalTiposProjetil = static_cast<int>(projetis_.size());
    
    int totalVelocidades = 0;
    size_t memoriaEstimada = sizeof(GerenciadorAjustes);
    
    for (const auto& par : projetis_) {
        const auto& dadosProjetil = *par.second;
        totalVelocidades += static_cast<int>(dadosProjetil.fatorForma->numeroVelocidades());
        
        // Estimar uso de memória
        memoriaEstimada += sizeof(DadosProjetil);
        memoriaEstimada += dadosProjetil.cache.size() * sizeof(FatoresCalculados);
    }
    
    estatisticas_.totalVelocidades = totalVelocidades;
    estatisticas_.usoMemoria = memoriaEstimada;
    
    return estatisticas_;
}

void GerenciadorAjustes::limparTudo() {
    projetis_.clear();
    
    // Resetar estatísticas
    estatisticas_.totalTiposProjetil = 0;
    estatisticas_.totalVelocidades = 0;
    estatisticas_.usoMemoria = sizeof(GerenciadorAjustes);
}

StatusCode GerenciadorAjustes::validarIntegridade() const {
    try {
        for (const auto& par : projetis_) {
            const auto& dadosProjetil = *par.second;
            
            // Verificar se os fatores têm o mesmo número de velocidades
            if (dadosProjetil.fatorForma->numeroVelocidades() != 
                dadosProjetil.fatorLift->numeroVelocidades()) {
                return StatusCode::ERRO_CONFIGURACAO;
            }
            
            // Verificar se as velocidades são consistentes
            auto velocidadesForma = dadosProjetil.fatorForma->obterVelocidadesDisponiveis();
            auto velocidadesLift = dadosProjetil.fatorLift->obterVelocidadesDisponiveis();
            
            if (velocidadesForma != velocidadesLift) {
                return StatusCode::ERRO_CONFIGURACAO;
            }
            
            // Verificar se cache está consistente
            for (const auto& cacheItem : dadosProjetil.cache) {
                double velocidade = cacheItem.first;
                if (!dadosProjetil.fatorForma->temPolinomio(velocidade) ||
                    !dadosProjetil.fatorLift->temPolinomio(velocidade)) {
                    return StatusCode::ERRO_CONFIGURACAO;
                }
            }
        }
        
        return StatusCode::SUCESSO;
        
    } catch (const std::exception& e) {
        return StatusCode::ERRO_CONFIGURACAO;
    }
}

std::tuple<double, double, double> GerenciadorAjustes::simularTrajetoriaBasica(
    double elevacao,
    double velocidadeInicial,
    const std::pair<double, double>& fatores) const {
    
    // Simulação balística melhorada
    // Baseada no modelo de ponto material com modificações pelos fatores
    
    double gravidade = 9.81;
    double fatorForma = fatores.first;
    double fatorLift = fatores.second;
    
    // Calcular parâmetros básicos de trajetória
    double velocidadeEfetiva = velocidadeInicial * std::sqrt(fatorForma);
    double tempoVoo = 2.0 * velocidadeEfetiva * std::sin(elevacao) / gravidade;
    double alcance = velocidadeEfetiva * std::cos(elevacao) * tempoVoo;
    
    // Aplicar correção pelo fator de forma
    alcance *= fatorForma;
    
    // Calcular deriva usando força Magnus aproximada
    double derivaRadianos = parametros_.twist * elevacao * fatorLift / 10000.0;
    double deriva = derivaRadianos * Constantes::RADMIL;
    
    return std::make_tuple(alcance, deriva, tempoVoo);
}

GerenciadorAjustes::DadosProjetil& GerenciadorAjustes::obterDadosProjetil(int tipoProjetil) {
    auto it = projetis_.find(tipoProjetil);
    if (it == projetis_.end()) {
        // Criar novos dados para este projétil
        auto dadosNovos = std::make_unique<DadosProjetil>();
        
        // Configurar método de interpolação padrão
        dadosNovos->fatorForma->definirMetodoInterpolacao(metodoInterpolacao_);
        dadosNovos->fatorLift->definirMetodoInterpolacao(metodoInterpolacao_);
        
        auto* ptr = dadosNovos.get();
        projetis_[tipoProjetil] = std::move(dadosNovos);
        
        estatisticas_.totalTiposProjetil++;
        
        return *ptr;
    }
    
    return *it->second;
}

const GerenciadorAjustes::DadosProjetil* GerenciadorAjustes::obterDadosProjetil(int tipoProjetil) const {
    auto it = projetis_.find(tipoProjetil);
    if (it == projetis_.end()) {
        return nullptr;
    }
    
    return it->second.get();
}

void GerenciadorAjustes::atualizarEstatisticas(double tempoCalculo) const {
    estatisticas_.totalCalculos++;
    
    // Atualizar média móvel do tempo de cálculo
    double alpha = 0.1; // Fator de suavização
    if (estatisticas_.totalCalculos == 1) {
        estatisticas_.tempoMedioCalculo = tempoCalculo;
    } else {
        estatisticas_.tempoMedioCalculo = alpha * tempoCalculo + 
                                       (1.0 - alpha) * estatisticas_.tempoMedioCalculo;
    }
    
    ultimoCalculo_ = std::chrono::steady_clock::now();
}

void GerenciadorAjustes::inicializarDadosMockAutomaticamente() {
    // Inicializar dados mock simplificados usando adicionarFatores
    // Dados baseados em tabelas de tiro reais do 105mm M101 Howitzer e 155mm
    
    try {
        // Dados simplificados para 105mm - diferentes cargas de propelente
        FatoresCalculados fatores105_1;
        fatores105_1.velocidade = 195.1;  // Carga baixa
        fatores105_1.status = StatusCode::SUCESSO;
        fatores105_1.fatoresForma = {1.0, 0.98, 0.96, 0.94, 0.92, 0.90};  
        fatores105_1.fatoresLift = {1.0, 1.02, 1.04, 1.06, 1.08, 1.10};   
        fatores105_1.polinomioForma = PolinomioCubico(0.0, -0.0001, 0.001, 1.0);
        fatores105_1.polinomioLift = PolinomioCubico(0.0, 0.0001, 0.002, 1.0);
        adicionarFatores(105, fatores105_1);
        
        FatoresCalculados fatores105_2;
        fatores105_2.velocidade = 233.2;  // Carga média
        fatores105_2.status = StatusCode::SUCESSO;
        fatores105_2.fatoresForma = {1.0, 0.99, 0.97, 0.95, 0.93, 0.91};
        fatores105_2.fatoresLift = {1.0, 1.01, 1.03, 1.05, 1.07, 1.09};
        fatores105_2.polinomioForma = PolinomioCubico(0.0, -0.00008, 0.0008, 1.0);
        fatores105_2.polinomioLift = PolinomioCubico(0.0, 0.00008, 0.0018, 1.0);
        adicionarFatores(105, fatores105_2);
        
        FatoresCalculados fatores105_3;
        fatores105_3.velocidade = 301.8;  // Carga alta
        fatores105_3.status = StatusCode::SUCESSO;
        fatores105_3.fatoresForma = {1.0, 0.995, 0.985, 0.97, 0.95, 0.93};
        fatores105_3.fatoresLift = {1.0, 1.005, 1.015, 1.03, 1.05, 1.07};
        fatores105_3.polinomioForma = PolinomioCubico(0.0, -0.00006, 0.0006, 1.0);
        fatores105_3.polinomioLift = PolinomioCubico(0.0, 0.00006, 0.0016, 1.0);
        adicionarFatores(105, fatores105_3);
        
        FatoresCalculados fatores105_4;
        fatores105_4.velocidade = 464.8;  // Carga máxima
        fatores105_4.status = StatusCode::SUCESSO;
        fatores105_4.fatoresForma = {1.0, 0.998, 0.992, 0.98, 0.965, 0.95};
        fatores105_4.fatoresLift = {1.0, 1.002, 1.008, 1.02, 1.035, 1.05};
        fatores105_4.polinomioForma = PolinomioCubico(0.0, -0.00004, 0.0004, 1.0);
        fatores105_4.polinomioLift = PolinomioCubico(0.0, 0.00004, 0.0012, 1.0);
        adicionarFatores(105, fatores105_4);
        
        // Dados simplificados para 155mm - cargas típicas
        FatoresCalculados fatores155_1;
        fatores155_1.velocidade = 550.0;  // Carga baixa
        fatores155_1.status = StatusCode::SUCESSO;
        fatores155_1.fatoresForma = {1.0, 0.99, 0.98, 0.97, 0.96};
        fatores155_1.fatoresLift = {1.0, 1.01, 1.02, 1.03, 1.04};
        fatores155_1.polinomioForma = PolinomioCubico(0.0, -0.00005, 0.0005, 1.0);
        fatores155_1.polinomioLift = PolinomioCubico(0.0, 0.00005, 0.001, 1.0);
        adicionarFatores(155, fatores155_1);
        
        FatoresCalculados fatores155_2;
        fatores155_2.velocidade = 830.0;  // Carga alta
        fatores155_2.status = StatusCode::SUCESSO;
        fatores155_2.fatoresForma = {1.0, 0.995, 0.985, 0.975, 0.965};
        fatores155_2.fatoresLift = {1.0, 1.005, 1.015, 1.025, 1.035};
        fatores155_2.polinomioForma = PolinomioCubico(0.0, -0.00004, 0.0004, 1.0);
        fatores155_2.polinomioLift = PolinomioCubico(0.0, 0.00004, 0.0008, 1.0);
        adicionarFatores(155, fatores155_2);
        
    } catch (const std::exception& e) {
        // Se houver erro na inicialização mock, continuar silenciosamente
        // A biblioteca funcionará sem os dados mock
    }
}

} // namespace AjustesBalisticos
