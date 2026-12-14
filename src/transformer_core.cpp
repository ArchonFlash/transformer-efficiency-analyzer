#include "../include/transformer_core.hpp"
#include <cmath>
#include <iomanip>
#include <sstream>

// ============================================================================
// Member 1: Satvik M Hosamani
// Module: transformer_core.cpp
// ============================================================================

static std::string fmt(double val, int precision = 2) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(precision) << val;
    return ss.str();
}

TransformerOutputs calculatePerformance(const TransformerInputs& in) {
    TransformerOutputs out{};

    // Rated currents
    out.ratedCurrentPrimary = (in.primaryV > 0.0) ? (in.ratedKVA * 1000.0) / in.primaryV : 0.0;
    out.ratedCurrentSecondary = (in.secondaryV > 0.0) ? (in.ratedKVA * 1000.0) / in.secondaryV : 0.0;

    // Operating power and losses
    out.operatingKVA = in.loadFraction * in.ratedKVA;
    out.outputPowerKW = out.operatingKVA * in.powerFactor;
    out.ironLossW = in.ironLoss;
    out.copperLossW = std::pow(in.loadFraction, 2.0) * in.fullLoadCuLoss;
    out.totalLossKW = (out.ironLossW + out.copperLossW) / 1000.0;
    out.inputPowerKW = out.outputPowerKW + out.totalLossKW;

    out.efficiency = (out.inputPowerKW > 0.0) ? (out.outputPowerKW / out.inputPowerKW) * 100.0 : 0.0;

    // Maximum efficiency condition: Pi = x^2 * Pcu_fl => x_max = sqrt(Pi / Pcu_fl)
    if (in.fullLoadCuLoss > 0.0 && in.ironLoss >= 0.0) {
        out.maxEffLoadFraction = std::sqrt(in.ironLoss / in.fullLoadCuLoss);
        out.maxEffKVA = out.maxEffLoadFraction * in.ratedKVA;

        double maxOutKW = out.maxEffKVA * in.powerFactor;
        double maxLossKW = (2.0 * in.ironLoss) / 1000.0;
        double maxInKW = maxOutKW + maxLossKW;
        out.maxEfficiency = (maxInKW > 0.0) ? (maxOutKW / maxInKW) * 100.0 : 0.0;
    }

    // Efficiency across standard load percentages
    for (int pct : {25, 50, 75, 100, 125}) {
        double x = pct / 100.0;
        double pOut = x * in.ratedKVA * in.powerFactor;
        double pCu = std::pow(x, 2.0) * in.fullLoadCuLoss;
        double pTotW = in.ironLoss + pCu;
        double pIn = pOut + (pTotW / 1000.0);
        double eff = (pIn > 0.0) ? (pOut / pIn) * 100.0 : 0.0;

        out.loadTable.push_back({static_cast<double>(pct), pOut, in.ironLoss, pCu, pTotW, eff});
    }

    // Calculation steps
    out.steps.push_back("1. Primary Rated Current: I1 = (S * 1000) / V1 = " + fmt(out.ratedCurrentPrimary) + " A");
    out.steps.push_back("2. Secondary Rated Current: I2 = (S * 1000) / V2 = " + fmt(out.ratedCurrentSecondary) + " A");
    out.steps.push_back("3. Output Power: Pout = x * S * cos(phi) = " + fmt(in.loadFraction) + " * " + fmt(in.ratedKVA) + " * " + fmt(in.powerFactor) + " = " + fmt(out.outputPowerKW) + " kW");
    out.steps.push_back("4. Copper Loss: Pcu(x) = x^2 * Pcu_fl = (" + fmt(in.loadFraction) + ")^2 * " + fmt(in.fullLoadCuLoss) + " = " + fmt(out.copperLossW) + " W");
    out.steps.push_back("5. Total Losses: Ploss = Pi + Pcu(x) = " + fmt(out.ironLossW) + " + " + fmt(out.copperLossW) + " = " + fmt(out.totalLossKW, 3) + " kW");
    out.steps.push_back("6. Input Power: Pin = Pout + Ploss = " + fmt(out.inputPowerKW) + " kW");
    out.steps.push_back("7. Efficiency: eta = (Pout / Pin) * 100 = " + fmt(out.efficiency) + " %");
    out.steps.push_back("8. Max Efficiency Load: x_max = sqrt(Pi / Pcu_fl) = " + fmt(out.maxEffLoadFraction, 4) + " (" + fmt(out.maxEffLoadFraction * 100.0) + "% Load)");
    out.steps.push_back("9. Maximum Efficiency: eta_max = " + fmt(out.maxEfficiency) + " % at " + fmt(out.maxEffKVA) + " kVA");

    return out;
}

std::vector<std::pair<double, double>> calculateEfficiencyCurve(const TransformerInputs& in, double pf) {
    std::vector<std::pair<double, double>> points;
    for (int pct = 10; pct <= 140; pct += 5) {
        double x = pct / 100.0;
        double pOutKW = x * in.ratedKVA * pf;
        double pCuW = std::pow(x, 2.0) * in.fullLoadCuLoss;
        double pLossKW = (in.ironLoss + pCuW) / 1000.0;
        double pInKW = pOutKW + pLossKW;
        double eff = (pInKW > 0.0) ? (pOutKW / pInKW) * 100.0 : 0.0;
        points.push_back({static_cast<double>(pct), eff});
    }
    return points;
}
