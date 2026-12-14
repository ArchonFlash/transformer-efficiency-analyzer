#pragma once
#include <string>
#include "transformer_core.hpp"

// ============================================================================
// MEMBER 2: PURE C++ SVG GRAPH PLOTTER
// Module: svg_plotter.hpp
// ============================================================================

// Generates an SVG efficiency vs load curve across multiple power factors
std::string generateEfficiencyCurveSVG(const TransformerInputs& in, const TransformerOutputs& out);

// Generates an SVG voltage regulation vs load curve (lagging, unity, leading)
std::string generateRegulationCurveSVG(const TransformerInputs& in, const TransformerOutputs& out);

// Generates an SVG losses and 24-hour energy distribution breakdown chart
std::string generateLossesBreakdownSVG(const TransformerOutputs& out);
