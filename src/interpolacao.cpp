/**
 * @file interpolacao.cpp
 * @brief Implementação de funções de interpolação
 * @author Equipe de Desenvolvimento
 * @version 1.0.0
 * @date 2024
 */

#include "ajustes_balisticos/fator_de_ajuste.h"
#include <stdexcept>
#include <algorithm>
#include <cmath>

namespace AjustesBalisticos {

// Implementação da função utilitária para spline cúbica
std::vector<std::vector<double>> gerarSplineCubica(
    const std::vector<double>& x,
    const std::vector<double>& y) {
    
    size_t n = x.size();
    if (n < 2 || x.size() != y.size()) {
        throw std::invalid_argument("Dados insuficientes ou inconsistentes para spline");
    }
    
    if (n == 2) {
        // Caso especial: interpolação linear
        std::vector<std::vector<double>> coef(1, std::vector<double>(4));
        double slope = (y[1] - y[0]) / (x[1] - x[0]);
        coef[0][0] = y[0];      // a
        coef[0][1] = slope;     // b
        coef[0][2] = 0.0;       // c
        coef[0][3] = 0.0;       // d
        return coef;
    }
    
    // Algoritmo de spline cúbica natural
    std::vector<double> h(n-1), alpha(n-1), l(n), mu(n), z(n);
    
    // Calcular diferenças
    for (size_t i = 0; i < n-1; ++i) {
        h[i] = x[i+1] - x[i];
        if (std::abs(h[i]) < 1e-12) {
            throw std::invalid_argument("Pontos x duplicados na spline");
        }
    }
    
    // Calcular alpha
    for (size_t i = 1; i < n-1; ++i) {
        alpha[i] = 3.0 * (y[i+1] - y[i]) / h[i] - 3.0 * (y[i] - y[i-1]) / h[i-1];
    }
    
    // Resolver sistema tridiagonal
    l[0] = 1.0;
    mu[0] = 0.0;
    z[0] = 0.0;
    
    for (size_t i = 1; i < n-1; ++i) {
        l[i] = 2.0 * (x[i+1] - x[i-1]) - h[i-1] * mu[i-1];
        mu[i] = h[i] / l[i];
        z[i] = (alpha[i] - h[i-1] * z[i-1]) / l[i];
    }
    
    l[n-1] = 1.0;
    z[n-1] = 0.0;
    
    std::vector<double> c(n), b(n-1), d(n-1);
    c[n-1] = 0.0;
    
    for (int j = static_cast<int>(n) - 2; j >= 0; --j) {
        c[j] = z[j] - mu[j] * c[j+1];
        b[j] = (y[j+1] - y[j]) / h[j] - h[j] * (c[j+1] + 2.0 * c[j]) / 3.0;
        d[j] = (c[j+1] - c[j]) / (3.0 * h[j]);
    }
    
    // Montar coeficientes dos segmentos
    std::vector<std::vector<double>> coeficientes(n-1, std::vector<double>(4));
    for (size_t i = 0; i < n-1; ++i) {
        coeficientes[i][0] = y[i];      // a
        coeficientes[i][1] = b[i];      // b
        coeficientes[i][2] = c[i];      // c
        coeficientes[i][3] = d[i];      // d
    }
    
    return coeficientes;
}

} // namespace AjustesBalisticos
