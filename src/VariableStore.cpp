#include "VariableStore.h"

#include <QCoreApplication>

#include <utility>

VariableStore::VariableStore() {
	initConstants();
}

void VariableStore::initConstants() {
	// mathematical
	m_constants["pi"] = {3.14159265358979323846, QCoreApplication::translate("VariableStore", "Archimedes' constant (the ratio of a circle's circumference to its diameter)")};
	m_constants["π"] = {3.14159265358979323846, QCoreApplication::translate("VariableStore", "Archimedes' constant (the ratio of a circle's circumference to its diameter)")};
	m_constants["e"] = {2.71828182845904523536, QCoreApplication::translate("VariableStore", "Euler's number (base of natural logarithms)")};
	m_constants["tau"] = {6.28318530717958647692, QCoreApplication::translate("VariableStore", "Circle constant (2π)")};
	m_constants["phi"] = {1.61803398874989484820, QCoreApplication::translate("VariableStore", "Golden ratio")};
	m_constants["deg"] = {3.14159265358979323846 / 180.0, QCoreApplication::translate("VariableStore", "Value of a degree in radians")};

	//physical
	m_constants["c"] = {299792458.0, QCoreApplication::translate("VariableStore", "Speed of light in vacuum [m·s⁻¹]")};
	m_constants["h"] = {6.62607015e-34, QCoreApplication::translate("VariableStore", "Planck's constant [J·s]")};
	m_constants["ħ"] = {1.054571817e-34, QCoreApplication::translate("VariableStore", "Reduced Planck's constant [J·s]")};
	m_constants["hbar"] = {1.054571817e-34, QCoreApplication::translate("VariableStore", "Reduced Planck's constant [J·s]")};
	m_constants["G"] = {6.67430e-11, QCoreApplication::translate("VariableStore", "Newtonian constant of gravitation [m³·kg⁻¹·s⁻²]")};
	m_constants["qe"] = {1.602176634e-19, QCoreApplication::translate("VariableStore", "Elementary charge [C]")};
	m_constants["g"] = {9.80665, QCoreApplication::translate("VariableStore", "Standard acceleration due to gravity [m·s⁻²]")};
	m_constants["kB"] = {1.380649e-23, QCoreApplication::translate("VariableStore", "Boltzmann constant [J·K⁻¹]")};
	m_constants["NA"] = {6.02214076e23, QCoreApplication::translate("VariableStore", "Avogadro constant [mol⁻¹]")};
	m_constants["R"] = {8.314462618, QCoreApplication::translate("VariableStore", "Molar gas constant [J·mol⁻¹·K⁻¹]")};
	m_constants["me"] = {9.1093837e-31, QCoreApplication::translate("VariableStore", "Electron rest mass [kg]")};
	m_constants["mp"] = {1.67262192e-27, QCoreApplication::translate("VariableStore", "Proton rest mass [kg]")};
	m_constants["mu"] = {1.25663706212e-6, QCoreApplication::translate("VariableStore", "Vacuum permeability [N·A⁻²]")};
	m_constants["μ0"] = { 1.25663706212e-6, QCoreApplication::translate("VariableStore", "Vacuum permeability [N·A⁻²]") };
	m_constants["eps"] = {8.854187817e-12, QCoreApplication::translate("VariableStore", "Vacuum permittivity [F·m⁻¹]")};
	m_constants["ε0"] = {8.854187817e-12, QCoreApplication::translate("VariableStore", "Vacuum permittivity [F·m⁻¹]")};
	m_constants["σ"] = { 5.670374419e-8, QCoreApplication::translate("VariableStore", "Stefan–Boltzmann constant [W·m⁻²·K⁻¹]") };
	m_constants["alpha"] = { 0.007297352564, QCoreApplication::translate("VariableStore", "Fine-structure constant") };

    // units
    m_constants["ft"] = { 0.3048, QCoreApplication::translate("VariableStore", "Foot (a unit of length), expressed in meters") };
    m_constants["in"] = { 0.0254, QCoreApplication::translate("VariableStore", "Inch (a unit of length), expressed in meters") };
    m_constants["yd"] = { 0.9144, QCoreApplication::translate("VariableStore", "Yard (a unit of length), expressed in meters") };
    m_constants["mi"] = { 1609.344, QCoreApplication::translate("VariableStore", "Mile (a unit of length), expressed in meters") };
    m_constants["ly"] = { 9460730472580800.0, QCoreApplication::translate("VariableStore", "Light-year (a unit of length), expressed in meters") };
    m_constants["acre"] = { 4046.8564224, QCoreApplication::translate("VariableStore", "Acre (a unit of area), expressed in square meters") };
    m_constants["eV"] = { 1.602176634e-19, QCoreApplication::translate("VariableStore", "Electron volt (a unit of energy), expressed in jouls") };
    m_constants["torr"] = { 101325.0 / 760.0, QCoreApplication::translate("VariableStore", "Torr (a unit of pressure), expressed in pascals") };
    m_constants["bar"] = { 1e5, QCoreApplication::translate("VariableStore", "Bar (a unit of pressure), expressed in pascals") };
    m_constants["mbar"] = { 1e2, QCoreApplication::translate("VariableStore", "Millibar (a unit of pressure), expressed in pascals") };
    m_constants["psi"] = { 6894.757, QCoreApplication::translate("VariableStore", "Pound per square inch (a unit of pressure), expressed in pascals") };
    m_constants["atm"] = { 101325.0, QCoreApplication::translate("VariableStore", "Standard atmosphere (a unit of pressure), expressed in pascals") };
    m_constants["cal"] = { 4.184, QCoreApplication::translate("VariableStore", "Calorie (a unit of energy), expressed in joules") };
    m_constants["hp"] = { 745.7, QCoreApplication::translate("VariableStore", "Imperial horsepower (a unit of power), expressed in watts") };
}

const QMap<QString, VariableInfo> &VariableStore::variables() const { return m_variables; }
const QMap<QString, VariableInfo> &VariableStore::constants() const { return m_constants; }

void VariableStore::setVariable(const QString &name, double value, const QString &description) {
	setVariable(name, NumericValue(value), description);
}

void VariableStore::setVariable(const QString &name, NumericValue value, const QString &description) {
	m_variables[name] = VariableInfo(std::move(value), description);
}

void VariableStore::removeVariable(const QString &name) {
	m_variables.remove(name);
}

void VariableStore::clearVariables() { m_variables.clear(); }
bool VariableStore::hasVariable(const QString &name) const { return m_variables.contains(name); }
bool VariableStore::hasConstant(const QString &name) const { return m_constants.contains(name); }
double VariableStore::variableValue(const QString &name) const { return m_variables.value(name).value; }
double VariableStore::constantValue(const QString &name) const { return m_constants.value(name).value; }
