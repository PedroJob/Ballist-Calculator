/**
 * @file fator_de_ajuste.cpp
 * @brief Implementação da classe FatorDeAjuste
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 */

#include "ajustes_balisticos/fator_de_ajuste.h"
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <numeric>

namespace AjustesBalisticos {

FatorDeAjuste::FatorDeAjuste(TipoFator tipo)
    : tipo_(tipo), metodoInterpolacao_(MetodoInterpolacao::SPLINE_CUBICA), cacheValido_(false) {
}

FatorDeAjuste::~FatorDeAjuste() = default;

TipoFator FatorDeAjuste::obterTipo() const {
    return tipo_;
}

void FatorDeAjuste::definirTipo(TipoFator tipo) {
    tipo_ = tipo;
}

StatusCode FatorDeAjuste::adicionarPolinomio(double velocidade, const PolinomioCubico& polinomio) {
    if (velocidade < VELOCIDADE_MIN || velocidade > VELOCIDADE_MAX) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    polinomios_[velocidade] = polinomio;
    cacheValido_ = false;
    
    return StatusCode::SUCESSO;
}

StatusCode FatorDeAjuste::removerPolinomio(double velocidade) {
    auto it = polinomios_.find(velocidade);
    if (it == polinomios_.end()) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    polinomios_.erase(it);
    cacheValido_ = false;
    
    return StatusCode::SUCESSO;
}

bool FatorDeAjuste::temPolinomio(double velocidade) const {
    return polinomios_.find(velocidade) != polinomios_.end();
}

std::vector<double> FatorDeAjuste::obterVelocidadesDisponiveis() const {
    atualizarCache();
    return cacheVelocidades_;
}

double FatorDeAjuste::calcularValor(double elevacao, double velocidade) const {
    // Validar parâmetros
    auto status = validarParametros(elevacao, velocidade);
    if (status != StatusCode::SUCESSO) {
        throw std::invalid_argument("Parâmetros de entrada inválidos");
    }
    
    if (polinomios_.empty()) {
        throw std::runtime_error("Nenhum polinômio registrado");
    }
    
    // Verificar se temos polinômio exato para esta velocidade
    auto it = polinomios_.find(velocidade);
    if (it != polinomios_.end()) {
        return avaliarPolinomio(elevacao, it->second);
    }
    
    // Verificar se velocidade está dentro do intervalo
    atualizarCache();
    if (velocidade < cacheVelocidades_.front() || velocidade > cacheVelocidades_.back()) {
        throw std::out_of_range("Velocidade fora do intervalo disponível");
    }
    
    // Interpolar entre velocidades
    if (cacheVelocidades_.size() == 1) {
        // Apenas uma velocidade disponível - usar extrapolação linear simples
        return avaliarPolinomio(elevacao, polinomios_.begin()->second);
    }
    
    if (cacheVelocidades_.size() == 2) {
        // Duas velocidades - interpolação linear
        auto velocidadesProximas = encontrarVelocidadesProximas(velocidade);
        return interpolarLinear(elevacao, velocidade, 
                               velocidadesProximas.first, velocidadesProximas.second);
    }
    
    // Múltiplas velocidades - usar método configurado
    switch (metodoInterpolacao_) {
        case MetodoInterpolacao::LAGRANGE:
        case MetodoInterpolacao::NEWTON:
            // Para estes métodos, usar spline como aproximação
        case MetodoInterpolacao::SPLINE_CUBICA:
            return interpolarSpline(elevacao, velocidade);
        default:
            throw std::runtime_error("Método de interpolação não suportado");
    }
}

double FatorDeAjuste::avaliarPolinomio(double elevacao, const PolinomioCubico& polinomio) {
    // Converter elevação de mils para radianos
    double elevacaoRad = elevacao * Constantes::MILRAD;
    return polinomio.avaliar(elevacaoRad);
}

PolinomioCubico FatorDeAjuste::obterPolinomio(double velocidade) const {
    auto it = polinomios_.find(velocidade);
    if (it == polinomios_.end()) {
        throw std::out_of_range("Velocidade não encontrada");
    }
    return it->second;
}

void FatorDeAjuste::limpar() {
    polinomios_.clear();
    cacheValido_ = false;
}

bool FatorDeAjuste::estaVazio() const {
    return polinomios_.empty();
}

size_t FatorDeAjuste::numeroVelocidades() const {
    return polinomios_.size();
}

StatusCode FatorDeAjuste::definirMetodoInterpolacao(MetodoInterpolacao metodo) {
    metodoInterpolacao_ = metodo;
    return StatusCode::SUCESSO;
}

MetodoInterpolacao FatorDeAjuste::obterMetodoInterpolacao() const {
    return metodoInterpolacao_;
}

StatusCode FatorDeAjuste::validarParametros(double elevacao, double velocidade) {
    if (elevacao < ELEVACAO_MIN || elevacao > ELEVACAO_MAX) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    if (velocidade < VELOCIDADE_MIN || velocidade > VELOCIDADE_MAX) {
        return StatusCode::ERRO_PARAMETROS_INVALIDOS;
    }
    
    return StatusCode::SUCESSO;
}

std::pair<double, double> FatorDeAjuste::obterIntervaloVelocidades() const {
    if (polinomios_.empty()) {
        throw std::runtime_error("Nenhum polinômio registrado");
    }
    
    atualizarCache();
    return {cacheVelocidades_.front(), cacheVelocidades_.back()};
}

double FatorDeAjuste::interpolarLinear(double elevacao, double velocidade,
                                       double velocidadeInf, double velocidadeSup) const {
    
    auto it1 = polinomios_.find(velocidadeInf);
    auto it2 = polinomios_.find(velocidadeSup);
    
    if (it1 == polinomios_.end() || it2 == polinomios_.end()) {
        throw std::runtime_error("Velocidades de interpolação não encontradas");
    }
    
    double valor1 = avaliarPolinomio(elevacao, it1->second);
    double valor2 = avaliarPolinomio(elevacao, it2->second);
    
    // Interpolação linear
    double t = (velocidade - velocidadeInf) / (velocidadeSup - velocidadeInf);
    return valor1 + t * (valor2 - valor1);
}

double FatorDeAjuste::interpolarSpline(double elevacao, double velocidade) const {
    // Avaliar polinômio para cada velocidade na elevação dada
    std::vector<double> valores;
    valores.reserve(cacheVelocidades_.size());
    
    for (double vel : cacheVelocidades_) {
        auto it = polinomios_.find(vel);
        if (it != polinomios_.end()) {
            valores.push_back(avaliarPolinomio(elevacao, it->second));
        }
    }
    
    // Gerar spline cúbica
    auto coeficientesSpline = gerarSplineCubica(cacheVelocidades_, valores);
    
    // Encontrar segmento apropriado
    size_t segmento = 0;
    for (size_t i = 1; i < cacheVelocidades_.size(); ++i) {
        if (velocidade <= cacheVelocidades_[i]) {
            segmento = i - 1;
            break;
        }
    }
    
    // Avaliar spline no segmento
    double t = velocidade - cacheVelocidades_[segmento];
    const auto& coef = coeficientesSpline[segmento];
    
    return coef[0] + coef[1] * t + coef[2] * t * t + coef[3] * t * t * t;
}

std::pair<double, double> FatorDeAjuste::encontrarVelocidadesProximas(double velocidade) const {
    atualizarCache();
    
    // Encontrar velocidades imediatamente inferior e superior
    auto it = std::lower_bound(cacheVelocidades_.begin(), cacheVelocidades_.end(), velocidade);
    
    if (it == cacheVelocidades_.begin()) {
        // Velocidade menor que todas disponíveis
        return {cacheVelocidades_[0], cacheVelocidades_[1]};
    }
    
    if (it == cacheVelocidades_.end()) {
        // Velocidade maior que todas disponíveis
        size_t n = cacheVelocidades_.size();
        return {cacheVelocidades_[n-2], cacheVelocidades_[n-1]};
    }
    
    // Velocidade entre duas disponíveis
    double velocidadeSup = *it;
    double velocidadeInf = *(--it);
    
    return {velocidadeInf, velocidadeSup};
}

void FatorDeAjuste::atualizarCache() const {
    if (cacheValido_) {
        return;
    }
    
    cacheVelocidades_.clear();
    cacheVelocidades_.reserve(polinomios_.size());
    
    for (const auto& par : polinomios_) {
        cacheVelocidades_.push_back(par.first);
    }
    
    std::sort(cacheVelocidades_.begin(), cacheVelocidades_.end());
    cacheValido_ = true;
}

} // namespace AjustesBalisticos