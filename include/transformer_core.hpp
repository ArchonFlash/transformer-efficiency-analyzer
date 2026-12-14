#pragma once
#include <string>
#include <vector>
#include <utility>

// ============================================================================
// MEMBER 1: ELECTRICAL PHYSICS & CALCULATION ENGINE
// Module: transformer_core.hpp
// ============================================================================

struct DutyCycleBlock {
    double hours;        // Duration in hours (e.g. 6.0)
    double loadFraction; // Load fraction x (e.g. 0.75, 0.0 for no-load)
    double powerFactor;  // Power factor cos(phi) (e.g. 0.85)
};

struct TransformerInputs {
    double ratedKVA;       // S: Rated apparent power in kVA (e.g. 50 kVA)
    double primaryV;       // V1: Primary voltage in Volts (e.g. 2400 V)
    double secondaryV;     // V2: Secondary voltage in Volts (e.g. 240 V)
    double ironLoss;       // Pi: Core/Iron loss in Watts (from Open Circuit test)
    double fullLoadCuLoss; // Pcu,fl: Full load Copper loss in Watts (from Short Circuit test)
    double impedancePct;   // %Z: Nameplate percentage impedance (e.g. 4.5 %)
    double powerFactor;    // cos(phi): Power factor (e.g. 0.8)
    std::string pfType;    // "lagging", "leading", or "unity"
    double loadFraction;   // x: Operating load fraction (e.g. 0.75 for 75% load)
    std::vector<DutyCycleBlock> dutyCycle; // 24-hour load profile for all-day efficiency
};

struct LoadSweepRow {
    double loadPct;
    double outputKW;
    double ironLossW;
    double copperLossW;
    double totalLossW;
    double efficiency;
    double voltageRegPct;
};

struct TransformerOutputs {
    // Current ratings & turns ratio
    double turnsRatio;            // a = V1 / V2
    double ratedCurrentPrimary;   // I1_fl (A)
    double ratedCurrentSecondary; // I2_fl (A)

    // Equivalent circuit parameters referred to secondary (LV) side
    double reqSecondaryOhm;       // R_eq2 (Ohms)
    double zeqSecondaryOhm;       // Z_eq2 (Ohms)
    double xeqSecondaryOhm;       // X_eq2 (Ohms)
    double reqPerUnit;            // R_pu
    double xeqPerUnit;            // X_pu

    // Operating points
    double operatingKVA;          // x * S
    double outputPowerKW;         // Pout = x * S * cos(phi)
    double copperLossW;           // Pcu(x) = x^2 * Pcu_fl
    double ironLossW;             // Pi
    double totalLossKW;           // (Pi + Pcu(x)) / 1000
    double inputPowerKW;          // Pin = Pout + Ploss
    double efficiency;            // eta = (Pout / Pin) * 100 %

    // Voltage regulation
    double voltageRegulationPct;  // %VR at operating load & PF
    double terminalSecondaryV;    // Actual secondary terminal voltage under load

    // Maximum Efficiency condition (Pi = x^2 * Pcu => x_max = sqrt(Pi / Pcu))
    double maxEffLoadFraction;    // x_max
    double maxEffKVA;             // x_max * S
    double maxEfficiency;         // eta_max %

    // All-Day (24-Hour) Efficiency
    double allDayEnergyOutKWh;    // Total useful energy delivered in 24h
    double allDayCoreLossKWh;     // 24 * Pi / 1000
    double allDayCopperLossKWh;   // Sum(x_k^2 * Pcu_fl * t_k) / 1000
    double allDayEfficiency;      // eta_all_day %

    // Multi-load sweep table (25%, 50%, 75%, 100%, 125%)
    std::vector<LoadSweepRow> sweepTable;

    // Step-by-step audit trail for presentation / viva
    std::vector<std::string> calculationSteps;
};

// Computes all electrical metrics, regulation, all-day efficiency, and working steps
TransformerOutputs calculatePerformance(const TransformerInputs& in);

// Generates data points (load percentage vs efficiency) for a given power factor
std::vector<std::pair<double, double>> calculateEfficiencyCurve(const TransformerInputs& in, double pf);

// Generates data points (load percentage vs voltage regulation %) for a given PF and mode
std::vector<std::pair<double, double>> calculateRegulationCurve(
    const TransformerOutputs& out, double pf, const std::string& pfType
);
