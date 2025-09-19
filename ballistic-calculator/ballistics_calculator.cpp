/**
 * @file ballistics_calculator.cpp
 * @brief Implementação da calculadora balística 4-DoF
 * @author Biblioteca Balística C++
 * @version 1.0
 * @date 2024
 */

#include "ballistics_calculator.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace ballistics {

// ============================================================================
// BallisticsCalculator Implementation
// ============================================================================

BallisticsCalculator::BallisticsCalculator() 
    : windVelocity_(0.0, 0.0, 0.0), coriolisEnabled_(true) {
    // Carregar tabela padrão 155mm
    aeroTable_.load155mmTable();
}

void BallisticsCalculator::setAerodynamicTable(const AerodynamicTable& table) {
    aeroTable_ = table;
}

void BallisticsCalculator::setWindConditions(const Coordinate& windVelocity) {
    windVelocity_ = windVelocity;
}

void BallisticsCalculator::setCoriolisEffect(bool enable) {
    coriolisEnabled_ = enable;
}

double BallisticsCalculator::calculateMinimumVelocity(double range, double heightDifference) {
    // Fórmula do documento: v0,min = g(h + sqrt(h² + R²))
    double g = GRAVITY;
    double h = heightDifference;
    double R = range;
    return g * (h + std::sqrt(h*h + R*R));
}

TrajectoryResult BallisticsCalculator::calculateDirectTrajectory(
    const DirectLaunchInfo& launchInfo, double timeStep) const {
    
    TrajectoryResult result;
    
    // Estado inicial do projétil
    double cosAngle = std::cos(launchInfo.launchAngle);
    double sinAngle = std::sin(launchInfo.launchAngle);
    double cosDeriv = std::cos(launchInfo.initialDerivation);
    double sinDeriv = std::sin(launchInfo.initialDerivation);
    
    // Velocidade inicial em coordenadas globais
    Coordinate initialVelocity(
        launchInfo.muzzleVelocity * cosAngle * cosDeriv,
        launchInfo.muzzleVelocity * sinAngle,
        launchInfo.muzzleVelocity * cosAngle * sinDeriv
    );
    
    // Posição inicial
    Coordinate initialPosition(0.0, launchInfo.initialHeight, 0.0);
    
    // Velocidade angular inicial
    double initialAngularSpeed = calculateInitialAngularSpeed(
        launchInfo.muzzleVelocity, launchInfo.munition);
    
    // Vetor de yaw inicial (pequeno)
    Coordinate initialYaw(0.0, 0.0, 0.0);
    
    ProjectileState state(0.0, initialPosition, initialVelocity, 
                         initialAngularSpeed, initialYaw);
    
    // Integração temporal
    double currentTime = 0.0;
    const double maxTime = 300.0; // Limite de segurança
    
    while (currentTime < maxTime) {
        // Salvar ponto atual
        TrajectoryPoint point(
            state.time,
            state.position,
            state.velocity,
            Coordinate(), // Aceleração será calculada
            state.angularSpeed,
            state.yawVector.magnitude()
        );
        
        // Calcular aceleração para este ponto
        auto derivatives = calculateDerivatives(state, launchInfo.munition, launchInfo.latitude);
        point.acceleration = derivatives.accelerationDerivative;
        
        result.points.push_back(point);
        
        // Verificar impacto
        if (hasImpacted(state.position, 0.0) && currentTime > 0.1) {
            break;
        }
        
        // Integrar para próximo passo
        state = integrateRK4(state, launchInfo.munition, launchInfo.latitude, timeStep);
        currentTime += timeStep;
    }
    
    result.calculateStatistics();
    return result;
}

TrajectoryResult BallisticsCalculator::calculateReverseTrajectory(
    const ReverseLaunchInfo& launchInfo, double timeStep) const {
    
    // Resolver problema reverso para encontrar ângulo de lançamento
    auto solution = solveReverseProblem(launchInfo, timeStep);
    double launchAngle = solution.first;
    double initialDerivation = solution.second;
    
    // Criar informações de lançamento direto com parâmetros encontrados
    DirectLaunchInfo directInfo(
        launchInfo.initialHeight,
        launchAngle,
        launchInfo.muzzleVelocity,
        initialDerivation,
        launchInfo.latitude,
        launchInfo.impactBranch,
        launchInfo.munition
    );
    
    return calculateDirectTrajectory(directInfo, timeStep);
}

BallisticsCalculator::StateDerivatives BallisticsCalculator::calculateDerivatives(
    const ProjectileState& state, const Munition& munition, double latitude) const {
    
    StateDerivatives derivatives;
    
    // Velocidade relativa ao ar (considerando vento)
    Coordinate relativeVelocity = state.velocity - windVelocity_;
    
    // Condições atmosféricas na altitude atual
    AtmosphericConditions atmo = AtmosphericModel::getConditions(state.position.y);
    
    // Ângulo de yaw
    double yawAngle = state.yawVector.magnitude();
    
    // Acelerações
    Coordinate dragAccel = calculateDragAcceleration(relativeVelocity, munition, 
                                                   state.position.y, yawAngle);
    
    Coordinate liftAccel = calculateLiftAcceleration(relativeVelocity, munition,
                                                   state.position.y, state.yawVector);
    
    Coordinate magnusAccel = calculateMagnusAcceleration(relativeVelocity, munition,
                                                       state.position.y, state.angularSpeed,
                                                       state.yawVector);
    
    Coordinate gravityAccel = calculateGravitationalAcceleration(state.position, latitude);
    
    Coordinate coriolisAccel(0.0, 0.0, 0.0);
    if (coriolisEnabled_) {
        coriolisAccel = calculateCoriolisAcceleration(state.velocity, latitude);
    }
    
    // Aceleração total
    derivatives.accelerationDerivative = dragAccel + liftAccel + magnusAccel + 
                                        gravityAccel + coriolisAccel;
    
    // Derivada da velocidade é a aceleração
    derivatives.velocityDerivative = derivatives.accelerationDerivative;
    
    // Decaimento da velocidade angular
    derivatives.angularAcceleration = calculateAngularDecay(relativeVelocity, 
                                                          state.angularSpeed, 
                                                          munition, state.position.y);
    
    // Atualização do vetor de yaw
    derivatives.yawDerivative = calculateYawVector(state.velocity, state.angularSpeed,
                                                 munition, state.position.y, latitude) - 
                              state.yawVector;
    
    return derivatives;
}

Coordinate BallisticsCalculator::calculateDragAcceleration(
    const Coordinate& velocity, const Munition& munition, 
    double altitude, double yawAngle) const {
    
    AtmosphericConditions atmo = AtmosphericModel::getConditions(altitude);
    double speed = velocity.magnitude();
    
    if (speed < 1e-6) return Coordinate(0.0, 0.0, 0.0);
    
    double mach = speed / atmo.soundSpeed;
    auto coeffs = aeroTable_.interpolate(mach);
    
    // CD = CD0 + CDα² * δ²
    double CD = coeffs.CD0 + coeffs.CDalpha2 * yawAngle * yawAngle;
    
    // F_D = -0.5 * ρ * |v| * v * A * CD
    double dragForce = 0.5 * atmo.density * speed * munition.crossSectionArea() * CD;
    
    return velocity.normalize() * (-dragForce / munition.mass);
}

Coordinate BallisticsCalculator::calculateLiftAcceleration(
    const Coordinate& velocity, const Munition& munition,
    double altitude, const Coordinate& yawVector) const {
    
    AtmosphericConditions atmo = AtmosphericModel::getConditions(altitude);
    double speed = velocity.magnitude();
    
    if (speed < 1e-6 || yawVector.magnitude() < 1e-6) {
        return Coordinate(0.0, 0.0, 0.0);
    }
    
    double mach = speed / atmo.soundSpeed;
    auto coeffs = aeroTable_.interpolate(mach);
    
    // F_L = 0.5 * ρ * A * CL_α * v² * δ
    double liftMagnitude = 0.5 * atmo.density * munition.crossSectionArea() * 
                          coeffs.CLalpha * speed * speed * yawVector.magnitude();
    
    // Direção perpendicular à velocidade e ao vetor de yaw
    Coordinate liftDirection = velocity.cross(yawVector).normalize();
    
    return liftDirection * (liftMagnitude / munition.mass);
}

Coordinate BallisticsCalculator::calculateMagnusAcceleration(
    const Coordinate& velocity, const Munition& munition, double altitude,
    double angularSpeed, const Coordinate& yawVector) const {
    
    AtmosphericConditions atmo = AtmosphericModel::getConditions(altitude);
    double speed = velocity.magnitude();
    
    if (speed < 1e-6 || angularSpeed < 1e-6) {
        return Coordinate(0.0, 0.0, 0.0);
    }
    
    double mach = speed / atmo.soundSpeed;
    auto coeffs = aeroTable_.interpolate(mach);
    
    // Força de Magnus: F_M = ρ * A * d * CYP_α * p * |v-w|² * (v-w) × aR
    double magnusCoeff = 0.5 * atmo.density * munition.crossSectionArea() * 
                        munition.diameter * coeffs.CYPalpha * angularSpeed / munition.mass;
    
    Coordinate magnusDirection = velocity.cross(yawVector);
    
    return magnusDirection * (magnusCoeff * speed);
}

Coordinate BallisticsCalculator::calculateCoriolisAcceleration(
    const Coordinate& velocity, double latitude) const {
    
    // Força de Coriolis: F_c = -2m(Ω × v)
    // Ω = [0, Ω*cos(φ), Ω*sin(φ)] onde φ é a latitude
    
    double cosLat = std::cos(latitude);
    double sinLat = std::sin(latitude);
    
    Coordinate omega(0.0, EARTH_ROTATION_RATE * cosLat, EARTH_ROTATION_RATE * sinLat);
    
    return omega.cross(velocity) * (-2.0);
}

Coordinate BallisticsCalculator::calculateGravitationalAcceleration(
    const Coordinate& position, double latitude) const {
    
    // Gravidade modificada considerando curvatura da Terra e latitude
    double g = GRAVITY * (1.0 - 0.0026 * std::cos(2.0 * latitude));
    
    // Correção para curvatura (pequena para alcances típicos)
    double heightCorrection = 1.0 - 2.0 * position.y / EARTH_RADIUS;
    
    // Componente horizontal devido à curvatura
    double horizontalComponent = g * position.x / EARTH_RADIUS;
    
    return Coordinate(-horizontalComponent * heightCorrection, -g * heightCorrection, 0.0);
}

Coordinate BallisticsCalculator::calculateYawVector(
    const Coordinate& velocity, double angularSpeed, const Munition& munition,
    double altitude, double latitude) const {
    
    AtmosphericConditions atmo = AtmosphericModel::getConditions(altitude);
    double speed = velocity.magnitude();
    
    if (speed < 1e-6 || angularSpeed < 1e-6) {
        return Coordinate(0.0, 0.0, 0.0);
    }
    
    double mach = speed / atmo.soundSpeed;
    auto coeffs = aeroTable_.interpolate(mach);
    
    // Força gravitacional
    Coordinate gravity = calculateGravitationalAcceleration(Coordinate(0,0,0), latitude);
    
    // aR = (2*p*Ix*(g × v)) / (ρ*A*d*CM_α*v⁴)
    Coordinate gCrossV = gravity.cross(velocity);
    
    double denominator = atmo.density * munition.crossSectionArea() * munition.diameter * 
                        coeffs.CMalpha * std::pow(speed, 4);
    
    if (std::abs(denominator) < 1e-12) {
        return Coordinate(0.0, 0.0, 0.0);
    }
    
    double numerator = 2.0 * angularSpeed * munition.axialInertia;
    
    Coordinate aR = gCrossV * (numerator / denominator);
    
    // Limitar magnitude do vetor aR
    double magnitude = aR.magnitude();
    if (magnitude > 1.0) {
        aR = aR * (1.0 / magnitude);
    }
    
    return aR;
}

double BallisticsCalculator::calculateAngularDecay(
    const Coordinate& velocity, double angularSpeed, 
    const Munition& munition, double altitude) const {
    
    AtmosphericConditions atmo = AtmosphericModel::getConditions(altitude);
    double speed = velocity.magnitude();
    
    if (speed < 1e-6) return 0.0;
    
    double mach = speed / atmo.soundSpeed;
    auto coeffs = aeroTable_.interpolate(mach);
    
    // dp/dt = (ρ*A*d²*v²*p*Clp) / (2*Ix)
    double decay = (atmo.density * munition.crossSectionArea() * 
                   munition.diameter * munition.diameter * speed * speed * 
                   angularSpeed * coeffs.Clp) / (2.0 * munition.axialInertia);
    
    return decay;
}

double BallisticsCalculator::calculateInitialAngularSpeed(
    double muzzleVelocity, const Munition& munition) const {
    
    if (!munition.isSpun) return 0.0;
    
    // p0 = 2πv0 / (n*d)
    return (2.0 * M_PI * muzzleVelocity) / (munition.twistOfRifling * munition.diameter);
}

BallisticsCalculator::ProjectileState BallisticsCalculator::integrateRK4(
    const ProjectileState& state, const Munition& munition, 
    double latitude, double timeStep) const {
    
    // Runge-Kutta 4ª ordem
    auto k1 = calculateDerivatives(state, munition, latitude);
    
    ProjectileState state2(
        state.time + timeStep/2.0,
        state.position + state.velocity * (timeStep/2.0),
        state.velocity + k1.accelerationDerivative * (timeStep/2.0),
        state.angularSpeed + k1.angularAcceleration * (timeStep/2.0),
        state.yawVector + k1.yawDerivative * (timeStep/2.0)
    );
    
    auto k2 = calculateDerivatives(state2, munition, latitude);
    
    ProjectileState state3(
        state.time + timeStep/2.0,
        state.position + state.velocity * (timeStep/2.0) + k1.velocityDerivative * (timeStep*timeStep/4.0),
        state.velocity + k2.accelerationDerivative * (timeStep/2.0),
        state.angularSpeed + k2.angularAcceleration * (timeStep/2.0),
        state.yawVector + k2.yawDerivative * (timeStep/2.0)
    );
    
    auto k3 = calculateDerivatives(state3, munition, latitude);
    
    ProjectileState state4(
        state.time + timeStep,
        state.position + state.velocity * timeStep + k2.velocityDerivative * (timeStep*timeStep/2.0),
        state.velocity + k3.accelerationDerivative * timeStep,
        state.angularSpeed + k3.angularAcceleration * timeStep,
        state.yawVector + k3.yawDerivative * timeStep
    );
    
    auto k4 = calculateDerivatives(state4, munition, latitude);
    
    // Combinação final
    ProjectileState newState;
    newState.time = state.time + timeStep;
    newState.position = state.position + (state.velocity + 
        (k1.velocityDerivative + k2.velocityDerivative * 2.0 + k3.velocityDerivative * 2.0 + k4.velocityDerivative) * (timeStep/6.0)) * timeStep;
    newState.velocity = state.velocity + 
        (k1.accelerationDerivative + k2.accelerationDerivative * 2.0 + k3.accelerationDerivative * 2.0 + k4.accelerationDerivative) * (timeStep/6.0);
    newState.angularSpeed = state.angularSpeed + 
        (k1.angularAcceleration + k2.angularAcceleration * 2.0 + k3.angularAcceleration * 2.0 + k4.angularAcceleration) * (timeStep/6.0);
    newState.yawVector = state.yawVector + 
        (k1.yawDerivative + k2.yawDerivative * 2.0 + k3.yawDerivative * 2.0 + k4.yawDerivative) * (timeStep/6.0);
    
    return newState;
}

bool BallisticsCalculator::hasImpacted(const Coordinate& position, double targetHeight) const {
    return position.y <= targetHeight;
}

double BallisticsCalculator::approximateTimeOfFlight(
    const ProjectileState& state, const Munition& munition, double latitude, 
    double targetHeight, double timeStep) const {
    
    ProjectileState currentState = state;
    double currentTime = 0.0;
    const double maxTime = 300.0;
    
    while (currentTime < maxTime) {
        if (hasImpacted(currentState.position, targetHeight) && currentTime > 0.1) {
            // Refinar usando bisseção
            double tMin = currentTime - timeStep;
            double tMax = currentTime;
            const double tolerance = 1e-4;
            
            while (tMax - tMin > tolerance) {
                double tMid = (tMin + tMax) / 2.0;
                
                // Simular até tMid
                ProjectileState testState = state;
                double t = 0.0;
                while (t < tMid) {
                    testState = integrateRK4(testState, munition, latitude, timeStep);
                    t += timeStep;
                }
                
                if (hasImpacted(testState.position, targetHeight)) {
                    tMax = tMid;
                } else {
                    tMin = tMid;
                }
            }
            
            return (tMin + tMax) / 2.0;
        }
        
        currentState = integrateRK4(currentState, munition, latitude, timeStep);
        currentTime += timeStep;
    }
    
    return maxTime;
}

std::pair<double, double> BallisticsCalculator::solveReverseProblem(
    const ReverseLaunchInfo& launchInfo, double timeStep) const {
    
    // Estimativa inicial do ângulo usando interpolação
    double initialAngle = interpolateInitialAngle(launchInfo, timeStep);
    
    // Estimativa inicial da derivação (próxima à derivação do alvo)
    double initialDerivation = launchInfo.targetDerivation;
    
    // Refinar solução
    return refineSolution(launchInfo, initialAngle, initialDerivation, timeStep);
}

double BallisticsCalculator::interpolateInitialAngle(
    const ReverseLaunchInfo& launchInfo, double timeStep) const {
    
    // Amostrar trajetórias em diferentes ângulos
    std::vector<double> angles = {15.0, 25.0, 35.0, 45.0, 55.0, 65.0, 75.0};
    std::vector<double> ranges;
    
    for (double angleDeg : angles) {
        double angleRad = angleDeg * M_PI / 180.0;
        
        DirectLaunchInfo testInfo(
            launchInfo.initialHeight,
            angleRad,
            launchInfo.muzzleVelocity,
            launchInfo.targetDerivation,
            launchInfo.latitude,
            launchInfo.impactBranch,
            launchInfo.munition
        );
        
        auto result = calculateDirectTrajectory(testInfo, timeStep);
        ranges.push_back(result.range);
    }
    
    // Interpolação polinomial de grau 2 (quadrática)
    // Encontrar os três pontos mais próximos do alcance desejado
    std::vector<std::pair<double, double>> points;
    for (size_t i = 0; i < angles.size(); ++i) {
        points.push_back({angles[i] * M_PI / 180.0, ranges[i]});
    }
    
    // Ordenar por proximidade ao alcance desejado
    std::sort(points.begin(), points.end(), 
              [&](const auto& a, const auto& b) {
                  return std::abs(a.second - launchInfo.targetRange) < 
                         std::abs(b.second - launchInfo.targetRange);
              });
    
    // Usar os três pontos mais próximos para interpolação quadrática
    if (points.size() >= 3) {
        double x1 = points[0].first, y1 = points[0].second;
        double x2 = points[1].first, y2 = points[1].second;
        double x3 = points[2].first, y3 = points[2].second;
        
        // Coeficientes da parábola y = ax² + bx + c
        double denom = (x1-x2)*(x1-x3)*(x2-x3);
        if (std::abs(denom) > 1e-12) {
            double a = (x3*(y2-y1) + x2*(y1-y3) + x1*(y3-y2)) / denom;
            double b = (x3*x3*(y1-y2) + x2*x2*(y3-y1) + x1*x1*(y2-y3)) / denom;
            double c = (x2*x3*(x2-x3)*y1 + x3*x1*(x3-x1)*y2 + x1*x2*(x1-x2)*y3) / denom;
            
            // Resolver ax² + bx + (c - targetRange) = 0
            double discriminant = b*b - 4*a*(c - launchInfo.targetRange);
            if (discriminant >= 0) {
                double root1 = (-b + std::sqrt(discriminant)) / (2*a);
                double root2 = (-b - std::sqrt(discriminant)) / (2*a);
                
                // Escolher raiz válida (entre 0 e π/2)
                if (root1 >= 0 && root1 <= M_PI/2) return root1;
                if (root2 >= 0 && root2 <= M_PI/2) return root2;
            }
        }
    }
    
    // Fallback: ângulo de 45 graus
    return M_PI / 4.0;
}

std::pair<double, double> BallisticsCalculator::refineSolution(
    const ReverseLaunchInfo& launchInfo, double initialAngle, 
    double initialDerivation, double timeStep) const {
    
    double angle = initialAngle;
    double derivation = initialDerivation;
    
    const double angleTolerance = 1e-4;   // ~0.006 graus
    const double derivTolerance = 1e-4;   // ~0.006 graus
    const double rangeTolerance = 15.0;   // 15 metros
    const int maxIterations = 50;
    
    double angleStep = 1.0 * M_PI / 180.0;  // 1 grau inicial
    double derivStep = 1.0 * M_PI / 180.0;  // 1 grau inicial
    
    for (int iter = 0; iter < maxIterations; ++iter) {
        // Testar configuração atual
        DirectLaunchInfo testInfo(
            launchInfo.initialHeight,
            angle,
            launchInfo.muzzleVelocity,
            derivation,
            launchInfo.latitude,
            launchInfo.impactBranch,
            launchInfo.munition
        );
        
        auto result = calculateDirectTrajectory(testInfo, timeStep);
        
        double rangeError = result.range - launchInfo.targetRange;
        double derivError = std::atan2(result.points.back().position.z, 
                                     result.points.back().position.x) - launchInfo.targetDerivation;
        
        // Normalizar erro de derivação
        while (derivError > M_PI) derivError -= 2*M_PI;
        while (derivError < -M_PI) derivError += 2*M_PI;
        
        // Verificar convergência
        if (std::abs(rangeError) < rangeTolerance && std::abs(derivError) < derivTolerance) {
            return {angle, derivation};
        }
        
        // Ajustar parâmetros
        bool angleAdjusted = false, derivAdjusted = false;
        
        if (std::abs(rangeError) >= rangeTolerance) {
            if (rangeError > 0) {
                angle -= angleStep;  // Muito alcance, diminuir ângulo
            } else {
                angle += angleStep;  // Pouco alcance, aumentar ângulo
            }
            angleAdjusted = true;
        }
        
        if (std::abs(derivError) >= derivTolerance) {
            if (derivError > 0) {
                derivation -= derivStep;  // Muito para direita, diminuir derivação
            } else {
                derivation += derivStep;  // Muito para esquerda, aumentar derivação
            }
            derivAdjusted = true;
        }
        
        // Reduzir passo se houve mudança de direção
        if (iter > 0) {
            if (angleAdjusted) angleStep *= 0.7;
            if (derivAdjusted) derivStep *= 0.7;
        }
        
        // Limitar ângulos válidos
        angle = std::max(0.0, std::min(M_PI/2, angle));
        while (derivation > 2*M_PI) derivation -= 2*M_PI;
        while (derivation < 0) derivation += 2*M_PI;
    }
    
    return {angle, derivation};
}

} // namespace ballistics