/**
 * @file ballistics_calculator.h
 * @brief Calculadora principal para modelo 4-DoF
 * @author Biblioteca Balística C++
 * @version 1.0
 * @date 2024
 */

#ifndef BALLISTICS_CALCULATOR_H
#define BALLISTICS_CALCULATOR_H

#include "ballistics.h"
#include <functional>

namespace ballistics {

/**
 * @brief Classe principal para cálculos balísticos 4-DoF
 * 
 * Esta classe implementa o modelo de 4 graus de liberdade considerando:
 * - Arrasto quadrático variável com Mach
 * - Força de sustentação
 * - Efeito Magnus
 * - Força de Coriolis devido à rotação da Terra
 * - Estabilização giroscópica
 * - Modelo atmosférico ICAO
 */
class BallisticsCalculator {
public:
    /**
     * @brief Construtor
     */
    BallisticsCalculator();
    
    /**
     * @brief Destrutor
     */
    ~BallisticsCalculator() = default;
    
    /**
     * @brief Define a tabela de coeficientes aerodinâmicos
     * @param table Tabela de coeficientes
     */
    void setAerodynamicTable(const AerodynamicTable& table);
    
    /**
     * @brief Define condições do vento
     * @param windVelocity Velocidade do vento (m/s) em coordenadas globais
     */
    void setWindConditions(const Coordinate& windVelocity);
    
    /**
     * @brief Define se deve considerar rotação da Terra
     * @param enable true para habilitar efeito Coriolis
     */
    void setCoriolisEffect(bool enable);
    
    /**
     * @brief Calcula trajetória para lançamento direto
     * @param launchInfo Informações do lançamento
     * @param timeStep Passo de tempo para integração (segundos)
     * @return Resultado da trajetória
     */
    TrajectoryResult calculateDirectTrajectory(const DirectLaunchInfo& launchInfo,
                                              double timeStep = 0.01) const;
    
    /**
     * @brief Calcula trajetória para lançamento reverso
     * @param launchInfo Informações do lançamento reverso
     * @param timeStep Passo de tempo para integração (segundos)
     * @return Resultado da trajetória
     */
    TrajectoryResult calculateReverseTrajectory(const ReverseLaunchInfo& launchInfo,
                                               double timeStep = 0.01) const;
    
    /**
     * @brief Calcula velocidade inicial mínima para atingir um alvo
     * @param range Alcance desejado (metros)
     * @param heightDifference Diferença de altura (metros)
     * @return Velocidade inicial mínima (m/s)
     */
    static double calculateMinimumVelocity(double range, double heightDifference);

private:
    AerodynamicTable aeroTable_;    ///< Tabela de coeficientes aerodinâmicos
    Coordinate windVelocity_;       ///< Velocidade do vento
    bool coriolisEnabled_;          ///< Se efeito Coriolis está habilitado
    
    static constexpr double EARTH_ROTATION_RATE = 7.292115e-5; ///< rad/s
    static constexpr double EARTH_RADIUS = 6371000.0;          ///< metros
    static constexpr double GRAVITY = 9.80665;                 ///< m/s²
    
    /**
     * @brief Estrutura para estado do projétil
     */
    struct ProjectileState {
        double time;                ///< Tempo atual
        Coordinate position;        ///< Posição atual
        Coordinate velocity;        ///< Velocidade atual
        double angularSpeed;        ///< Velocidade angular atual
        Coordinate yawVector;       ///< Vetor de yaw
        
        ProjectileState() = default;
        
        ProjectileState(double t, const Coordinate& pos, const Coordinate& vel,
                       double angSpeed, const Coordinate& yaw)
            : time(t), position(pos), velocity(vel), 
              angularSpeed(angSpeed), yawVector(yaw) {}
    };
    
    /**
     * @brief Calcula derivadas para integração RK4
     * @param state Estado atual do projétil
     * @param munition Informações da munição
     * @param latitude Latitude do local
     * @return Derivadas [dx/dt, dv/dt, dp/dt, dyaw/dt]
     */
    struct StateDerivatives {
        Coordinate velocityDerivative;     ///< dv/dt
        Coordinate accelerationDerivative; ///< da/dt  
        double angularAcceleration;        ///< dp/dt
        Coordinate yawDerivative;          ///< dyaw/dt
    };
    
    StateDerivatives calculateDerivatives(const ProjectileState& state,
                                        const Munition& munition,
                                        double latitude) const;
    
    /**
     * @brief Calcula aceleração devido ao arrasto
     * @param velocity Velocidade relativa ao ar
     * @param munition Informações da munição
     * @param altitude Altitude atual
     * @param yawAngle Ângulo de yaw
     * @return Aceleração de arrasto
     */
    Coordinate calculateDragAcceleration(const Coordinate& velocity,
                                       const Munition& munition,
                                       double altitude,
                                       double yawAngle) const;
    
    /**
     * @brief Calcula aceleração de sustentação
     * @param velocity Velocidade relativa ao ar
     * @param munition Informações da munição
     * @param altitude Altitude atual
     * @param yawVector Vetor de yaw
     * @return Aceleração de sustentação
     */
    Coordinate calculateLiftAcceleration(const Coordinate& velocity,
                                       const Munition& munition,
                                       double altitude,
                                       const Coordinate& yawVector) const;
    
    /**
     * @brief Calcula aceleração de Magnus
     * @param velocity Velocidade relativa ao ar
     * @param munition Informações da munição
     * @param altitude Altitude atual
     * @param angularSpeed Velocidade angular
     * @param yawVector Vetor de yaw
     * @return Aceleração de Magnus
     */
    Coordinate calculateMagnusAcceleration(const Coordinate& velocity,
                                         const Munition& munition,
                                         double altitude,
                                         double angularSpeed,
                                         const Coordinate& yawVector) const;
    
    /**
     * @brief Calcula aceleração de Coriolis
     * @param velocity Velocidade do projétil
     * @param latitude Latitude do local
     * @return Aceleração de Coriolis
     */
    Coordinate calculateCoriolisAcceleration(const Coordinate& velocity,
                                           double latitude) const;
    
    /**
     * @brief Calcula aceleração gravitacional
     * @param position Posição atual
     * @param latitude Latitude do local
     * @return Aceleração gravitacional
     */
    Coordinate calculateGravitationalAcceleration(const Coordinate& position,
                                                 double latitude) const;
    
    /**
     * @brief Calcula vetor aR para modelo 4-DoF
     * @param velocity Velocidade do projétil
     * @param angularSpeed Velocidade angular
     * @param munition Informações da munição
     * @param altitude Altitude atual
     * @param latitude Latitude do local
     * @return Vetor aR
     */
    Coordinate calculateYawVector(const Coordinate& velocity,
                                double angularSpeed,
                                const Munition& munition,
                                double altitude,
                                double latitude) const;
    
    /**
     * @brief Calcula decaimento da velocidade angular
     * @param velocity Velocidade do projétil
     * @param angularSpeed Velocidade angular atual
     * @param munition Informações da munição
     * @param altitude Altitude atual
     * @return Taxa de decaimento da velocidade angular
     */
    double calculateAngularDecay(const Coordinate& velocity,
                               double angularSpeed,
                               const Munition& munition,
                               double altitude) const;
    
    /**
     * @brief Integra estado usando Runge-Kutta 4ª ordem
     * @param state Estado atual
     * @param munition Informações da munição
     * @param latitude Latitude do local
     * @param timeStep Passo de tempo
     * @return Novo estado
     */
    ProjectileState integrateRK4(const ProjectileState& state,
                               const Munition& munition,
                               double latitude,
                               double timeStep) const;
    
    /**
     * @brief Verifica se projétil atingiu o solo
     * @param position Posição atual
     * @param targetHeight Altura do alvo
     * @return true se atingiu o solo
     */
    bool hasImpacted(const Coordinate& position, double targetHeight = 0.0) const;
    
    /**
     * @brief Calcula velocidade angular inicial
     * @param muzzleVelocity Velocidade inicial
     * @param munition Informações da munição
     * @return Velocidade angular inicial
     */
    double calculateInitialAngularSpeed(double muzzleVelocity,
                                      const Munition& munition) const;
    
    /**
     * @brief Calcula tempo de voo aproximado
     * @param state Estado inicial
     * @param munition Informações da munição
     * @param latitude Latitude do local
     * @param targetHeight Altura do alvo
     * @param timeStep Passo de tempo
     * @return Tempo de voo aproximado
     */
    double approximateTimeOfFlight(const ProjectileState& state,
                                 const Munition& munition,
                                 double latitude,
                                 double targetHeight,
                                 double timeStep) const;
    
    /**
     * @brief Resolve problema de lançamento reverso
     * @param launchInfo Informações do lançamento
     * @param timeStep Passo de tempo
     * @return Ângulo de lançamento e derivação inicial
     */
    std::pair<double, double> solveReverseProblem(const ReverseLaunchInfo& launchInfo,
                                                double timeStep) const;
    
    /**
     * @brief Calcula interpolação para ângulo inicial
     * @param launchInfo Informações do lançamento
     * @param timeStep Passo de tempo
     * @return Ângulo inicial estimado
     */
    double interpolateInitialAngle(const ReverseLaunchInfo& launchInfo,
                                 double timeStep) const;
    
    /**
     * @brief Refina solução reversa
     * @param launchInfo Informações do lançamento
     * @param initialAngle Ângulo inicial estimado
     * @param initialDerivation Derivação inicial estimada
     * @param timeStep Passo de tempo
     * @return Ângulo e derivação refinados
     */
    std::pair<double, double> refineSolution(const ReverseLaunchInfo& launchInfo,
                                           double initialAngle,
                                           double initialDerivation,
                                           double timeStep) const;
};

} // namespace ballistics

#endif // BALLISTICS_CALCULATOR_H