/**
 * @file ballistics.h
 * @brief Biblioteca de Cálculo Balístico 4 Graus de Liberdade
 * @author Biblioteca Balística C++
 * @version 1.0
 * @date 2024
 * 
 * Esta biblioteca implementa o modelo de 4 graus de liberdade para cálculo
 * de trajetórias balísticas, considerando arrasto quadrático, sustentação,
 * efeito Magnus, força de Coriolis e estabilização giroscópica.
 */

#ifndef BALLISTICS_H
#define BALLISTICS_H

#include <vector>
#include <memory>
#include <string>
#include <cmath>

namespace ballistics {

/**
 * @brief Estrutura para representar coordenadas 3D
 */
struct Coordinate {
    double x; ///< Coordenada X (metros)
    double y; ///< Coordenada Y (metros) 
    double z; ///< Coordenada Z (metros)
    
    Coordinate(double x = 0.0, double y = 0.0, double z = 0.0) 
        : x(x), y(y), z(z) {}
    
    Coordinate operator+(const Coordinate& other) const {
        return Coordinate(x + other.x, y + other.y, z + other.z);
    }
    
    Coordinate operator-(const Coordinate& other) const {
        return Coordinate(x - other.x, y - other.y, z - other.z);
    }
    
    Coordinate operator*(double scalar) const {
        return Coordinate(x * scalar, y * scalar, z * scalar);
    }
    
    double magnitude() const {
        return std::sqrt(x*x + y*y + z*z);
    }
    
    Coordinate normalize() const {
        double mag = magnitude();
        return mag > 0 ? *this * (1.0/mag) : Coordinate();
    }
    
    double dot(const Coordinate& other) const {
        return x*other.x + y*other.y + z*other.z;
    }
    
    Coordinate cross(const Coordinate& other) const {
        return Coordinate(
            y*other.z - z*other.y,
            z*other.x - x*other.z,
            x*other.y - y*other.x
        );
    }
};

/**
 * @brief Estrutura para representar uma munição
 */
struct Munition {
    std::string name;           ///< Nome da munição
    double diameter;            ///< Diâmetro (metros)
    double mass;               ///< Massa (kg)
    double axialInertia;       ///< Momento de inércia axial (kg·m²)
    double transversalInertia; ///< Momento de inércia transversal (kg·m²)
    double twistOfRifling;     ///< Torção do raiamento
    bool isSpun;               ///< Se é estabilizado giroscopicamente
    
    Munition() = default;
    
    /**
     * @brief Construtor para munição
     * @param name Nome da munição
     * @param diameter Diâmetro em metros
     * @param mass Massa em kg
     * @param axialInertia Momento de inércia axial
     * @param transversalInertia Momento de inércia transversal
     * @param twistOfRifling Torção do raiamento
     * @param isSpun Se é giroscopicamente estabilizado
     */
    Munition(const std::string& name, double diameter, double mass,
             double axialInertia, double transversalInertia, 
             double twistOfRifling, bool isSpun)
        : name(name), diameter(diameter), mass(mass),
          axialInertia(axialInertia), transversalInertia(transversalInertia),
          twistOfRifling(twistOfRifling), isSpun(isSpun) {}
    
    /**
     * @brief Calcula a área da seção transversal
     * @return Área em m²
     */
    double crossSectionArea() const {
        return M_PI * diameter * diameter / 4.0;
    }
};

/**
 * @brief Estrutura para coeficientes aerodinâmicos
 */
struct AerodynamicCoefficients {
    double mach;    ///< Número de Mach
    double CD0;     ///< Coeficiente de arrasto yaw-0
    double CDalpha2;///< Coeficiente de arrasto yaw-quadrático
    double CLalpha; ///< Coeficiente de sustentação
    double CMalpha; ///< Coeficiente de momento de giro
    double Clp;     ///< Coeficiente de amortecimento do giro
    double CYPalpha;///< Coeficiente de força de Magnus
    double CMPalpha;///< Coeficiente de momento de Magnus
    
    AerodynamicCoefficients() = default;
    
    AerodynamicCoefficients(double mach, double CD0, double CDalpha2,
                           double CLalpha, double CMalpha, double Clp,
                           double CYPalpha, double CMPalpha)
        : mach(mach), CD0(CD0), CDalpha2(CDalpha2), CLalpha(CLalpha),
          CMalpha(CMalpha), Clp(Clp), CYPalpha(CYPalpha), CMPalpha(CMPalpha) {}
};

/**
 * @brief Classe para tabela de coeficientes aerodinâmicos com interpolação
 */
class AerodynamicTable {
private:
    std::vector<AerodynamicCoefficients> coefficients_;
    
public:
    /**
     * @brief Adiciona coeficientes à tabela
     * @param coeff Coeficientes aerodinâmicos
     */
    void addCoefficient(const AerodynamicCoefficients& coeff);
    
    /**
     * @brief Interpola coeficientes para um número de Mach específico
     * @param mach Número de Mach
     * @return Coeficientes interpolados
     */
    AerodynamicCoefficients interpolate(double mach) const;
    
    /**
     * @brief Carrega tabela padrão para munição 155mm
     */
    void load155mmTable();
    
    /**
     * @brief Carrega tabela padrão para munição 105mm
     */
    void load105mmTable();
};

/**
 * @brief Estrutura para condições atmosféricas
 */
struct AtmosphericConditions {
    double density;     ///< Densidade do ar (kg/m³)
    double temperature; ///< Temperatura (K)
    double pressure;    ///< Pressão (Pa)
    double soundSpeed;  ///< Velocidade do som (m/s)
    
    AtmosphericConditions() 
        : density(1.225), temperature(288.15), pressure(101325.0) {
        calculateSoundSpeed();
    }
    
    /**
     * @brief Calcula velocidade do som baseada na temperatura
     */
    void calculateSoundSpeed() {
        soundSpeed = 20.0468 * std::sqrt(temperature);
    }
    
    /**
     * @brief Calcula condições atmosféricas para uma altitude
     * @param altitude Altitude em metros
     */
    void setAltitude(double altitude);
};

/**
 * @brief Classe para modelo atmosférico ICAO
 */
class AtmosphericModel {
public:
    /**
     * @brief Calcula condições atmosféricas para altitude específica
     * @param altitude Altitude em metros
     * @return Condições atmosféricas
     */
    static AtmosphericConditions getConditions(double altitude);
    
private:
    static constexpr double SEA_LEVEL_DENSITY = 1.225;     ///< kg/m³
    static constexpr double SEA_LEVEL_TEMPERATURE = 288.15; ///< K
    static constexpr double GAMMA = 1.404;                  ///< Razão de calor específico
    static constexpr double R = 287.0;                      ///< Constante dos gases J/(kg·K)
};

/**
 * @brief Enumeração para ramo de impacto
 */
enum class ImpactBranch {
    ASCENDING,  ///< Ramo ascendente
    DESCENDING  ///< Ramo descendente
};

/**
 * @brief Estrutura para informações de lançamento direto
 */
struct DirectLaunchInfo {
    double initialHeight;        ///< Altura inicial (metros)
    double launchAngle;         ///< Ângulo de lançamento (radianos)
    double muzzleVelocity;      ///< Velocidade inicial (m/s)
    double initialDerivation;   ///< Derivação inicial (radianos)
    double latitude;            ///< Latitude (radianos)
    ImpactBranch impactBranch;  ///< Ramo de impacto desejado
    Munition munition;          ///< Informações da munição
    
    DirectLaunchInfo() = default;
    
    DirectLaunchInfo(double height, double angle, double velocity,
                    double derivation, double lat, ImpactBranch branch,
                    const Munition& mun)
        : initialHeight(height), launchAngle(angle), muzzleVelocity(velocity),
          initialDerivation(derivation), latitude(lat), impactBranch(branch),
          munition(mun) {}
};

/**
 * @brief Estrutura para informações de lançamento reverso
 */
struct ReverseLaunchInfo {
    double initialHeight;       ///< Altura inicial (metros)
    double muzzleVelocity;     ///< Velocidade inicial (m/s)
    double targetRange;        ///< Alcance desejado (metros)
    double targetDerivation;   ///< Derivação do alvo (radianos)
    double targetHeight;       ///< Altura do alvo (metros)
    double latitude;           ///< Latitude (radianos)
    ImpactBranch impactBranch; ///< Ramo de impacto desejado
    Munition munition;         ///< Informações da munição
    
    ReverseLaunchInfo() = default;
    
    ReverseLaunchInfo(double height, double velocity, double range,
                     double derivation, double targetH, double lat,
                     ImpactBranch branch, const Munition& mun)
        : initialHeight(height), muzzleVelocity(velocity), targetRange(range),
          targetDerivation(derivation), targetHeight(targetH), latitude(lat),
          impactBranch(branch), munition(mun) {}
};

/**
 * @brief Estrutura para um ponto da trajetória
 */
struct TrajectoryPoint {
    double time;              ///< Tempo (segundos)
    Coordinate position;      ///< Posição (metros)
    Coordinate velocity;      ///< Velocidade (m/s)
    Coordinate acceleration;  ///< Aceleração (m/s²)
    double angularSpeed;      ///< Velocidade angular (rad/s)
    double yawAngle;         ///< Ângulo de yaw (radianos)
    
    TrajectoryPoint() = default;
    
    TrajectoryPoint(double t, const Coordinate& pos, const Coordinate& vel,
                   const Coordinate& acc, double angSpeed, double yaw)
        : time(t), position(pos), velocity(vel), acceleration(acc),
          angularSpeed(angSpeed), yawAngle(yaw) {}
};

/**
 * @brief Estrutura para resultado de trajetória
 */
struct TrajectoryResult {
    std::vector<TrajectoryPoint> points; ///< Pontos da trajetória
    double timeOfFlight;                 ///< Tempo de voo (segundos)
    double range;                        ///< Alcance (metros)
    double maxHeight;                    ///< Altura máxima (metros)
    double impactSpeed;                  ///< Velocidade de impacto (m/s)
    double impactAngle;                  ///< Ângulo de impacto (radianos)
    double lateralDeflection;            ///< Deflexão lateral (metros)
    
    TrajectoryResult() = default;
    
    /**
     * @brief Calcula estatísticas da trajetória
     */
    void calculateStatistics();
    
    /**
     * @brief Exporta para JSON
     * @param filename Nome do arquivo
     * @return true se bem-sucedido
     */
    bool exportToJson(const std::string& filename) const;
    
    /**
     * @brief Importa de JSON
     * @param filename Nome do arquivo
     * @return true se bem-sucedido
     */
    bool importFromJson(const std::string& filename);
};

} // namespace ballistics

#endif // BALLISTICS_H