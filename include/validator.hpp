#pragma once
#include <string>
#include <cmath>
#include "transformer_core.hpp"

// ============================================================================
// MEMBER 2: INPUT VALIDATION ENGINE
// Module: validator.hpp
// ============================================================================

inline std::string validateInputs(const TransformerInputs& in) {
    if (!std::isfinite(in.ratedKVA) || !std::isfinite(in.primaryV) || !std::isfinite(in.secondaryV) ||
        !std::isfinite(in.ironLoss) || !std::isfinite(in.fullLoadCuLoss) ||
        !std::isfinite(in.impedancePct) || !std::isfinite(in.powerFactor) || !std::isfinite(in.loadFraction)) {
        return "All input fields must contain valid finite numbers.";
    }
    if (in.ratedKVA <= 0.0 || in.ratedKVA > 1000000.0) {
        return "Rated Capacity (kVA) must be between 0.1 and 1,000,000 kVA.";
    }
    if (in.primaryV <= 0.0 || in.secondaryV <= 0.0) {
        return "Primary and Secondary Voltages must be positive numbers.";
    }
    if (in.ironLoss < 0.0) {
        return "Iron Loss (Pi) cannot be negative.";
    }
    if (in.fullLoadCuLoss <= 0.0) {
        return "Full Load Copper Loss (Pcu) must be greater than zero.";
    }
    if (in.impedancePct < 0.5 || in.impedancePct > 25.0) {
        return "Percentage Impedance (%Z) must be between 0.5% and 25.0%.";
    }
    if (in.pfType != "lagging" && in.pfType != "leading" && in.pfType != "unity") {
        return "Power Factor mode must be lagging, leading, or unity.";
    }
    if (in.powerFactor <= 0.0 || in.powerFactor > 1.0) {
        return "Power Factor must be between 0.01 and 1.00.";
    }
    if (in.loadFraction <= 0.0 || in.loadFraction > 2.0) {
        return "Load Fraction must be between 0.05 (5%) and 2.00 (200%).";
    }

    double totalHours = 0.0;
    for (size_t i = 0; i < in.dutyCycle.size(); ++i) {
        const auto& blk = in.dutyCycle[i];
        if (!std::isfinite(blk.hours) || !std::isfinite(blk.loadFraction) || !std::isfinite(blk.powerFactor)) {
            return "Duty cycle block contains invalid numbers.";
        }
        if (blk.hours < 0.0 || blk.hours > 24.0) {
            return "Each duty cycle duration must be between 0 and 24 hours.";
        }
        if (blk.loadFraction < 0.0 || blk.loadFraction > 2.0) {
            return "Duty cycle load fraction must be between 0.00 and 2.00.";
        }
        if (blk.powerFactor <= 0.0 || blk.powerFactor > 1.0) {
            return "Duty cycle power factor must be between 0.01 and 1.00.";
        }
        totalHours += blk.hours;
    }
    if (std::abs(totalHours - 24.0) > 0.01) {
        return "Duty cycle durations must sum to exactly 24 hours for All-Day Efficiency.";
    }

    return "";
}
