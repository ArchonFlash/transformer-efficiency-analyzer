#include "../include/ui_templates.hpp"
#include <cmath>
#include <iomanip>
#include <sstream>

// ============================================================================
// Member 4: Dulip Kumar
// Module: ui_templates.cpp
// ============================================================================

static std::string fN(double v, int prec = 2) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(prec) << v;
    return ss.str();
}

static std::string escapeHtml(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '&':  out += "&amp;";  break;
            case '<':  out += "&lt;";   break;
            case '>':  out += "&gt;";   break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&#39;";  break;
            default:   out += c;        break;
        }
    }
    return out;
}

std::string renderDashboard(
    const TransformerInputs& in,
    const TransformerOutputs* out,
    const std::string& curveSVG,
    const std::string& errorMsg
) {
    std::ostringstream h;

    h << R"html(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Transformer Efficiency Analyzer</title>
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; }
        body {
            font-family: Arial, Helvetica, sans-serif;
            background-color: #f3f5f8;
            color: #1f2937;
            line-height: 1.5;
            padding: 24px 16px;
        }
        .container { max-width: 960px; margin: 0 auto; }

        header {
            border-bottom: 2px solid #1e3a8a;
            padding-bottom: 12px;
            margin-bottom: 22px;
        }
        h1 { font-size: 1.75rem; color: #1e3a8a; font-weight: 700; }
        .subtitle { font-size: 0.92rem; color: #4b5563; margin-top: 4px; }

        .alert-error {
            background-color: #fef2f2;
            border: 1px solid #ef4444;
            color: #991b1b;
            padding: 12px 16px;
            border-radius: 6px;
            margin-bottom: 18px;
            font-size: 0.92rem;
        }

        .panel {
            background: #ffffff;
            border: 1px solid #d1d5db;
            border-radius: 8px;
            padding: 20px;
            margin-bottom: 20px;
        }
        .panel h2 {
            font-size: 1.1rem;
            color: #111827;
            border-bottom: 1px solid #e5e7eb;
            padding-bottom: 8px;
            margin-bottom: 16px;
        }

        .form-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(195px, 1fr));
            gap: 14px;
        }
        .field { display: flex; flex-direction: column; gap: 4px; }
        label { font-size: 0.84rem; font-weight: 600; color: #374151; }
        input[type="number"] {
            padding: 8px 10px;
            border: 1px solid #9ca3af;
            border-radius: 5px;
            font-size: 0.92rem;
            color: #111827;
            background: #ffffff;
        }
        input[type="number"]:focus {
            outline: none;
            border-color: #1d4ed8;
        }
        .hint { font-size: 0.75rem; color: #6b7280; }

        .btn {
            margin-top: 18px;
            background-color: #1e3a8a;
            color: #ffffff;
            border: none;
            border-radius: 5px;
            padding: 10px 22px;
            font-size: 0.95rem;
            font-weight: 600;
            cursor: pointer;
        }
        .btn:hover { background-color: #1d4ed8; }

        .results-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(185px, 1fr));
            gap: 12px;
            margin-bottom: 20px;
        }
        .stat-box {
            background: #f9fafb;
            border: 1px solid #d1d5db;
            border-left: 4px solid #1e3a8a;
            border-radius: 6px;
            padding: 12px 14px;
        }
        .stat-label { font-size: 0.78rem; color: #4b5563; font-weight: 600; text-transform: uppercase; }
        .stat-value { font-size: 1.55rem; font-weight: 700; color: #111827; margin: 2px 0; }
        .stat-sub { font-size: 0.78rem; color: #6b7280; }

        .chart-box {
            border: 1px solid #e5e7eb;
            border-radius: 6px;
            padding: 8px;
            background: #ffffff;
            margin-bottom: 20px;
        }
        .svg-chart { display: block; width: 100%; height: auto; }

        .section-heading {
            font-size: 0.98rem;
            font-weight: 700;
            color: #111827;
            margin-bottom: 10px;
        }

        table {
            width: 100%;
            border-collapse: collapse;
            margin-bottom: 20px;
            font-size: 0.88rem;
        }
        th, td {
            border: 1px solid #d1d5db;
            padding: 8px 10px;
            text-align: left;
        }
        th { background-color: #f3f4f6; color: #111827; font-weight: 600; }
        tr.active-row { background-color: #eff6ff; font-weight: 600; }

        .steps-list {
            background: #f9fafb;
            border: 1px solid #d1d5db;
            border-radius: 6px;
            padding: 12px 16px;
            list-style: none;
        }
        .steps-list li {
            font-family: Consolas, 'Courier New', monospace;
            font-size: 0.84rem;
            padding: 6px 0;
            border-bottom: 1px solid #e5e7eb;
            color: #1f2937;
        }
        .steps-list li:last-child { border-bottom: none; }

        footer {
            margin-top: 24px;
            padding: 16px;
            background: #ffffff;
            border: 1px solid #d1d5db;
            border-radius: 8px;
            font-size: 0.84rem;
            color: #374151;
        }
        .team-heading { font-weight: 700; color: #1e3a8a; margin-bottom: 8px; }
        .team-list {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 8px;
        }
        .team-item {
            background: #f9fafb;
            border: 1px solid #e5e7eb;
            padding: 8px 10px;
            border-radius: 5px;
        }
        .team-item strong { display: block; color: #111827; }
    </style>
</head>
<body>
<div class="container">

    <header>
        <h1>Transformer Efficiency Analyzer</h1>
        <p class="subtitle">Single-Phase Transformer Performance, Losses &amp; Efficiency Curve Calculator</p>
    </header>
)html";

    if (!errorMsg.empty()) {
        h << "<div class=\"alert-error\"><strong>Invalid Input:</strong> " << escapeHtml(errorMsg) << "</div>\n";
    }

    h << R"html(
    <div class="panel">
        <h2>Transformer Specifications</h2>
        <form method="POST" action="/calculate">
            <div class="form-grid">
                <div class="field">
                    <label>Rated Capacity (kVA)</label>
                    <input type="number" step="0.1" name="ratedKVA" value=")html" << in.ratedKVA << R"html(" required>
                    <span class="hint">Apparent power rating (S)</span>
                </div>
                <div class="field">
                    <label>Primary Voltage (V)</label>
                    <input type="number" step="1" name="primaryV" value=")html" << in.primaryV << R"html(" required>
                    <span class="hint">V1 (High Voltage side)</span>
                </div>
                <div class="field">
                    <label>Secondary Voltage (V)</label>
                    <input type="number" step="1" name="secondaryV" value=")html" << in.secondaryV << R"html(" required>
                    <span class="hint">V2 (Low Voltage side)</span>
                </div>
                <div class="field">
                    <label>Core / Iron Loss (W)</label>
                    <input type="number" step="1" name="ironLoss" value=")html" << in.ironLoss << R"html(" required>
                    <span class="hint">Pi from Open-Circuit test</span>
                </div>
                <div class="field">
                    <label>Full-Load Copper Loss (W)</label>
                    <input type="number" step="1" name="fullLoadCuLoss" value=")html" << in.fullLoadCuLoss << R"html(" required>
                    <span class="hint">Pcu from Short-Circuit test</span>
                </div>
                <div class="field">
                    <label>Load Fraction (x)</label>
                    <input type="number" step="0.05" min="0.05" max="2.0" name="loadFraction" value=")html" << in.loadFraction << R"html(" required>
                    <span class="hint">0.75 = 75% of full load</span>
                </div>
                <div class="field">
                    <label>Power Factor (cos phi)</label>
                    <input type="number" step="0.01" min="0.1" max="1.0" name="powerFactor" value=")html" << in.powerFactor << R"html(" required>
                    <span class="hint">Value between 0.1 and 1.0</span>
                </div>
            </div>
            <button type="submit" class="btn">Calculate Efficiency</button>
        </form>
    </div>
)html";

    if (out) {
        h << R"html(
    <div class="panel">
        <h2>Analysis Output</h2>

        <div class="results-grid">
            <div class="stat-box">
                <div class="stat-label">Operating Efficiency</div>
                <div class="stat-value">)html" << fN(out->efficiency) << R"html(%</div>
                <div class="stat-sub">Output: )html" << fN(out->outputPowerKW) << R"html( kW at )html" << fN(in.loadFraction * 100.0, 0) << R"html(% load</div>
            </div>
            <div class="stat-box">
                <div class="stat-label">Maximum Efficiency</div>
                <div class="stat-value">)html" << fN(out->maxEfficiency) << R"html(%</div>
                <div class="stat-sub">At )html" << fN(out->maxEffLoadFraction * 100.0, 1) << R"html(% load ()html" << fN(out->maxEffKVA, 1) << R"html( kVA)</div>
            </div>
            <div class="stat-box">
                <div class="stat-label">Total Losses</div>
                <div class="stat-value">)html" << fN(out->totalLossKW, 3) << R"html( kW</div>
                <div class="stat-sub">Pi: )html" << fN(out->ironLossW, 0) << " W | Pcu: " << fN(out->copperLossW, 0) << R"html( W</div>
            </div>
            <div class="stat-box">
                <div class="stat-label">Rated Currents</div>
                <div class="stat-value">)html" << fN(out->ratedCurrentSecondary, 1) << R"html( A</div>
                <div class="stat-sub">I1: )html" << fN(out->ratedCurrentPrimary, 2) << " A | I2: " << fN(out->ratedCurrentSecondary, 1) << R"html( A</div>
            </div>
        </div>

        <div class="section-heading">Efficiency vs. Load Percentage</div>
        <div class="chart-box">
            )html" << curveSVG << R"html(
        </div>

        <div class="section-heading">Load Comparison Table</div>
        <table>
            <thead>
                <tr>
                    <th>Load (%)</th>
                    <th>Output Power (kW)</th>
                    <th>Iron Loss (W)</th>
                    <th>Copper Loss (W)</th>
                    <th>Total Loss (W)</th>
                    <th>Efficiency (%)</th>
                </tr>
            </thead>
            <tbody>
)html";
        for (const auto& row : out->loadTable) {
            bool isMatch = std::abs(row.loadPct - in.loadFraction * 100.0) < 0.1;
            h << "                <tr" << (isMatch ? " class=\"active-row\"" : "") << ">\n"
              << "                    <td>" << fN(row.loadPct, 0) << "%</td>\n"
              << "                    <td>" << fN(row.outputKW, 2) << "</td>\n"
              << "                    <td>" << fN(row.ironLossW, 1) << "</td>\n"
              << "                    <td>" << fN(row.copperLossW, 1) << "</td>\n"
              << "                    <td>" << fN(row.totalLossW, 1) << "</td>\n"
              << "                    <td>" << fN(row.efficiency, 2) << "%</td>\n"
              << "                </tr>\n";
        }
        h << R"html(
            </tbody>
        </table>

        <div class="section-heading">Step-by-Step Calculation</div>
        <ul class="steps-list">
)html";
        for (const auto& step : out->steps) {
            h << "            <li>" << escapeHtml(step) << "</li>\n";
        }
        h << R"html(
        </ul>
    </div>
)html";
    }

    h << R"html(
    <footer>
        <div class="team-heading">Project Team</div>
        <div class="team-list">
            <div class="team-item"><strong>Satvik M Hosamani</strong>Core Physics &amp; Formulas (transformer_core)</div>
            <div class="team-item"><strong>Aaditya Holla</strong>Validation &amp; SVG Plotting (svg_plotter)</div>
            <div class="team-item"><strong>Shrivijay G K</strong>HTTP Server &amp; Routing (main)</div>
            <div class="team-item"><strong>Dulip Kumar</strong>Web Interface &amp; Tables (ui_templates)</div>
        </div>
    </footer>

</div>
</body>
</html>)html";

    return h.str();
}
