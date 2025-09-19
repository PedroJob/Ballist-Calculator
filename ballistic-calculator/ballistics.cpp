/**
 * @file ballistics.cpp
 * @brief Implementação da biblioteca de cálculo balístico 4-DoF
 * @author Biblioteca Balística C++
 * @version 1.0
 * @date 2024
 */

#include "ballistics.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace ballistics {

// ============================================================================
// AtmosphericConditions Implementation
// ============================================================================

void AtmosphericConditions::setAltitude(double altitude) {
    // Modelo atmosférico ICAO para troposfera (até ~12km)
    if (altitude <= 12000.0) {
        // Fórmulas do documento: ρ(h) = ρ0 * exp(-0.00009625h - 0.0000000010821*h²)
        double h = altitude;
        density = SEA_LEVEL_DENSITY * std::exp(-0.00009625*h - 0.0000000010821*h*h);
        
        // T(h) = T0 * exp(-0.00002255921h - 0.000000000300381*h²)
        temperature = SEA_LEVEL_TEMPERATURE * 
                     std::exp(-0.00002255921*h - 0.000000000300381*h*h);
        
        calculateSoundSpeed();
        
        // Pressão usando equação hidrostática aproximada
        pressure = 101325.0 * std::pow(temperature/SEA_LEVEL_TEMPERATURE, 5.2559);
    } else {
        // Estratosfera - valores aproximados
        density = 0.1899 * std::exp(-(altitude-12000.0)/6341.6);
        temperature = 216.65; // Temperatura constante na estratosfera baixa
        calculateSoundSpeed();
        pressure = 22632.0 * std::exp(-(altitude-12000.0)/6341.6);
    }
}

// ============================================================================
// AtmosphericModel Implementation
// ============================================================================

AtmosphericConditions AtmosphericModel::getConditions(double altitude) {
    AtmosphericConditions conditions;
    conditions.setAltitude(altitude);
    return conditions;
}

// ============================================================================
// AerodynamicTable Implementation
// ============================================================================

void AerodynamicTable::addCoefficient(const AerodynamicCoefficients& coeff) {
    coefficients_.push_back(coeff);
    // Manter ordenado por número de Mach
    std::sort(coefficients_.begin(), coefficients_.end(),
              [](const AerodynamicCoefficients& a, const AerodynamicCoefficients& b) {
                  return a.mach < b.mach;
              });
}

AerodynamicCoefficients AerodynamicTable::interpolate(double mach) const {
    if (coefficients_.empty()) {
        return AerodynamicCoefficients(mach, 0.3, 0.0, 1.5, 2.0, -0.025, -0.7, -0.5);
    }
    
    if (coefficients_.size() == 1 || mach <= coefficients_.front().mach) {
        return coefficients_.front();
    }
    
    if (mach >= coefficients_.back().mach) {
        return coefficients_.back();
    }
    
    // Interpolação linear
    auto it = std::lower_bound(coefficients_.begin(), coefficients_.end(), mach,
                              [](const AerodynamicCoefficients& coeff, double m) {
                                  return coeff.mach < m;
                              });
    
    if (it == coefficients_.begin()) {
        return *it;
    }
    
    auto prev = it - 1;
    double t = (mach - prev->mach) / (it->mach - prev->mach);
    
    AerodynamicCoefficients result;
    result.mach = mach;
    result.CD0 = prev->CD0 + t * (it->CD0 - prev->CD0);
    result.CDalpha2 = prev->CDalpha2 + t * (it->CDalpha2 - prev->CDalpha2);
    result.CLalpha = prev->CLalpha + t * (it->CLalpha - prev->CLalpha);
    result.CMalpha = prev->CMalpha + t * (it->CMalpha - prev->CMalpha);
    result.Clp = prev->Clp + t * (it->Clp - prev->Clp);
    result.CYPalpha = prev->CYPalpha + t * (it->CYPalpha - prev->CYPalpha);
    result.CMPalpha = prev->CMPalpha + t * (it->CMPalpha - prev->CMPalpha);
    
    return result;
}

void AerodynamicTable::load155mmTable() {
    coefficients_.clear();
    
    // Dados da Tabela 11 do documento (155mm HE)
    std::vector<std::vector<double>> data = {
        {0.010, 0.1414, 1.78, 1.889, 3.342, -0.02768, -0.71, -1.16},
        {0.400, 0.1416, 1.78, 1.890, 3.339, -0.02794, -0.71, -1.16},
        {0.600, 0.1428, 1.79, 1.901, 3.369, -0.02782, -0.71, -1.16},
        {0.700, 0.1436, 1.96, 1.909, 3.391, -0.02769, -0.72, -1.26},
        {0.750, 0.1449, 2.07, 1.916, 3.430, -0.02750, -0.72, -1.28},
        {0.800, 0.1485, 2.18, 1.933, 3.497, -0.02747, -0.74, -1.23},
        {0.850, 0.1496, 2.36, 1.941, 3.600, -0.02751, -0.76, -1.00},
        {0.875, 0.1596, 2.48, 1.977, 3.673, -0.02735, -0.77, -0.84},
        {0.900, 0.1754, 2.57, 2.033, 3.741, -0.02706, -0.79, -0.80},
        {0.925, 0.1950, 2.74, 2.112, 3.819, -0.02652, -0.89, -0.71},
        {0.950, 0.2280, 2.90, 2.194, 3.826, -0.02618, -1.01, -0.55},
        {0.975, 0.2733, 3.08, 2.269, 3.756, -0.02620, -0.90, -0.32},
        {1.000, 0.3237, 3.27, 2.328, 3.622, -0.02638, -0.83, -0.16},
        {1.025, 0.3573, 3.46, 2.385, 3.523, -0.02596, -0.80, -0.01},
        {1.050, 0.3795, 3.69, 2.425, 3.457, -0.02566, -0.76, 0.05},
        {1.100, 0.3835, 4.19, 2.445, 3.416, -0.02530, -0.71, 0.13},
        {1.200, 0.3812, 4.69, 2.476, 3.408, -0.02504, -0.65, 0.15},
        {1.350, 0.3626, 4.21, 2.533, 3.377, -0.02448, -0.58, 0.23},
        {1.500, 0.3462, 3.72, 2.621, 3.270, -0.02362, -0.56, 0.31},
        {1.750, 0.3215, 3.25, 2.724, 3.141, -0.02274, -0.54, 0.31},
        {2.000, 0.2972, 2.74, 2.812, 3.059, -0.02204, -0.51, 0.33},
        {2.250, 0.2764, 2.45, 2.866, 2.975, -0.02120, -0.50, 0.32}
    };
    
    for (const auto& row : data) {
        addCoefficient(AerodynamicCoefficients(
            row[0], row[1], row[2], row[3], row[4], row[5], row[6], row[7]
        ));
    }
}

void AerodynamicTable::load105mmTable() {
    coefficients_.clear();
    
    // Dados da Tabela 12 do documento (105mm HE)
    std::vector<std::vector<double>> data = {
        {0.010, 0.130, 3.900, 1.450, 3.450, -0.028, -0.800, -1.000},
        {0.400, 0.130, 3.900, 1.450, 3.549, -0.028, -0.800, -1.000},
        {0.600, 0.130, 3.900, 1.450, 3.600, -0.028, -0.800, -1.000},
        {0.700, 0.120, 3.900, 1.450, 3.700, -0.028, -0.800, -0.910},
        {0.750, 0.117, 3.900, 1.500, 3.750, -0.028, -0.800, -0.860},
        {0.800, 0.115, 3.900, 1.530, 3.850, -0.028, -0.800, -0.810},
        {0.850, 0.115, 4.000, 1.560, 3.970, -0.028, -0.840, -0.760},
        {0.875, 0.118, 4.100, 1.590, 4.100, -0.028, -0.870, -0.480},
        {0.900, 0.125, 4.200, 1.630, 4.300, -0.028, -0.890, -0.240},
        {0.925, 0.145, 4.400, 1.650, 4.600, -0.028, -1.010, 0.140},
        {0.950, 0.185, 4.600, 1.650, 4.700, -0.027, -1.130, 0.290},
        {0.975, 0.260, 4.800, 1.650, 4.400, -0.027, -1.080, 0.330},
        {1.000, 0.337, 5.000, 1.700, 4.100, -0.027, -1.030, 0.350},
        {1.025, 0.385, 5.200, 1.800, 3.980, -0.026, -0.990, 0.440},
        {1.050, 0.415, 5.300, 1.900, 3.930, -0.026, -0.940, 0.440},
        {1.100, 0.415, 5.400, 2.000, 3.850, -0.026, -0.890, 0.440},
        {1.200, 0.405, 5.400, 2.150, 3.780, -0.025, -0.800, 0.450},
        {1.350, 0.390, 5.300, 2.400, 3.670, -0.025, -0.800, 0.450},
        {1.500, 0.375, 5.200, 2.500, 3.600, -0.025, -0.800, 0.460},
        {1.750, 0.357, 5.050, 2.550, 3.525, -0.025, -0.800, 0.460},
        {2.000, 0.340, 4.900, 2.600, 3.450, -0.025, -0.800, 0.460},
        {2.250, 0.323, 4.750, 2.700, 3.325, -0.025, -0.800, 0.460},
        {2.500, 0.305, 4.600, 2.750, 3.200, -0.025, -0.800, 0.460}
    };
    
    for (const auto& row : data) {
        addCoefficient(AerodynamicCoefficients(
            row[0], row[1], row[2], row[3], row[4], row[5], row[6], row[7]
        ));
    }
}

// ============================================================================
// TrajectoryResult Implementation
// ============================================================================

void TrajectoryResult::calculateStatistics() {
    if (points.empty()) return;
    
    timeOfFlight = points.back().time;
    
    // Calcular alcance (distância horizontal)
    const auto& lastPoint = points.back();
    range = std::sqrt(lastPoint.position.x * lastPoint.position.x + 
                     lastPoint.position.z * lastPoint.position.z);
    
    // Encontrar altura máxima
    maxHeight = 0.0;
    for (const auto& point : points) {
        if (point.position.y > maxHeight) {
            maxHeight = point.position.y;
        }
    }
    
    // Velocidade de impacto
    impactSpeed = lastPoint.velocity.magnitude();
    
    // Ângulo de impacto (ângulo com a horizontal)
    impactAngle = std::atan2(-lastPoint.velocity.y, 
                            std::sqrt(lastPoint.velocity.x * lastPoint.velocity.x + 
                                    lastPoint.velocity.z * lastPoint.velocity.z));
    
    // Deflexão lateral
    lateralDeflection = std::abs(lastPoint.position.z);
}

bool TrajectoryResult::exportToJson(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) return false;
    
    file << std::fixed << std::setprecision(6);
    file << "{\n";
    file << "  \"timeOfFlight\": " << timeOfFlight << ",\n";
    file << "  \"range\": " << range << ",\n";
    file << "  \"maxHeight\": " << maxHeight << ",\n";
    file << "  \"impactSpeed\": " << impactSpeed << ",\n";
    file << "  \"impactAngle\": " << impactAngle << ",\n";
    file << "  \"lateralDeflection\": " << lateralDeflection << ",\n";
    file << "  \"points\": [\n";
    
    for (size_t i = 0; i < points.size(); ++i) {
        const auto& p = points[i];
        file << "    {\n";
        file << "      \"time\": " << p.time << ",\n";
        file << "      \"position\": [" << p.position.x << ", " << p.position.y << ", " << p.position.z << "],\n";
        file << "      \"velocity\": [" << p.velocity.x << ", " << p.velocity.y << ", " << p.velocity.z << "],\n";
        file << "      \"acceleration\": [" << p.acceleration.x << ", " << p.acceleration.y << ", " << p.acceleration.z << "],\n";
        file << "      \"angularSpeed\": " << p.angularSpeed << ",\n";
        file << "      \"yawAngle\": " << p.yawAngle << "\n";
        file << "    }";
        if (i < points.size() - 1) file << ",";
        file << "\n";
    }
    
    file << "  ]\n";
    file << "}\n";
    
    return true;
}

bool TrajectoryResult::importFromJson(const std::string& filename) {
    // Implementação básica - em produção usaria biblioteca JSON como nlohmann/json
    std::ifstream file(filename);
    if (!file.is_open()) return false;
    
    // Por simplicidade, implementação básica
    // Em produção real, usar biblioteca JSON adequada
    return false;
}

} // namespace ballistics