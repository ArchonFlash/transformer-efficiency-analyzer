#include "../include/ui_templates.hpp"
#include <sstream>
#include <iomanip>
#include <cmath>

// ============================================================================
// MEMBER 4: UI VIEW IMPLEMENTATION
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
    const std::string& regulationSVG,
    const std::string& lossSVG,
    const std::string& activePreset,
    const std::string& errorMsg
) {
    std::ostringstream h;

    auto presetClass = [&](const std::string& key) -> std::string {
        return (activePreset == key) ? "preset-pill active" : "preset-pill";
    };

    auto selectedAttr = [&](const std::string& val) -> std::string {
        return (in.pfType == val) ? " selected" : "";
    };

    h << R"html(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Transformer Efficiency Analyzer</title>
    <style>
        :root {
            --bg-main: #0b1120;
            --bg-card: #1e293b;
            --bg-card-sub: #0f172a;
            --border: #334155;
            --primary: #38bdf8;
            --primary-hover: #0284c7;
            --accent-green: #10b981;
            --accent-amber: #f59e0b;
            --accent-rose: #f43f5e;
            --accent-purple: #a78bfa;
            --text-main: #f8fafc;
            --text-muted: #94a3b8;
        }
        * { box-sizing: border-box; margin: 0; padding: 0; }
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
            background-color: var(--bg-main);
            color: var(--text-main);
            line-height: 1.5;
            padding: 24px 16px;
        }
        .container { max-width: 1140px; margin: 0 auto; }

        /* Header */
        header { text-align: center; margin-bottom: 28px; }
        .logo-badge {
            display: inline-block;
            background: rgba(56, 189, 248, 0.1);
            color: var(--primary);
            border: 1px solid rgba(56, 189, 248, 0.3);
            font-size: 0.78rem;
            font-weight: 600;
            padding: 4px 14px;
            border-radius: 9999px;
            text-transform: uppercase;
            letter-spacing: 0.06em;
            margin-bottom: 10px;
        }
        h1 { font-size: 2.2rem; font-weight: 800; color: #fff; letter-spacing: -0.02em; }
        .tagline { color: var(--text-muted); font-size: 0.98rem; margin-top: 6px; }

        /* Error Alert */
        .alert-error {
            background: rgba(244, 63, 94, 0.15);
            border: 1px solid var(--accent-rose);
            color: #fecdd3;
            padding: 14px 18px;
            border-radius: 8px;
            margin-bottom: 24px;
            font-weight: 500;
        }

        /* Cards */
        .card {
            background: var(--bg-card);
            border: 1px solid var(--border);
            border-radius: 14px;
            padding: 24px;
            margin-bottom: 24px;
            box-shadow: 0 10px 25px -5px rgba(0, 0, 0, 0.35);
        }
        .card-header {
            display: flex;
            flex-wrap: wrap;
            align-items: center;
            justify-content: space-between;
            gap: 12px;
            margin-bottom: 18px;
            border-bottom: 1px solid var(--border);
            padding-bottom: 12px;
        }
        .card-title { font-size: 1.2rem; font-weight: 700; color: #fff; display: flex; align-items: center; gap: 8px; }

        /* Presets Bar */
        .preset-bar {
            display: flex;
            flex-wrap: wrap;
            align-items: center;
            gap: 8px;
            margin-bottom: 20px;
            padding: 12px 14px;
            background: var(--bg-card-sub);
            border: 1px solid var(--border);
            border-radius: 10px;
        }
        .preset-label { font-size: 0.8rem; font-weight: 700; color: var(--text-muted); text-transform: uppercase; margin-right: 4px; }
        .preset-pill {
            text-decoration: none;
            font-size: 0.82rem;
            font-weight: 600;
            color: var(--text-muted);
            background: var(--bg-card);
            border: 1px solid var(--border);
            padding: 5px 12px;
            border-radius: 9999px;
            transition: all 0.15s ease;
        }
        .preset-pill:hover { color: #fff; border-color: var(--primary); }
        .preset-pill.active {
            background: rgba(56, 189, 248, 0.16);
            color: var(--primary);
            border-color: var(--primary);
        }

        /* Form Sections */
        .section-subhead {
            font-size: 0.82rem;
            font-weight: 700;
            text-transform: uppercase;
            letter-spacing: 0.05em;
            color: var(--primary);
            margin: 16px 0 10px 0;
        }
        .form-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 14px;
        }
        .input-group { display: flex; flex-direction: column; gap: 5px; }
        label { font-size: 0.83rem; font-weight: 600; color: var(--text-muted); }
        input[type="number"], select {
            width: 100%;
            background: var(--bg-card-sub);
            border: 1px solid var(--border);
            border-radius: 8px;
            padding: 9px 12px;
            color: #fff;
            font-size: 0.92rem;
            transition: border-color 0.15s ease;
        }
        input[type="number"]:focus, select:focus {
            outline: none;
            border-color: var(--primary);
            box-shadow: 0 0 0 3px rgba(56, 189, 248, 0.2);
        }
        .field-hint { font-size: 0.74rem; color: #64748b; }

        /* Duty Cycle Table */
        .duty-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(230px, 1fr));
            gap: 12px;
        }
        .duty-box {
            background: var(--bg-card-sub);
            border: 1px solid var(--border);
            border-radius: 10px;
            padding: 12px;
        }
        .duty-box-title { font-size: 0.78rem; font-weight: 700; color: #cbd5e1; margin-bottom: 8px; }
        .duty-row { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 8px; }
        .duty-row label { font-size: 0.72rem; }
        .duty-row input { padding: 7px 8px; font-size: 0.85rem; }

        /* Submit Button */
        .btn-submit {
            display: block;
            width: 100%;
            background: linear-gradient(135deg, #0284c7, #38bdf8);
            color: #fff;
            border: none;
            border-radius: 8px;
            padding: 13px 20px;
            font-size: 1rem;
            font-weight: 700;
            cursor: pointer;
            margin-top: 20px;
            transition: all 0.2s ease;
            text-shadow: 0 1px 2px rgba(0,0,0,0.2);
        }
        .btn-submit:hover { opacity: 0.95; transform: translateY(-1px); }

        /* KPI Stat Cards */
        .kpi-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(175px, 1fr));
            gap: 14px;
            margin-bottom: 20px;
        }
        .kpi-card {
            background: var(--bg-card-sub);
            border: 1px solid var(--border);
            border-radius: 12px;
            padding: 16px;
            position: relative;
            overflow: hidden;
        }
        .kpi-card::before { content: ''; position: absolute; top: 0; left: 0; right: 0; height: 3px; }
        .kpi-primary::before { background: var(--primary); }
        .kpi-green::before { background: var(--accent-green); }
        .kpi-amber::before { background: var(--accent-amber); }
        .kpi-rose::before { background: var(--accent-rose); }
        .kpi-purple::before { background: var(--accent-purple); }

        .kpi-label { font-size: 0.76rem; font-weight: 600; text-transform: uppercase; color: var(--text-muted); letter-spacing: 0.04em; }
        .kpi-value { font-size: 1.85rem; font-weight: 800; color: #fff; margin: 4px 0; }
        .kpi-desc { font-size: 0.78rem; color: var(--text-muted); }

        /* Equivalent Circuit Strip */
        .circuit-strip {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(160px, 1fr));
            gap: 10px;
            background: var(--bg-card-sub);
            border: 1px solid var(--border);
            border-radius: 10px;
            padding: 14px 16px;
            margin-bottom: 22px;
        }
        .circuit-item-lbl { font-size: 0.72rem; color: var(--text-muted); text-transform: uppercase; font-weight: 600; }
        .circuit-item-val { font-size: 1rem; color: #e2e8f0; font-weight: 700; font-family: 'Consolas', monospace; }

        /* Charts Layout */
        .charts-two-col {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 18px;
            margin-bottom: 18px;
        }
        @media (max-width: 860px) {
            .charts-two-col { grid-template-columns: 1fr; }
        }
        .svg-container { border-radius: 10px; overflow: hidden; border: 1px solid var(--border); margin-bottom: 18px; }
        .charts-two-col .svg-container { margin-bottom: 0; }
        .svg-chart { display: block; width: 100%; height: auto; }

        /* Data Table */
        .table-wrap { overflow-x: auto; margin-bottom: 22px; border-radius: 10px; border: 1px solid var(--border); }
        table { width: 100%; border-collapse: collapse; background: var(--bg-card-sub); font-size: 0.88rem; }
        th {
            text-align: left;
            padding: 11px 14px;
            background: rgba(51, 65, 85, 0.45);
            color: var(--primary);
            font-size: 0.78rem;
            text-transform: uppercase;
            letter-spacing: 0.04em;
            border-bottom: 1px solid var(--border);
        }
        td { padding: 10px 14px; border-bottom: 1px solid rgba(51, 65, 85, 0.45); color: #e2e8f0; font-family: 'Consolas', monospace; }
        tr:last-child td { border-bottom: none; }
        tr.highlight-row { background: rgba(56, 189, 248, 0.1); }

        /* Calculation Steps */
        .audit-list {
            background: var(--bg-card-sub);
            border: 1px solid var(--border);
            border-radius: 8px;
            padding: 14px 18px;
            list-style-type: none;
        }
        .audit-list li {
            font-family: 'Consolas', 'Courier New', monospace;
            font-size: 0.85rem;
            color: #cbd5e1;
            padding: 8px 0;
            border-bottom: 1px solid rgba(51, 65, 85, 0.45);
        }
        .audit-list li:last-child { border-bottom: none; font-weight: bold; color: var(--primary); }

        /* Team Roles Footer */
        footer {
            margin-top: 32px;
            padding: 22px;
            background: var(--bg-card);
            border: 1px solid var(--border);
            border-radius: 12px;
            text-align: center;
        }
        .team-title { font-size: 0.9rem; font-weight: 700; color: var(--primary); margin-bottom: 12px; text-transform: uppercase; letter-spacing: 0.05em; }
        .team-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(210px, 1fr));
            gap: 12px;
            font-size: 0.84rem;
            color: var(--text-muted);
        }
        .member-badge {
            background: var(--bg-card-sub);
            border: 1px solid var(--border);
            padding: 10px;
            border-radius: 8px;
        }
        .member-name { font-weight: bold; color: #fff; }
        .member-role { font-size: 0.76rem; color: var(--primary); margin-top: 2px; }
    </style>
</head>
<body>
<div class="container">

    <header>
        <span class="logo-badge">Electrical Diagnostics Suite</span>
        <h1>Transformer Efficiency Analyzer</h1>
        <p class="tagline">Equivalent Circuit Analysis, Voltage Regulation, All-Day Duty Cycle & Loss Modeling</p>
    </header>
)html";

    if (!errorMsg.empty()) {
        h << R"html(<div class="alert-error"><strong>Input Validation Error:</strong> )html"
          << escapeHtml(errorMsg) << R"html(</div>)html";
    }

    h << R"html(
    <!-- INPUT FORM CARD -->
    <div class="card">
        <div class="card-header">
            <h2 class="card-title">&#9881; Operating Parameters & Test Data</h2>
            <span style="font-size:0.84rem; color:var(--text-muted);">O.C. / S.C. & Nameplate Specification</span>
        </div>

        <div class="preset-bar">
            <span class="preset-label">Presets:</span>
            <a href="/?preset=pole25" class=")html" << presetClass("pole25") << R"html(">25 kVA Pole-Mount</a>
            <a href="/?preset=dist50" class=")html" << presetClass("dist50") << R"html(">50 kVA Distribution</a>
            <a href="/?preset=comm100" class=")html" << presetClass("comm100") << R"html(">100 kVA Commercial</a>
            <a href="/?preset=ind500" class=")html" << presetClass("ind500") << R"html(">500 kVA Industrial</a>
        </div>

        <form method="POST" action="/calculate">
            <div class="section-subhead">Nameplate & O.C. / S.C. Test Ratings</div>
            <div class="form-grid">
                <div class="input-group">
                    <label>Rated Capacity (S)</label>
                    <input type="number" step="0.1" name="ratedKVA" value=")html" << in.ratedKVA << R"html(" required>
                    <span class="field-hint">kVA</span>
                </div>
                <div class="input-group">
                    <label>Primary Voltage (V1)</label>
                    <input type="number" step="1" name="primaryV" value=")html" << in.primaryV << R"html(" required>
                    <span class="field-hint">Volts (HV Winding)</span>
                </div>
                <div class="input-group">
                    <label>Secondary Voltage (V2)</label>
                    <input type="number" step="1" name="secondaryV" value=")html" << in.secondaryV << R"html(" required>
                    <span class="field-hint">Volts (LV Winding)</span>
                </div>
                <div class="input-group">
                    <label>Iron / Core Loss (Pi)</label>
                    <input type="number" step="1" name="ironLoss" value=")html" << in.ironLoss << R"html(" required>
                    <span class="field-hint">Watts (Open-Circuit Test)</span>
                </div>
                <div class="input-group">
                    <label>Full-Load Cu Loss (Pcu,fl)</label>
                    <input type="number" step="1" name="fullLoadCuLoss" value=")html" << in.fullLoadCuLoss << R"html(" required>
                    <span class="field-hint">Watts (Short-Circuit Test)</span>
                </div>
                <div class="input-group">
                    <label>Nameplate Impedance (%Z)</label>
                    <input type="number" step="0.1" min="0.5" max="25" name="impedancePct" value=")html" << in.impedancePct << R"html(" required>
                    <span class="field-hint">Typical: 3.5% - 6.0%</span>
                </div>
            </div>

            <div class="section-subhead">Instantaneous Load Condition</div>
            <div class="form-grid">
                <div class="input-group">
                    <label>Operating Load Fraction (x)</label>
                    <input type="number" step="0.05" min="0.05" max="2.0" name="loadFraction" value=")html" << in.loadFraction << R"html(" required>
                    <span class="field-hint">0.75 = 75% of Rated kVA</span>
                </div>
                <div class="input-group">
                    <label>Power Factor (cos &phi;)</label>
                    <input type="number" step="0.01" min="0.1" max="1.0" name="powerFactor" value=")html" << in.powerFactor << R"html(" required>
                    <span class="field-hint">0.10 to 1.00</span>
                </div>
                <div class="input-group">
                    <label>Power Factor Type</label>
                    <select name="pfType">
                        <option value="lagging")html" << selectedAttr("lagging") << R"html(>Lagging (Inductive)</option>
                        <option value="unity")html" << selectedAttr("unity") << R"html(>Unity (Resistive, PF=1)</option>
                        <option value="leading")html" << selectedAttr("leading") << R"html(>Leading (Capacitive)</option>
                    </select>
                    <span class="field-hint">Controls %VR sign</span>
                </div>
            </div>

            <div class="section-subhead">24-Hour All-Day Duty Cycle Profile (Sum = 24 Hours)</div>
            <div class="duty-grid">
)html";

    const char* blockNames[4] = {"Block 1 (Peak)", "Block 2 (Daytime)", "Block 3 (Evening)", "Block 4 (Off-Peak)"};
    for (int i = 0; i < 4; ++i) {
        double hrs = (i < static_cast<int>(in.dutyCycle.size())) ? in.dutyCycle[i].hours : 6.0;
        double lf  = (i < static_cast<int>(in.dutyCycle.size())) ? in.dutyCycle[i].loadFraction : 0.5;
        double pf  = (i < static_cast<int>(in.dutyCycle.size())) ? in.dutyCycle[i].powerFactor : 0.8;
        h << "                <div class=\"duty-box\">\n"
          << "                    <div class=\"duty-box-title\">" << blockNames[i] << "</div>\n"
          << "                    <div class=\"duty-row\">\n"
          << "                        <div class=\"input-group\"><label>Hours</label><input type=\"number\" step=\"0.5\" min=\"0\" max=\"24\" name=\"h" << i << "\" value=\"" << hrs << "\" required></div>\n"
          << "                        <div class=\"input-group\"><label>Load x</label><input type=\"number\" step=\"0.05\" min=\"0\" max=\"2\" name=\"l" << i << "\" value=\"" << lf << "\" required></div>\n"
          << "                        <div class=\"input-group\"><label>PF</label><input type=\"number\" step=\"0.05\" min=\"0.1\" max=\"1\" name=\"pf" << i << "\" value=\"" << pf << "\" required></div>\n"
          << "                    </div>\n"
          << "                </div>\n";
    }

    h << R"html(
            </div>
            <button type="submit" class="btn-submit">&#9889; Compute Performance &amp; Generate Diagnostics</button>
        </form>
    </div>
)html";

    if (out) {
        h << R"html(
    <!-- RESULTS DASHBOARD -->
    <div class="card">
        <div class="card-header">
            <h2 class="card-title">&#128202; Performance Diagnostics</h2>
            <span style="font-size:0.84rem; color:var(--accent-green); font-weight:600;">Analysis Complete</span>
        </div>

        <div class="kpi-grid">
            <div class="kpi-card kpi-primary">
                <div class="kpi-label">Operating Efficiency</div>
                <div class="kpi-value">)html" << fN(out->efficiency) << R"html(<span style="font-size:1.1rem;">%</span></div>
                <div class="kpi-desc">At )html" << fN(in.loadFraction * 100.0, 0) << R"html(% Load ()html" << fN(out->outputPowerKW) << R"html( kW)</div>
            </div>
            <div class="kpi-card kpi-green">
                <div class="kpi-label">Peak Efficiency (&eta; max)</div>
                <div class="kpi-value">)html" << fN(out->maxEfficiency) << R"html(<span style="font-size:1.1rem;">%</span></div>
                <div class="kpi-desc">Optimal Load: )html" << fN(out->maxEffLoadFraction * 100.0, 1) << R"html(% ()html" << fN(out->maxEffKVA, 1) << R"html( kVA)</div>
            </div>
            <div class="kpi-card kpi-amber">
                <div class="kpi-label">Voltage Regulation</div>
                <div class="kpi-value">)html" << fN(out->voltageRegulationPct) << R"html(<span style="font-size:1.1rem;">%</span></div>
                <div class="kpi-desc">Terminal V2: )html" << fN(out->terminalSecondaryV, 1) << R"html( V ()html" << escapeHtml(in.pfType) << R"html()</div>
            </div>
            <div class="kpi-card kpi-purple">
                <div class="kpi-label">All-Day Efficiency</div>
                <div class="kpi-value">)html" << fN(out->allDayEfficiency) << R"html(<span style="font-size:1.1rem;">%</span></div>
                <div class="kpi-desc">24h Output: )html" << fN(out->allDayEnergyOutKWh, 1) << R"html( kWh</div>
            </div>
            <div class="kpi-card kpi-rose">
                <div class="kpi-label">Operating Losses</div>
                <div class="kpi-value">)html" << fN(out->totalLossKW, 3) << R"html(<span style="font-size:1.1rem;">kW</span></div>
                <div class="kpi-desc">Pi: )html" << fN(out->ironLossW, 0) << "W | Pcu: " << fN(out->copperLossW, 0) << R"html(W</div>
            </div>
        </div>

        <!-- EQUIVALENT CIRCUIT PARAMETERS -->
        <div class="circuit-strip">
            <div><div class="circuit-item-lbl">Turns Ratio (V1/V2)</div><div class="circuit-item-val">)html" << fN(out->turnsRatio, 2) << R"html(:1</div></div>
            <div><div class="circuit-item-lbl">Rated Currents (I1 / I2)</div><div class="circuit-item-val">)html" << fN(out->ratedCurrentPrimary, 1) << " A / " << fN(out->ratedCurrentSecondary, 1) << R"html( A</div></div>
            <div><div class="circuit-item-lbl">Eq. Resistance (Req2)</div><div class="circuit-item-val">)html" << fN(out->reqSecondaryOhm, 4) << R"html( &Omega;</div></div>
            <div><div class="circuit-item-lbl">Eq. Reactance (Xeq2)</div><div class="circuit-item-val">)html" << fN(out->xeqSecondaryOhm, 4) << R"html( &Omega;</div></div>
            <div><div class="circuit-item-lbl">Eq. Impedance (Zeq2)</div><div class="circuit-item-val">)html" << fN(out->zeqSecondaryOhm, 4) << R"html( &Omega;</div></div>
        </div>

        <!-- CHARTS SECTION -->
        <div class="charts-two-col">
            <div class="svg-container">)html" << curveSVG << R"html(</div>
            <div class="svg-container">)html" << regulationSVG << R"html(</div>
        </div>
        <div class="svg-container">)html" << lossSVG << R"html(</div>

        <!-- LOAD SWEEP TABLE -->
        <h3 style="margin-bottom:10px; font-size:1.05rem; color:#fff;">&#128203; Load Sweep Characteristics</h3>
        <div class="table-wrap">
            <table>
                <thead>
                    <tr>
                        <th>Load (%)</th>
                        <th>Output (kW)</th>
                        <th>Core Loss (W)</th>
                        <th>Copper Loss (W)</th>
                        <th>Total Loss (W)</th>
                        <th>Efficiency (%)</th>
                        <th>Regulation (%VR)</th>
                    </tr>
                </thead>
                <tbody>
)html";
        for (const auto& row : out->sweepTable) {
            bool isNearOp = std::abs(row.loadPct - in.loadFraction * 100.0) < 0.1;
            h << "                    <tr" << (isNearOp ? " class=\"highlight-row\"" : "") << ">\n"
              << "                        <td>" << fN(row.loadPct, 0) << "%</td>\n"
              << "                        <td>" << fN(row.outputKW, 2) << "</td>\n"
              << "                        <td>" << fN(row.ironLossW, 1) << "</td>\n"
              << "                        <td>" << fN(row.copperLossW, 1) << "</td>\n"
              << "                        <td>" << fN(row.totalLossW, 1) << "</td>\n"
              << "                        <td>" << fN(row.efficiency, 2) << "%</td>\n"
              << "                        <td>" << fN(row.voltageRegPct, 2) << "%</td>\n"
              << "                    </tr>\n";
        }

        h << R"html(
                </tbody>
            </table>
        </div>

        <!-- STEP BY STEP AUDIT TRAIL -->
        <h3 style="margin-bottom:10px; font-size:1.05rem; color:#fff;">&#128209; Step-by-Step Analytical Working (Viva Reference)</h3>
        <ul class="audit-list">
)html";
        for (const auto& step : out->calculationSteps) {
            h << "            <li>" << escapeHtml(step) << "</li>\n";
        }
        h << R"html(
        </ul>
    </div>
)html";
    }

    h << R"html(
    <footer>
        <div class="team-title">Engineering Development Team</div>
        <div class="team-grid">
            <div class="member-badge">
                <div class="member-name">Member 1</div>
                <div class="member-role">Electrical Modeling Engine (transformer_core)</div>
            </div>
            <div class="member-badge">
                <div class="member-name">Member 2</div>
                <div class="member-role">Validation &amp; SVG Vector Graphics (svg_plotter)</div>
            </div>
            <div class="member-badge">
                <div class="member-name">Member 3</div>
                <div class="member-role">HTTP Server &amp; Routing (main)</div>
            </div>
            <div class="member-badge">
                <div class="member-name">Member 4</div>
                <div class="member-role">UI Dashboard &amp; Reporting (ui_templates)</div>
            </div>
        </div>
    </footer>

</div>
</body>
</html>)html";

    return h.str();
}
