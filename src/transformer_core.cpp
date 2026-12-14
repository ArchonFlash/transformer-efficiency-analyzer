#include "../include/transformer_core.hpp"
#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>

// ============================================================================
// MEMBER 1: ELECTRICAL PHYSICS IMPLEMENTATION
// Module: transformer_core.cpp
// ============================================================================

static std::string fmt(double val, int precision = 2) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(precision) << val;
    return ss.str();
}

static double computeVoltageReg(double x, double rPu, double xPu, double pf, const std::string& pfType) {
    double effectivePF = (pfType == "unity") ? 1.0 : std::max(0.0, std::min(1.0, pf));
    double sinPhi = std::sqrt(std::max(0.0, 1.0 - effectivePF * effectivePF));
    double sign = (pfType == "leading") ? -1.0 : 1.0;
    if (pfType == "unity") sinPhi = 0.0;
    return x * (rPu * effectivePF + sign * xPu * sinPhi) * 100.0;
}

TransformerOutputs calculatePerformance(const TransformerInputs& in) {
    TransformerOutputs out{};

    double effectivePF = (in.pfType == "unity") ? 1.0 : in.powerFactor;

    // 1. Turns Ratio & Rated Currents
    out.turnsRatio = (in.secondaryV > 0.0) ? (in.primaryV / in.secondaryV) : 1.0;
    out.ratedCurrentPrimary = (in.primaryV > 0.0) ? (in.ratedKVA * 1000.0) / in.primaryV : 0.0;
    out.ratedCurrentSecondary = (in.secondaryV > 0.0) ? (in.ratedKVA * 1000.0) / in.secondaryV : 0.0;

    // 2. Equivalent Circuit Parameters (referred to Secondary / LV side)
    double ratedVA = in.ratedKVA * 1000.0;
    out.reqPerUnit = (ratedVA > 0.0) ? (in.fullLoadCuLoss / ratedVA) : 0.0;
    double zPu = in.impedancePct / 100.0;
    if (zPu < out.reqPerUnit) {
        zPu = out.reqPerUnit; // Physical lower bound: Z >= R
    }
    out.xeqPerUnit = std::sqrt(std::max(0.0, zPu * zPu - out.reqPerUnit * out.reqPerUnit));

    double zBaseSecondary = (ratedVA > 0.0) ? (in.secondaryV * in.secondaryV) / ratedVA : 0.0;
    out.reqSecondaryOhm = out.reqPerUnit * zBaseSecondary;
    out.zeqSecondaryOhm = zPu * zBaseSecondary;
    out.xeqSecondaryOhm = out.xeqPerUnit * zBaseSecondary;

    // 3. Operating Power and Losses
    out.operatingKVA = in.loadFraction * in.ratedKVA;
    out.outputPowerKW = out.operatingKVA * effectivePF;
    out.ironLossW = in.ironLoss;
    out.copperLossW = std::pow(in.loadFraction, 2.0) * in.fullLoadCuLoss;
    out.totalLossKW = (out.ironLossW + out.copperLossW) / 1000.0;
    out.inputPowerKW = out.outputPowerKW + out.totalLossKW;

    // 4. Operating Efficiency
    out.efficiency = (out.inputPowerKW > 0.0) ? (out.outputPowerKW / out.inputPowerKW) * 100.0 : 0.0;

    // 5. Voltage Regulation & Terminal Voltage
    out.voltageRegulationPct = computeVoltageReg(in.loadFraction, out.reqPerUnit, out.xeqPerUnit, effectivePF, in.pfType);
    out.terminalSecondaryV = in.secondaryV * (1.0 - out.voltageRegulationPct / 100.0);

    // 6. Maximum Efficiency Condition: Pi = x^2 * Pcu,fl => x_max = sqrt(Pi / Pcu,fl)
    if (in.fullLoadCuLoss > 0.0 && in.ironLoss >= 0.0) {
        out.maxEffLoadFraction = std::sqrt(in.ironLoss / in.fullLoadCuLoss);
        out.maxEffKVA = out.maxEffLoadFraction * in.ratedKVA;

        double maxOutputKW = out.maxEffKVA * effectivePF;
        double maxLossKW = (2.0 * in.ironLoss) / 1000.0;
        double maxInputKW = maxOutputKW + maxLossKW;

        out.maxEfficiency = (maxInputKW > 0.0) ? (maxOutputKW / maxInputKW) * 100.0 : 0.0;
    }

    // 7. All-Day (24-Hour) Efficiency
    double totalHours = 0.0;
    out.allDayEnergyOutKWh = 0.0;
    out.allDayCopperLossKWh = 0.0;
    for (const auto& blk : in.dutyCycle) {
        if (blk.hours <= 0.0) continue;
        totalHours += blk.hours;
        out.allDayEnergyOutKWh += blk.loadFraction * in.ratedKVA * blk.powerFactor * blk.hours;
        out.allDayCopperLossKWh += (std::pow(blk.loadFraction, 2.0) * in.fullLoadCuLoss * blk.hours) / 1000.0;
    }
    double coreHours = (totalHours > 0.0) ? totalHours : 24.0;
    out.allDayCoreLossKWh = (in.ironLoss * coreHours) / 1000.0;
    double totalEnergyIn = out.allDayEnergyOutKWh + out.allDayCoreLossKWh + out.allDayCopperLossKWh;
    out.allDayEfficiency = (totalEnergyIn > 0.0) ? (out.allDayEnergyOutKWh / totalEnergyIn) * 100.0 : 0.0;

    // 8. Multi-Load Sweep Table (25%, 50%, 75%, 100%, 125%)
    for (int pct : {25, 50, 75, 100, 125}) {
        double x = pct / 100.0;
        double pOut = x * in.ratedKVA * effectivePF;
        double pCu = std::pow(x, 2.0) * in.fullLoadCuLoss;
        double pTotW = in.ironLoss + pCu;
        double pIn = pOut + pTotW / 1000.0;
        double eff = (pIn > 0.0) ? (pOut / pIn) * 100.0 : 0.0;
        double vr = computeVoltageReg(x, out.reqPerUnit, out.xeqPerUnit, effectivePF, in.pfType);

        out.sweepTable.push_back({
            static_cast<double>(pct),
            pOut,
            in.ironLoss,
            pCu,
            pTotW,
            eff,
            vr
        });
    }

    // 9. Build Step-by-Step Viva / Report Audit Trail
    out.calculationSteps.push_back(
        "1. Turns Ratio & Rated Currents: a = V1/V2 = " + fmt(out.turnsRatio, 2) +
        " | I1,fl = " + fmt(out.ratedCurrentPrimary) + " A, I2,fl = " + fmt(out.ratedCurrentSecondary) + " A"
    );
    out.calculationSteps.push_back(
        "2. Equivalent Circuit (LV Side): R_pu = Pcu,fl/S = " + fmt(out.reqPerUnit, 4) +
        ", X_pu = sqrt(Z_pu^2 - R_pu^2) = " + fmt(out.xeqPerUnit, 4) +
        " | R_eq2 = " + fmt(out.reqSecondaryOhm, 4) + " Ohm, X_eq2 = " + fmt(out.xeqSecondaryOhm, 4) + " Ohm"
    );
    out.calculationSteps.push_back(
        "3. Operating Output Power: Pout = x * S * cos(phi) = " + fmt(in.loadFraction) +
        " * " + fmt(in.ratedKVA) + " * " + fmt(effectivePF) + " = " + fmt(out.outputPowerKW) + " kW"
    );
    out.calculationSteps.push_back(
        "4. Operating Copper Loss: Pcu(x) = x^2 * Pcu,fl = (" + fmt(in.loadFraction) +
        ")^2 * " + fmt(in.fullLoadCuLoss) + " = " + fmt(out.copperLossW) + " W"
    );
    out.calculationSteps.push_back(
        "5. Total Losses & Input Power: Ploss = " + fmt(out.ironLossW) + " + " + fmt(out.copperLossW) +
        " = " + fmt(out.totalLossKW, 3) + " kW | Pin = " + fmt(out.inputPowerKW) + " kW"
    );
    out.calculationSteps.push_back(
        "6. Operating Efficiency: eta = (Pout / Pin) * 100 = (" + fmt(out.outputPowerKW) +
        " / " + fmt(out.inputPowerKW) + ") * 100 = " + fmt(out.efficiency) + " %"
    );
    out.calculationSteps.push_back(
        "7. Voltage Regulation (" + in.pfType + "): %VR = x*(R_pu*cos(phi) +/- X_pu*sin(phi))*100 = " +
        fmt(out.voltageRegulationPct) + " % | V2,load = " + fmt(out.terminalSecondaryV) + " V"
    );
    out.calculationSteps.push_back(
        "8. Peak Efficiency Condition: x_max = sqrt(Pi / Pcu,fl) = sqrt(" + fmt(in.ironLoss) +
        " / " + fmt(in.fullLoadCuLoss) + ") = " + fmt(out.maxEffLoadFraction, 4) +
        " (" + fmt(out.maxEffLoadFraction * 100.0) + "% Load) -> eta_max = " + fmt(out.maxEfficiency) +
        " % at " + fmt(out.maxEffKVA) + " kVA"
    );
    out.calculationSteps.push_back(
        "9. All-Day Efficiency (" + fmt(coreHours, 0) + "h Cycle): E_out = " + fmt(out.allDayEnergyOutKWh) +
        " kWh, E_core = " + fmt(out.allDayCoreLossKWh) + " kWh, E_cu = " + fmt(out.allDayCopperLossKWh) +
        " kWh -> eta_all-day = " + fmt(out.allDayEfficiency) + " %"
    );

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
        points.push_back({ static_cast<double>(pct), eff });
    }
    return points;
}

std::vector<std::pair<double, double>> calculateRegulationCurve(
    const TransformerOutputs& out, double pf, const std::string& pfType
) {
    std::vector<std::pair<double, double>> points;
    for (int pct = 0; pct <= 140; pct += 10) {
        double x = pct / 100.0;
        double vr = computeVoltageReg(x, out.reqPerUnit, out.xeqPerUnit, pf, pfType);
        points.push_back({ static_cast<double>(pct), vr });
    }
    return points;
}
