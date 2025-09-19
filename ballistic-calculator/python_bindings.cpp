/**
 * @file python_bindings.cpp
 * @brief Bindings Python para a biblioteca de cálculo balístico
 * @author Biblioteca Balística C++
 * @version 1.0
 * @date 2024
 * 
 * Este arquivo implementa bindings Python usando pybind11 para permitir
 * o uso da biblioteca C++ em Python.
 */

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/numpy.h>
#include "ballistics.h"
#include "ballistics_calculator.h"

namespace py = pybind11;
using namespace ballistics;

/**
 * @brief Módulo Python para cálculos balísticos
 */
PYBIND11_MODULE(ballistics_py, m) {
    m.doc() = "Biblioteca de Cálculo Balístico 4-DoF";
    
    // ========================================================================
    // Estruturas básicas
    // ========================================================================
    
    py::class_<Coordinate>(m, "Coordinate")
        .def(py::init<double, double, double>(), "x"_a = 0.0, "y"_a = 0.0, "z"_a = 0.0)
        .def_readwrite("x", &Coordinate::x)
        .def_readwrite("y", &Coordinate::y) 
        .def_readwrite("z", &Coordinate::z)
        .def("magnitude", &Coordinate::magnitude)
        .def("normalize", &Coordinate::normalize)
        .def("dot", &Coordinate::dot)
        .def("cross", &Coordinate::cross)
        .def("__add__", &Coordinate::operator+)
        .def("__sub__", &Coordinate::operator-)
        .def("__mul__", &Coordinate::operator*)
        .def("__repr__", [](const Coordinate& c) {
            return "Coordinate(" + std::to_string(c.x) + ", " + 
                   std::to_string(c.y) + ", " + std::to_string(c.z) + ")";
        });
    
    py::class_<Munition>(m, "Munition")
        .def(py::init<>())
        .def(py::init<const std::string&, double, double, double, double, double, bool>(),
             "name"_a, "diameter"_a, "mass"_a, "axial_inertia"_a, 
             "transversal_inertia"_a, "twist_of_rifling"_a, "is_spun"_a)
        .def_readwrite("name", &Munition::name)
        .def_readwrite("diameter", &Munition::diameter)
        .def_readwrite("mass", &Munition::mass)
        .def_readwrite("axial_inertia", &Munition::axialInertia)
        .def_readwrite("transversal_inertia", &Munition::transversalInertia)
        .def_readwrite("twist_of_rifling", &Munition::twistOfRifling)
        .def_readwrite("is_spun", &Munition::isSpun)
        .def("cross_section_area", &Munition::crossSectionArea)
        .def("__repr__", [](const Munition& m) {
            return "Munition(name='" + m.name + "', diameter=" + 
                   std::to_string(m.diameter) + ", mass=" + std::to_string(m.mass) + ")";
        });
    
    py::class_<AerodynamicCoefficients>(m, "AerodynamicCoefficients")
        .def(py::init<>())
        .def(py::init<double, double, double, double, double, double, double, double>(),
             "mach"_a, "CD0"_a, "CDalpha2"_a, "CLalpha"_a, "CMalpha"_a, 
             "Clp"_a, "CYPalpha"_a, "CMPalpha"_a)
        .def_readwrite("mach", &AerodynamicCoefficients::mach)
        .def_readwrite("CD0", &AerodynamicCoefficients::CD0)
        .def_readwrite("CDalpha2", &AerodynamicCoefficients::CDalpha2)
        .def_readwrite("CLalpha", &AerodynamicCoefficients::CLalpha)
        .def_readwrite("CMalpha", &AerodynamicCoefficients::CMalpha)
        .def_readwrite("Clp", &AerodynamicCoefficients::Clp)
        .def_readwrite("CYPalpha", &AerodynamicCoefficients::CYPalpha)
        .def_readwrite("CMPalpha", &AerodynamicCoefficients::CMPalpha);
    
    py::class_<AerodynamicTable>(m, "AerodynamicTable")
        .def(py::init<>())
        .def("add_coefficient", &AerodynamicTable::addCoefficient)
        .def("interpolate", &AerodynamicTable::interpolate)
        .def("load_155mm_table", &AerodynamicTable::load155mmTable)
        .def("load_105mm_table", &AerodynamicTable::load105mmTable);
    
    py::class_<AtmosphericConditions>(m, "AtmosphericConditions")
        .def(py::init<>())
        .def_readwrite("density", &AtmosphericConditions::density)
        .def_readwrite("temperature", &AtmosphericConditions::temperature)
        .def_readwrite("pressure", &AtmosphericConditions::pressure)
        .def_readwrite("sound_speed", &AtmosphericConditions::soundSpeed)
        .def("set_altitude", &AtmosphericConditions::setAltitude)
        .def("calculate_sound_speed", &AtmosphericConditions::calculateSoundSpeed);
    
    py::class_<AtmosphericModel>(m, "AtmosphericModel")
        .def_static("get_conditions", &AtmosphericModel::getConditions);
    
    // ========================================================================
    // Enumerações
    // ========================================================================
    
    py::enum_<ImpactBranch>(m, "ImpactBranch")
        .value("ASCENDING", ImpactBranch::ASCENDING)
        .value("DESCENDING", ImpactBranch::DESCENDING);
    
    // ========================================================================
    // Informações de lançamento
    // ========================================================================
    
    py::class_<DirectLaunchInfo>(m, "DirectLaunchInfo")
        .def(py::init<>())
        .def(py::init<double, double, double, double, double, ImpactBranch, const Munition&>(),
             "initial_height"_a, "launch_angle"_a, "muzzle_velocity"_a,
             "initial_derivation"_a, "latitude"_a, "impact_branch"_a, "munition"_a)
        .def_readwrite("initial_height", &DirectLaunchInfo::initialHeight)
        .def_readwrite("launch_angle", &DirectLaunchInfo::launchAngle)
        .def_readwrite("muzzle_velocity", &DirectLaunchInfo::muzzleVelocity)
        .def_readwrite("initial_derivation", &DirectLaunchInfo::initialDerivation)
        .def_readwrite("latitude", &DirectLaunchInfo::latitude)
        .def_readwrite("impact_branch", &DirectLaunchInfo::impactBranch)
        .def_readwrite("munition", &DirectLaunchInfo::munition);
    
    py::class_<ReverseLaunchInfo>(m, "ReverseLaunchInfo")
        .def(py::init<>())
        .def(py::init<double, double, double, double, double, double, ImpactBranch, const Munition&>(),
             "initial_height"_a, "muzzle_velocity"_a, "target_range"_a,
             "target_derivation"_a, "target_height"_a, "latitude"_a, 
             "impact_branch"_a, "munition"_a)
        .def_readwrite("initial_height", &ReverseLaunchInfo::initialHeight)
        .def_readwrite("muzzle_velocity", &ReverseLaunchInfo::muzzleVelocity)
        .def_readwrite("target_range", &ReverseLaunchInfo::targetRange)
        .def_readwrite("target_derivation", &ReverseLaunchInfo::targetDerivation)
        .def_readwrite("target_height", &ReverseLaunchInfo::targetHeight)
        .def_readwrite("latitude", &ReverseLaunchInfo::latitude)
        .def_readwrite("impact_branch", &ReverseLaunchInfo::impactBranch)
        .def_readwrite("munition", &ReverseLaunchInfo::munition);
    
    // ========================================================================
    // Resultados de trajetória
    // ========================================================================
    
    py::class_<TrajectoryPoint>(m, "TrajectoryPoint")
        .def(py::init<>())
        .def(py::init<double, const Coordinate&, const Coordinate&, const Coordinate&, double, double>(),
             "time"_a, "position"_a, "velocity"_a, "acceleration"_a, "angular_speed"_a, "yaw_angle"_a)
        .def_readwrite("time", &TrajectoryPoint::time)
        .def_readwrite("position", &TrajectoryPoint::position)
        .def_readwrite("velocity", &TrajectoryPoint::velocity)
        .def_readwrite("acceleration", &TrajectoryPoint::acceleration)
        .def_readwrite("angular_speed", &TrajectoryPoint::angularSpeed)
        .def_readwrite("yaw_angle", &TrajectoryPoint::yawAngle);
    
    py::class_<TrajectoryResult>(m, "TrajectoryResult")
        .def(py::init<>())
        .def_readwrite("points", &TrajectoryResult::points)
        .def_readwrite("time_of_flight", &TrajectoryResult::timeOfFlight)
        .def_readwrite("range", &TrajectoryResult::range)
        .def_readwrite("max_height", &TrajectoryResult::maxHeight)
        .def_readwrite("impact_speed", &TrajectoryResult::impactSpeed)
        .def_readwrite("impact_angle", &TrajectoryResult::impactAngle)
        .def_readwrite("lateral_deflection", &TrajectoryResult::lateralDeflection)
        .def("calculate_statistics", &TrajectoryResult::calculateStatistics)
        .def("export_to_json", &TrajectoryResult::exportToJson)
        .def("import_from_json", &TrajectoryResult::importFromJson)
        .def("get_positions", [](const TrajectoryResult& result) {
            std::vector<std::vector<double>> positions;
            for (const auto& point : result.points) {
                positions.push_back({point.position.x, point.position.y, point.position.z});
            }
            return positions;
        })
        .def("get_velocities", [](const TrajectoryResult& result) {
            std::vector<std::vector<double>> velocities;
            for (const auto& point : result.points) {
                velocities.push_back({point.velocity.x, point.velocity.y, point.velocity.z});
            }
            return velocities;
        })
        .def("get_times", [](const TrajectoryResult& result) {
            std::vector<double> times;
            for (const auto& point : result.points) {
                times.push_back(point.time);
            }
            return times;
        });
    
    // ========================================================================
    // Calculadora principal
    // ========================================================================
    
    py::class_<BallisticsCalculator>(m, "BallisticsCalculator")
        .def(py::init<>())
        .def("set_aerodynamic_table", &BallisticsCalculator::setAerodynamicTable)
        .def("set_wind_conditions", &BallisticsCalculator::setWindConditions)
        .def("set_coriolis_effect", &BallisticsCalculator::setCoriolisEffect)
        .def("calculate_direct_trajectory", &BallisticsCalculator::calculateDirectTrajectory,
             "launch_info"_a, "time_step"_a = 0.01)
        .def("calculate_reverse_trajectory", &BallisticsCalculator::calculateReverseTrajectory,
             "launch_info"_a, "time_step"_a = 0.01)
        .def_static("calculate_minimum_velocity", &BallisticsCalculator::calculateMinimumVelocity);
    
    // ========================================================================
    // Funções utilitárias
    // ========================================================================
    
    m.def("degrees_to_radians", [](double degrees) { return degrees * M_PI / 180.0; });
    m.def("radians_to_degrees", [](double radians) { return radians * 180.0 / M_PI; });
    
    m.def("create_155mm_munition", []() {
        return Munition("155mm HE", 0.1547, 43.096, 0.1425, 1.226, 20.0, true);
    });
    
    m.def("create_105mm_munition", []() {
        return Munition("105mm HE", 0.105, 18.9, 0.055, 0.425, 25.0, true);
    });
    
    // ========================================================================
    // Constantes
    // ========================================================================
    
    m.attr("GRAVITY") = py::float_(9.80665);
    m.attr("EARTH_ROTATION_RATE") = py::float_(7.292115e-5);
    m.attr("EARTH_RADIUS") = py::float_(6371000.0);
    m.attr("SEA_LEVEL_DENSITY") = py::float_(1.225);
    m.attr("SEA_LEVEL_TEMPERATURE") = py::float_(288.15);
}