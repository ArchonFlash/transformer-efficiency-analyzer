#include <iostream>
#include <string>
#include "../include/httplib.h"
#ifdef _WIN32
#include <shellapi.h>
#endif
#include "../include/transformer_core.hpp"
#include "../include/validator.hpp"
#include "../include/svg_plotter.hpp"
#include "../include/ui_templates.hpp"

// ============================================================================
// Member 3: Shrivijay G K
// Module: main.cpp (HTTP Server & Request Routing)
// ============================================================================

int main() {
    httplib::Server svr;

    // Default transformer test values (50 kVA, 2400/240 V)
    TransformerInputs defaultInputs = {
        50.0,   // Rated kVA
        2400.0, // Primary V1
        240.0,  // Secondary V2
        400.0,  // Core / Iron loss (W)
        800.0,  // Full-load copper loss (W)
        0.80,   // Power factor
        0.75    // Load fraction
    };

    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("OK", "text/plain");
    });

    svr.Get("/", [&](const httplib::Request&, httplib::Response& res) {
        TransformerOutputs out = calculatePerformance(defaultInputs);
        std::string curveSVG = generateEfficiencyCurveSVG(defaultInputs, out);
        res.set_content(renderDashboard(defaultInputs, &out, curveSVG), "text/html");
    });

    svr.Post("/calculate", [&](const httplib::Request& req, httplib::Response& res) {
        TransformerInputs userIn = defaultInputs;

        try {
            if (req.has_param("ratedKVA")) userIn.ratedKVA = std::stod(req.get_param_value("ratedKVA"));
            if (req.has_param("primaryV")) userIn.primaryV = std::stod(req.get_param_value("primaryV"));
            if (req.has_param("secondaryV")) userIn.secondaryV = std::stod(req.get_param_value("secondaryV"));
            if (req.has_param("ironLoss")) userIn.ironLoss = std::stod(req.get_param_value("ironLoss"));
            if (req.has_param("fullLoadCuLoss")) userIn.fullLoadCuLoss = std::stod(req.get_param_value("fullLoadCuLoss"));
            if (req.has_param("loadFraction")) userIn.loadFraction = std::stod(req.get_param_value("loadFraction"));
            if (req.has_param("powerFactor")) userIn.powerFactor = std::stod(req.get_param_value("powerFactor"));
        } catch (...) {
            res.set_content(renderDashboard(userIn, nullptr, "", "Please enter valid numeric values."), "text/html");
            return;
        }

        std::string validationError = validateInputs(userIn);
        if (!validationError.empty()) {
            res.set_content(renderDashboard(userIn, nullptr, "", validationError), "text/html");
            return;
        }

        TransformerOutputs out = calculatePerformance(userIn);
        std::string curveSVG = generateEfficiencyCurveSVG(userIn, out);
        res.set_content(renderDashboard(userIn, &out, curveSVG), "text/html");
    });

    if (!svr.bind_to_port("0.0.0.0", 8080)) {
        std::cerr << "[ERROR] Port 8080 is already in use. Close any existing instance and retry.\n";
        return 1;
    }

    std::cout << "============================================================\n";
    std::cout << "  TRANSFORMER EFFICIENCY ANALYZER\n";
    std::cout << "============================================================\n";
    std::cout << "  Server running at: http://localhost:8080\n";
    std::cout << "  Press Ctrl+C in this window to stop.\n";
    std::cout << "============================================================\n";

#ifdef _WIN32
    ShellExecuteA(nullptr, "open", "http://localhost:8080", nullptr, nullptr, SW_SHOWNORMAL);
#endif

    svr.listen_after_bind();
    return 0;
}
