#pragma once
#include <string>
#include <utility>
#include <vector>

// ============================================================================
// Member 1: Satvik M Hosamani
// Module: transformer_core.hpp (Core Transformer Calculations)
// ============================================================================

struct TransformerInputs {
    double ratedKVA;       // Rated apparent power (kVA)
    double primaryV;       // Primary voltage V1 (V)
    double secondaryV;     // Secondary voltage V2 (V)
    double ironLoss;       // Core / Iron loss Pi (W)
    double fullLoadCuLoss; // Full-load copper loss Pcu_fl (W)
    double powerFactor;    // Power factor cos(phi)
    double loadFraction;   // Load fraction x (e.g. 0.75 for 75%)
};

struct LoadTableRow {
    double loadPct;
    double outputKW;
    double ironLossW;
    double copperLossW;
    double totalLossW;
    double efficiency;
};

struct TransformerOutputs {
    double ratedCurrentPrimary;
    double ratedCurrentSecondary;

    double operatingKVA;
    double outputPowerKW;
    double ironLossW;
    double copperLossW;
    double totalLossKW;
    double inputPowerKW;
    double efficiency;

    double maxEffLoadFraction;
    double maxEffKVA;
    double maxEfficiency;

    std::vector<LoadTableRow> loadTable;
    std::vector<std::string> steps;
};

TransformerOutputs calculatePerformance(const TransformerInputs& in);
std::vector<std::pair<double, double>> calculateEfficiencyCurve(const TransformerInputs& in, double pf);
