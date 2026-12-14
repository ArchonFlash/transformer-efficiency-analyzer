#pragma once
#include <string>
#include "transformer_core.hpp"

// ============================================================================
// Member 4: Dulip Kumar
// Module: ui_templates.hpp (HTML Page Renderer)
// ============================================================================

std::string renderDashboard(
    const TransformerInputs& in,
    const TransformerOutputs* out,
    const std::string& curveSVG,
    const std::string& errorMsg = ""
);
