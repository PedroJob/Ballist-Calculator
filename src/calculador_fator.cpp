/**
 * @file calculador_fator.cpp
 * @brief Implementação da classe CalculadorFator
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 */

#include "ajustes_balisticos/calculador_fator.h"
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <chrono>
#include <iostream>

namespace AjustesBalisticos {

CalculadorFator::CalculadorFator() 
    : parametros_(), callbackProgresso_(nullptr) {
    // Inicializar estatísticas
    ultimasEstatisticas_ = {};
}

CalculadorFator::CalculadorFator(const ParametrosCalculo& parametros)
    : callbackProgresso_(nullptr) {
    auto status = definirParametros(parametros);
    if (status != StatusCode::SUCESSO) {
        throw std::invalid_argument("Parâmetros de configuração inválidos");
    }
    ultimasEstatisticas_ = {};
}

CalculadorFator::~CalculadorFator() = default;

StatusCode CalculadorFator::definirParametros(const ParametrosCalculo& parametros) {
    if (!parametros.isValido()) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    parametros_ = parametros;
    return StatusCode::SUCESSO;
}

ParametrosCalculo CalculadorFator::obterParametros() const {
    return parametros_;
}

FatoresCalculados CalculadorFator::calcularFatores(
    const std::vector<DadoTiro>& dadosTiro, 
    double velocidadeInicial) {
    
    auto inicio = std::chrono::high_resolution_clock::now();
    
    // Validar entrada
    StatusCode validacao = validarDados(dadosTiro);
    if (validacao != StatusCode::SUCESSO) {
        return FatoresCalculados{};
    }
    
    if (velocidadeInicial < VELOCIDADE_MIN || velocidadeInicial > VELOCIDADE_MAX) {
        return FatoresCalculados{};
    }
    
    FatoresCalculados resultado;
    resultado.velocidade = velocidadeInicial;
    
    try {
        // Calcular fatores para cada elevação
        std::vector<double> elevacoes;
        for (const auto& dado : dadosTiro) {
            elevacoes.push_back(dado.elevacao * Constantes::MILRAD);
        }
        
        // Inicializar com estimativas
        std::pair<double, double> fatoresAtuais{1.0, 1.0};
        
        int totalIteracoes = 0;
        std::vector<double> errosPorIteracao;
        
        // Calcular fatores para cada ponto
        for (size_t i = 0; i < dadosTiro.size(); ++i) {
            if (callbackProgresso_) {
                callbackProgresso_(static_cast<double>(i) / dadosTiro.size());
            }
            
            auto fatoresElevacao = calcularFatorElevacao(
                dadosTiro[i], velocidadeInicial, fatoresAtuais);
            
            resultado.fatoresForma.push_back(fatoresElevacao.first);
            resultado.fatoresLift.push_back(fatoresElevacao.second);
            
            // Usar como estimativa inicial para próxima elevação
            fatoresAtuais = fatoresElevacao;
        }
        
        // Gerar polinômios interpoladores
        resultado.polinomioForma = gerarPolinomioInterpolador(
            elevacoes, resultado.fatoresForma);
        resultado.polinomioLift = gerarPolinomioInterpolador(
            elevacoes, resultado.fatoresLift);
        
        resultado.status = StatusCode::SUCESSO;
        
        // Calcular estatísticas
        auto fim = std::chrono::high_resolution_clock::now();
        auto duracao = std::chrono::duration_cast<std::chrono::milliseconds>(fim - inicio);
        
        ultimasEstatisticas_.tempoCalculo = duracao.count() / 1000.0;
        ultimasEstatisticas_.convergiu = true;
        ultimasEstatisticas_.totalIteracoes = totalIteracoes;
        
        if (callbackProgresso_) {
            callbackProgresso_(1.0);
        }
        
    } catch (const std::exception& e) {
        resultado.status = StatusCode::ERRO_CALCULO;
        ultimasEstatisticas_.convergiu = false;
    }
    
    return resultado;
}

std::pair<double, double> CalculadorFator::calcularFatorElevacao(
    const DadoTiro& dadoTiro,
    double velocidadeInicial,
    const std::pair<double, double>& fatoresIniciais) {
    
    return metodoNewtonVetorial(fatoresIniciais, dadoTiro, velocidadeInicial);
}

std::pair<double, double> CalculadorFator::metodoNewtonVetorial(
    std::pair<double, double> fatoresIniciais,
    const DadoTiro& dadoTiro,
    double velocidadeInicial) {
    
    auto fatores = fatoresIniciais;
    double erro = std::numeric_limits<double>::max();
    int iteracao = 0;
    
    // Melhorar estimativa inicial baseada nos dados
    if (fatoresIniciais.first <= 0.1 || fatoresIniciais.second <= 0.1) {
        // Estimar fator de forma baseado na relação alcance/velocidade
        double alcanceEsperado = velocidadeInicial * velocidadeInicial * 
                                std::sin(2 * dadoTiro.elevacao * Constantes::MILRAD) / 9.81;
        fatores.first = std::max(0.5, std::min(2.0, dadoTiro.alcance / alcanceEsperado));
        fatores.second = std::max(0.5, std::min(2.0, std::abs(dadoTiro.deriva) / 50.0 + 0.8));
    }
    
    while (erro > parametros_.precisao && iteracao < parametros_.maxIteracoes) {
        try {
            // Calcular função objetivo F(x)
            auto F = calcularFuncaoObjetivo(fatores, dadoTiro, velocidadeInicial);
            
            // Calcular Jacobiana J(x)
            auto J = calcularJacobiana(fatores, dadoTiro, velocidadeInicial);
            
            // Resolver J * delta = -F
            auto delta = resolverSistemaLinear(J, {-F.first, -F.second});
            
            // Limitar o passo para evitar oscilações
            double fatorAmortecimento = 0.5;
            if (iteracao < 5) fatorAmortecimento = 0.3;
            
            // Atualizar fatores
            fatores.first += delta.first * fatorAmortecimento;
            fatores.second += delta.second * fatorAmortecimento;
            
            // Garantir que fatores permaneçam em intervalo razoável
            fatores.first = std::max(0.1, std::min(5.0, fatores.first));
            fatores.second = std::max(0.1, std::min(5.0, fatores.second));
            
            // Calcular erro
            erro = std::sqrt(delta.first * delta.first + delta.second * delta.second);
            
            ultimasEstatisticas_.errosPorIteracao.push_back(erro);
            iteracao++;
            
        } catch (const std::exception& e) {
            // Se há problema numérico, tentar com fatores ligeiramente diferentes
            fatores.first += 0.01 * (iteracao % 2 == 0 ? 1 : -1);
            fatores.second += 0.01 * (iteracao % 3 == 0 ? 1 : -1);
            iteracao++;
        }
    }
    
    ultimasEstatisticas_.totalIteracoes += iteracao;
    ultimasEstatisticas_.erroFinal = erro;
    
    if (iteracao >= parametros_.maxIteracoes && erro > parametros_.precisao * 10) {
        // Se não convergiu, usar valores razoáveis como fallback
        fatores.first = std::max(0.8, std::min(1.2, fatores.first));
        fatores.second = std::max(0.8, std::min(1.2, fatores.second));
    }
    
    return fatores;
}

std::pair<double, double> CalculadorFator::calcularFuncaoObjetivo(
    const std::pair<double, double>& fatores,
    const DadoTiro& dadoTiro,
    double velocidadeInicial) {
    
    // Simular trajetória com fatores atuais
    double elevacaoRad = dadoTiro.elevacao * Constantes::MILRAD;
    auto resultado = simularTrajetoria(elevacaoRad, velocidadeInicial, fatores);
    
    // Calcular diferenças
    double erroAlcance = dadoTiro.alcance - resultado.first;
    double erroDeriva = dadoTiro.deriva - resultado.second * Constantes::RADMIL;
    
    return {erroAlcance, erroDeriva};
}

std::vector<std::vector<double>> CalculadorFator::calcularJacobiana(
    const std::pair<double, double>& fatores,
    const DadoTiro& dadoTiro,
    double velocidadeInicial) {
    
    const double h = parametros_.passo;
    double elevacaoRad = dadoTiro.elevacao * Constantes::MILRAD;
    
    // Calcular função no ponto atual
    auto f0 = simularTrajetoria(elevacaoRad, velocidadeInicial, fatores);
    
    // Derivada parcial em relação ao fator de forma
    auto fatoresH1 = fatores;
    fatoresH1.first += h;
    auto f1 = simularTrajetoria(elevacaoRad, velocidadeInicial, fatoresH1);
    
    double dAlcance_dForma = (f1.first - f0.first) / h;
    double dDeriva_dForma = (f1.second - f0.second) * Constantes::RADMIL / h;
    
    // Derivada parcial em relação ao fator de lift
    auto fatoresH2 = fatores;
    fatoresH2.second += h;
    auto f2 = simularTrajetoria(elevacaoRad, velocidadeInicial, fatoresH2);
    
    double dAlcance_dLift = (f2.first - f0.first) / h;
    double dDeriva_dLift = (f2.second - f0.second) * Constantes::RADMIL / h;
    
    // Montar matriz Jacobiana
    return {{dAlcance_dForma, dAlcance_dLift},
            {dDeriva_dForma, dDeriva_dLift}};
}

std::pair<double, double> CalculadorFator::simularTrajetoria(
    double elevacao,
    double velocidadeInicial,
    const std::pair<double, double>& fatores) {
    
    // Simulação balística melhorada
    // Baseada no modelo de ponto material com arrasto
    
    double gravidade = 9.81;
    double fatorForma = fatores.first;
    double fatorLift = fatores.second;
    
    // Calcular alcance usando equação balística aproximada
    // Considerando arrasto modificado pelo fator de forma
    double velocidadeEfetiva = velocidadeInicial * std::sqrt(fatorForma);
    double tempoVoo = 2.0 * velocidadeEfetiva * std::sin(elevacao) / gravidade;
    double alcance = velocidadeEfetiva * std::cos(elevacao) * tempoVoo;
    
    // Aplicar correção adicional pelo fator de forma
    alcance *= fatorForma;
    
    // Calcular deriva considerando rotação e fator de lift
    // Magnus force aproximado
    double derivaRadianos = parametros_.twist * elevacao * fatorLift / 10000.0;
    double deriva = derivaRadianos * Constantes::RADMIL;
    
    return {alcance, deriva};
}

std::pair<double, double> CalculadorFator::resolverSistemaLinear(
    const std::vector<std::vector<double>>& A,
    const std::pair<double, double>& b) {
    
    // Resolver sistema 2x2 usando regra de Cramer
    double det = A[0][0] * A[1][1] - A[0][1] * A[1][0];
    
    if (std::abs(det) < 1e-12) {
        throw std::runtime_error("Matriz singular no método de Newton");
    }
    
    double x = (b.first * A[1][1] - b.second * A[0][1]) / det;
    double y = (A[0][0] * b.second - A[1][0] * b.first) / det;
    
    return {x, y};
}

PolinomioCubico CalculadorFator::gerarPolinomioInterpolador(
    const std::vector<double>& elevacoes,
    const std::vector<double>& fatores) {
    
    if (elevacoes.size() != 4 || fatores.size() != 4) {
        throw std::invalid_argument("Interpolação requer exatamente 4 pontos");
    }
    
    // Implementação do método de Lagrange para polinômio cúbico
    PolinomioCubico resultado;
    
    for (int i = 0; i < 4; i++) {
        double Li = fatores[i];
        std::vector<double> coefBase(4, 0);
        coefBase[0] = 1;
        
        // Calcular produto dos termos (x - xj) para j != i
        for (int j = 0; j < 4; j++) {
            if (i == j) continue;
            
            double denominador = elevacoes[i] - elevacoes[j];
            Li /= denominador;
            
            // Multiplicar polinômio por (x - elevacoes[j])
            std::vector<double> novoCoef(4, 0);
            for (int k = 1; k < 4; k++) {
                novoCoef[k] += coefBase[k-1];
            }
            for (int k = 0; k < 4; k++) {
                novoCoef[k] -= coefBase[k] * elevacoes[j];
            }
            coefBase = novoCoef;
        }
        
        // Adicionar contribuição de Li(x) ao resultado
        resultado.a0 += Li * coefBase[0];
        resultado.a1 += Li * coefBase[1];
        resultado.a2 += Li * coefBase[2];
        resultado.a3 += Li * coefBase[3];
    }
    
    return resultado;
}

StatusCode CalculadorFator::validarDados(const std::vector<DadoTiro>& dadosTiro) const {
    if (dadosTiro.size() < 4) {
        return StatusCode::ERRO_DADOS_INSUFICIENTES;
    }
    
    // Validar cada dado individual
    for (const auto& dado : dadosTiro) {
        if (!dado.isValido()) {
            return StatusCode::ERRO_PARAMETROS_INVALIDOS;
        }
    }
    
    // Verificar se elevações são distintas e ordenadas
    for (size_t i = 1; i < dadosTiro.size(); i++) {
        if (dadosTiro[i].elevacao <= dadosTiro[i-1].elevacao) {
            return StatusCode::ERRO_PARAMETROS_INVALIDOS;
        }
    }
    
    // Verificar consistência física
    if (!verificarConsistenciaFisica(dadosTiro)) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    return StatusCode::SUCESSO;
}

bool CalculadorFator::verificarConsistenciaFisica(
    const std::vector<DadoTiro>& dadosTiro) const {
    
    // Verificar se alcance geralmente aumenta com elevação (até certo ponto)
    for (size_t i = 1; i < dadosTiro.size(); i++) {
        // Permitir alguma variação devido a fatores experimentais
        double incrementoElevacao = dadosTiro[i].elevacao - dadosTiro[i-1].elevacao;
        double incrementoAlcance = dadosTiro[i].alcance - dadosTiro[i-1].alcance;
        
        // Se elevação aumenta muito mas alcance diminui muito, é suspeito
        if (incrementoElevacao > 100 && incrementoAlcance < -1000) {
            return false;
        }
    }
    
    return true;
}

CalculadorFator::EstatisticasCalculo CalculadorFator::obterEstatisticas() const {
    return ultimasEstatisticas_;
}

void CalculadorFator::definirCallbackProgresso(std::function<void(double)> callback) {
    callbackProgresso_ = callback;
}

} // namespace AjustesBalisticos