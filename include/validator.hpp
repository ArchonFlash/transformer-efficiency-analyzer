#pragma once
#include <cmath>
#include <string>
#include "transformer_core.hpp"

// ============================================================================
// Member 2: Aaditya Holla
// Module: validator.hpp (Input Validation)
// ============================================================================

inline std::string validateInputs(const TransformerInputs& in) {
    if (!std::isfinite(in.ratedKVA) || !std::isfinite(in.primaryV) || !std::isfinite(in.secondaryV) ||
        !std::isfinite(in.ironLoss) || !std::isfinite(in.fullLoadCuLoss) ||
        !std::isfinite(in.powerFactor) || !std::isfinite(in.loadFraction)) {
        return "All input fields must be valid numbers.";
    }
    if (in.ratedKVA <= 0.0) {
        return "Rated capacity (kVA) must be greater than 0.";
    }
    if (in.primaryV <= 0.0 || in.secondaryV <= 0.0) {
        return "Primary and secondary voltages must be positive.";
    }
    if (in.ironLoss < 0.0) {
        return "Core loss (Pi) cannot be negative.";
    }
    if (in.fullLoadCuLoss <= 0.0) {
        return "Full-load copper loss (Pcu) must be greater than 0.";
    }
    if (in.powerFactor <= 0.0 || in.powerFactor > 1.0) {
        return "Power factor must be between 0.01 and 1.00.";
    }
    if (in.loadFraction <= 0.0 || in.loadFraction > 2.0) {
        return "Load fraction must be between 0.05 and 2.00.";
    }
    return "";
}
