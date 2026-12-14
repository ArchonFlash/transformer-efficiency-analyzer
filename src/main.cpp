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
// MEMBER 3: HTTP SERVER & CONTROLLER ROUTING
// Module: main.cpp
// ============================================================================

static TransformerInputs getPresetInputs(const std::string& presetKey) {
    if (presetKey == "pole25") {
        return {
            25.0, 11000.0, 240.0, 120.0, 420.0, 3.8, 0.85, "lagging", 0.75,
            { {4.0, 1.0, 0.90}, {8.0, 0.70, 0.85}, {6.0, 0.40, 0.80}, {6.0, 0.10, 0.75} }
        };
    }
    if (presetKey == "comm100") {
        return {
            100.0, 11000.0, 415.0, 350.0, 1450.0, 4.75, 0.85, "lagging", 0.80,
            { {8.0, 0.95, 0.90}, {6.0, 0.75, 0.85}, {4.0, 0.40, 0.80}, {6.0, 0.15, 0.80} }
        };
    }
    if (presetKey == "ind500") {
        return {
            500.0, 33000.0, 433.0, 1100.0, 5600.0, 5.5, 0.90, "lagging", 0.85,
            { {10.0, 1.00, 0.92}, {6.0, 0.80, 0.88}, {4.0, 0.50, 0.85}, {4.0, 0.25, 0.80} }
        };
    }
    // Default: 50 kVA Distribution benchmark
    return {
        50.0, 2400.0, 240.0, 400.0, 800.0, 4.5, 0.80, "lagging", 0.75,
        { {6.0, 1.00, 0.90}, {6.0, 0.75, 0.85}, {6.0, 0.50, 0.80}, {6.0, 0.10, 0.75} }
    };
}

int main() {
    httplib::Server svr;

    // Health check endpoint
    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("OK", "text/plain");
    });

    // Route: GET / (Dashboard with optional ?preset=... query parameter)
    svr.Get("/", [](const httplib::Request& req, httplib::Response& res) {
        std::string presetKey = req.has_param("preset") ? req.get_param_value("preset") : "dist50";
        if (presetKey != "pole25" && presetKey != "comm100" && presetKey != "ind500") {
            presetKey = "dist50";
        }
        TransformerInputs inputs = getPresetInputs(presetKey);
        TransformerOutputs out = calculatePerformance(inputs);

        std::string curveSVG = generateEfficiencyCurveSVG(inputs, out);
        std::string regSVG = generateRegulationCurveSVG(inputs, out);
        std::string lossSVG = generateLossesBreakdownSVG(out);

        res.set_content(renderDashboard(inputs, &out, curveSVG, regSVG, lossSVG, presetKey), "text/html");
    });

    // Route: POST /calculate (Process form submission)
    svr.Post("/calculate", [](const httplib::Request& req, httplib::Response& res) {
        TransformerInputs userIn = getPresetInputs("dist50");

        try {
            if (req.has_param("ratedKVA")) userIn.ratedKVA = std::stod(req.get_param_value("ratedKVA"));
            if (req.has_param("primaryV")) userIn.primaryV = std::stod(req.get_param_value("primaryV"));
            if (req.has_param("secondaryV")) userIn.secondaryV = std::stod(req.get_param_value("secondaryV"));
            if (req.has_param("ironLoss")) userIn.ironLoss = std::stod(req.get_param_value("ironLoss"));
            if (req.has_param("fullLoadCuLoss")) userIn.fullLoadCuLoss = std::stod(req.get_param_value("fullLoadCuLoss"));
            if (req.has_param("impedancePct")) userIn.impedancePct = std::stod(req.get_param_value("impedancePct"));
            if (req.has_param("loadFraction")) userIn.loadFraction = std::stod(req.get_param_value("loadFraction"));
            if (req.has_param("powerFactor")) userIn.powerFactor = std::stod(req.get_param_value("powerFactor"));
            if (req.has_param("pfType")) userIn.pfType = req.get_param_value("pfType");

            for (int i = 0; i < 4; ++i) {
                std::string idx = std::to_string(i);
                if (req.has_param("h" + idx)) userIn.dutyCycle[i].hours = std::stod(req.get_param_value("h" + idx));
                if (req.has_param("l" + idx)) userIn.dutyCycle[i].loadFraction = std::stod(req.get_param_value("l" + idx));
                if (req.has_param("pf" + idx)) userIn.dutyCycle[i].powerFactor = std::stod(req.get_param_value("pf" + idx));
            }
        } catch (...) {
            std::string errPage = renderDashboard(userIn, nullptr, "", "", "", "", "Invalid numeric inputs provided.");
            res.set_content(errPage, "text/html");
            return;
        }

        std::string validationError = validateInputs(userIn);
        if (!validationError.empty()) {
            std::string errPage = renderDashboard(userIn, nullptr, "", "", "", "", validationError);
            res.set_content(errPage, "text/html");
            return;
        }

        TransformerOutputs out = calculatePerformance(userIn);
        std::string curveSVG = generateEfficiencyCurveSVG(userIn, out);
        std::string regSVG = generateRegulationCurveSVG(userIn, out);
        std::string lossSVG = generateLossesBreakdownSVG(out);

        res.set_content(renderDashboard(userIn, &out, curveSVG, regSVG, lossSVG, ""), "text/html");
    });

    if (!svr.bind_to_port("0.0.0.0", 8080)) {
        std::cerr << "  [ERROR] Port 8080 is already in use. Close any existing instance and retry.\n";
        return 1;
    }

    std::cout << "============================================================\n";
    std::cout << "  TRANSFORMER EFFICIENCY ANALYZER\n";
    std::cout << "============================================================\n";
    std::cout << "  [OK] Server running successfully!\n";
    std::cout << "  [URL] Launching in your browser: http://localhost:8080\n";
    std::cout << "  [EXIT] Press Ctrl+C in this terminal window to stop.\n";
    std::cout << "============================================================\n";

#ifdef _WIN32
    ShellExecuteA(nullptr, "open", "http://localhost:8080", nullptr, nullptr, SW_SHOWNORMAL);
#endif

    svr.listen_after_bind();
    return 0;
}
