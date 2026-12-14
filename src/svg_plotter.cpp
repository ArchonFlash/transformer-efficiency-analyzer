#include "../include/svg_plotter.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>

// ============================================================================
// MEMBER 2: PURE C++ SVG GENERATOR IMPLEMENTATION
// Module: svg_plotter.cpp
// ============================================================================

static std::string toFmt(double val, int prec = 1) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(prec) << val;
    return ss.str();
}

std::string generateEfficiencyCurveSVG(const TransformerInputs& in, const TransformerOutputs& out) {
    std::ostringstream svg;

    const int W = 620;
    const int H = 290;
    const int padL = 58;
    const int padR = 26;
    const int padT = 36;
    const int padB = 48;

    const double plotW = W - padL - padR;
    const double plotH = H - padT - padB;
    const double minX = 0.0;
    const double maxX = 140.0;

    double effectivePF = (in.pfType == "unity") ? 1.0 : in.powerFactor;
    double minY = 85.0;
    double maxY = 100.0;
    if (out.efficiency < minY && out.efficiency > 0.0) {
        minY = std::floor(out.efficiency / 5.0) * 5.0;
    }
    if (minY < 50.0) minY = 50.0;
    double yStep = (maxY - minY > 25.0) ? 10.0 : 5.0;

    auto mapX = [&](double pct) -> double {
        return padL + ((pct - minX) / (maxX - minX)) * plotW;
    };
    auto mapY = [&](double eff) -> double {
        double clamped = std::max(minY, std::min(maxY, eff));
        return padT + (1.0 - ((clamped - minY) / (maxY - minY))) * plotH;
    };

    svg << "<svg viewBox=\"0 0 " << W << " " << H << "\" class=\"svg-chart\" xmlns=\"http://www.w3.org/2000/svg\">\n";
    svg << "  <rect width=\"100%\" height=\"100%\" fill=\"#0f172a\" rx=\"10\"/>\n";
    svg << "  <text x=\"20\" y=\"22\" fill=\"#f8fafc\" font-size=\"13\" font-weight=\"bold\">Efficiency vs. Load Curve</text>\n";

    // Horizontal Gridlines & Y-axis labels
    for (double eff = minY; eff <= maxY + 0.01; eff += yStep) {
        double yPos = mapY(eff);
        svg << "  <line x1=\"" << padL << "\" y1=\"" << yPos << "\" x2=\"" << (W - padR)
            << "\" y2=\"" << yPos << "\" stroke=\"#1e293b\" stroke-dasharray=\"3,3\" stroke-width=\"1\"/>\n";
        svg << "  <text x=\"" << (padL - 8) << "\" y=\"" << (yPos + 4)
            << "\" fill=\"#94a3b8\" font-size=\"10.5\" text-anchor=\"end\">" << toFmt(eff, 0) << "%</text>\n";
    }

    // Vertical Gridlines & X-axis labels
    for (double pct = 0.0; pct <= maxX; pct += 20.0) {
        double xPos = mapX(pct);
        svg << "  <line x1=\"" << xPos << "\" y1=\"" << padT << "\" x2=\"" << xPos
            << "\" y2=\"" << (H - padB) << "\" stroke=\"#1e293b\" stroke-dasharray=\"3,3\" stroke-width=\"1\"/>\n";
        svg << "  <text x=\"" << xPos << "\" y=\"" << (H - padB + 16)
            << "\" fill=\"#94a3b8\" font-size=\"10.5\" text-anchor=\"middle\">" << toFmt(pct, 0) << "%</text>\n";
    }

    // Axis Titles
    double midY = padT + plotH / 2.0;
    svg << "  <text x=\"" << (padL + plotW / 2.0) << "\" y=\"" << (H - 10)
        << "\" fill=\"#cbd5e1\" font-size=\"11\" font-weight=\"600\" text-anchor=\"middle\">Load Percentage (% of Rated kVA)</text>\n";
    svg << "  <text x=\"15\" y=\"" << midY
        << "\" fill=\"#cbd5e1\" font-size=\"11\" font-weight=\"600\" transform=\"rotate(-90 15 " << midY << ")\" text-anchor=\"middle\">Efficiency (%)</text>\n";

    auto drawCurve = [&](double pf, const std::string& strokeColor, const std::string& strokeDash = "") {
        auto pts = calculateEfficiencyCurve(in, pf);
        svg << "  <path d=\"M ";
        bool first = true;
        for (const auto& pt : pts) {
            double sx = mapX(pt.first);
            double sy = mapY(pt.second);
            svg << (first ? "" : " L ") << sx << " " << sy;
            first = false;
        }
        svg << "\" fill=\"none\" stroke=\"" << strokeColor << "\" stroke-width=\"2.4\" ";
        if (!strokeDash.empty()) svg << "stroke-dasharray=\"" << strokeDash << "\" ";
        svg << "/>\n";
    };

    drawCurve(1.0, "#10b981");
    drawCurve(effectivePF, "#38bdf8");
    drawCurve(0.6, "#f59e0b", "4,4");

    // Current Operating Point marker
    double opPct = in.loadFraction * 100.0;
    if (opPct >= minX && opPct <= maxX) {
        double ox = mapX(opPct);
        double oy = mapY(out.efficiency);
        svg << "  <circle cx=\"" << ox << "\" cy=\"" << oy << "\" r=\"5.5\" fill=\"#38bdf8\" stroke=\"#ffffff\" stroke-width=\"2\"/>\n";
    }

    // Peak Efficiency Point marker
    double peakPct = out.maxEffLoadFraction * 100.0;
    if (peakPct >= minX && peakPct <= maxX) {
        double px = mapX(peakPct);
        double py = mapY(out.maxEfficiency);
        svg << "  <circle cx=\"" << px << "\" cy=\"" << py << "\" r=\"5.5\" fill=\"#f43f5e\" stroke=\"#ffffff\" stroke-width=\"2\"/>\n";
        svg << "  <text x=\"" << px << "\" y=\"" << (py - 11) << "\" fill=\"#fb7185\" font-size=\"10.5\" font-weight=\"bold\" text-anchor=\"middle\">Peak ("
            << toFmt(out.maxEfficiency, 2) << "%)</text>\n";
    }

    // Legend
    svg << "  <g transform=\"translate(" << (W - 275) << ", 10)\">\n";
    svg << "    <line x1=\"0\" y1=\"8\" x2=\"16\" y2=\"8\" stroke=\"#10b981\" stroke-width=\"2.4\"/>\n";
    svg << "    <text x=\"21\" y=\"12\" fill=\"#94a3b8\" font-size=\"10\">PF 1.0</text>\n";
    svg << "    <line x1=\"66\" y1=\"8\" x2=\"82\" y2=\"8\" stroke=\"#38bdf8\" stroke-width=\"2.4\"/>\n";
    svg << "    <text x=\"87\" y=\"12\" fill=\"#38bdf8\" font-size=\"10\" font-weight=\"bold\">Op (" << toFmt(effectivePF, 2) << ")</text>\n";
    svg << "    <line x1=\"148\" y1=\"8\" x2=\"164\" y2=\"8\" stroke=\"#f59e0b\" stroke-width=\"2.4\" stroke-dasharray=\"4,4\"/>\n";
    svg << "    <text x=\"169\" y=\"12\" fill=\"#94a3b8\" font-size=\"10\">PF 0.6</text>\n";
    svg << "    <circle cx=\"215\" cy=\"8\" r=\"4\" fill=\"#f43f5e\"/>\n";
    svg << "    <text x=\"223\" y=\"12\" fill=\"#fb7185\" font-size=\"10\">Peak</text>\n";
    svg << "  </g>\n";

    svg << "</svg>";
    return svg.str();
}

std::string generateRegulationCurveSVG(const TransformerInputs& in, const TransformerOutputs& out) {
    std::ostringstream svg;

    const int W = 620;
    const int H = 290;
    const int padL = 58;
    const int padR = 26;
    const int padT = 36;
    const int padB = 48;

    const double plotW = W - padL - padR;
    const double plotH = H - padT - padB;
    const double minX = 0.0;
    const double maxX = 140.0;

    double effectivePF = (in.pfType == "unity") ? 1.0 : in.powerFactor;
    auto lagPts = calculateRegulationCurve(out, effectivePF, "lagging");
    auto unityPts = calculateRegulationCurve(out, 1.0, "unity");
    auto leadPts = calculateRegulationCurve(out, effectivePF, "leading");

    double maxVR = 2.0;
    double minVR = -2.0;
    for (const auto& pt : lagPts) maxVR = std::max(maxVR, pt.second);
    for (const auto& pt : leadPts) minVR = std::min(minVR, pt.second);
    maxVR = std::ceil(maxVR + 0.5);
    minVR = std::floor(minVR - 0.5);
    if (maxVR <= minVR) { maxVR = 5.0; minVR = -5.0; }

    auto mapX = [&](double pct) -> double {
        return padL + ((pct - minX) / (maxX - minX)) * plotW;
    };
    auto mapY = [&](double vr) -> double {
        double clamped = std::max(minVR, std::min(maxVR, vr));
        return padT + (1.0 - ((clamped - minVR) / (maxVR - minVR))) * plotH;
    };

    svg << "<svg viewBox=\"0 0 " << W << " " << H << "\" class=\"svg-chart\" xmlns=\"http://www.w3.org/2000/svg\">\n";
    svg << "  <rect width=\"100%\" height=\"100%\" fill=\"#0f172a\" rx=\"10\"/>\n";
    svg << "  <text x=\"20\" y=\"22\" fill=\"#f8fafc\" font-size=\"13\" font-weight=\"bold\">Voltage Regulation vs. Load (%VR)</text>\n";

    // Zero Regulation Baseline
    if (minVR <= 0.0 && maxVR >= 0.0) {
        double zeroY = mapY(0.0);
        svg << "  <line x1=\"" << padL << "\" y1=\"" << zeroY << "\" x2=\"" << (W - padR)
            << "\" y2=\"" << zeroY << "\" stroke=\"#64748b\" stroke-width=\"1.2\"/>\n";
    }

    // Horizontal gridlines
    double rangeVR = maxVR - minVR;
    double vrStep = (rangeVR <= 6.0) ? 1.0 : ((rangeVR <= 14.0) ? 2.0 : 4.0);
    for (double vr = std::ceil(minVR); vr <= maxVR + 0.01; vr += vrStep) {
        double yPos = mapY(vr);
        svg << "  <line x1=\"" << padL << "\" y1=\"" << yPos << "\" x2=\"" << (W - padR)
            << "\" y2=\"" << yPos << "\" stroke=\"#1e293b\" stroke-dasharray=\"3,3\" stroke-width=\"1\"/>\n";
        svg << "  <text x=\"" << (padL - 8) << "\" y=\"" << (yPos + 4)
            << "\" fill=\"#94a3b8\" font-size=\"10.5\" text-anchor=\"end\">" << toFmt(vr, 1) << "%</text>\n";
    }

    // Vertical gridlines
    for (double pct = 0.0; pct <= maxX; pct += 20.0) {
        double xPos = mapX(pct);
        svg << "  <line x1=\"" << xPos << "\" y1=\"" << padT << "\" x2=\"" << xPos
            << "\" y2=\"" << (H - padB) << "\" stroke=\"#1e293b\" stroke-dasharray=\"3,3\" stroke-width=\"1\"/>\n";
        svg << "  <text x=\"" << xPos << "\" y=\"" << (H - padB + 16)
            << "\" fill=\"#94a3b8\" font-size=\"10.5\" text-anchor=\"middle\">" << toFmt(pct, 0) << "%</text>\n";
    }

    double midY = padT + plotH / 2.0;
    svg << "  <text x=\"" << (padL + plotW / 2.0) << "\" y=\"" << (H - 10)
        << "\" fill=\"#cbd5e1\" font-size=\"11\" font-weight=\"600\" text-anchor=\"middle\">Load Percentage (% of Rated kVA)</text>\n";
    svg << "  <text x=\"15\" y=\"" << midY
        << "\" fill=\"#cbd5e1\" font-size=\"11\" font-weight=\"600\" transform=\"rotate(-90 15 " << midY << ")\" text-anchor=\"middle\">Regulation (%)</text>\n";

    auto drawRegPath = [&](const std::vector<std::pair<double, double>>& pts, const std::string& color, const std::string& dash = "") {
        svg << "  <path d=\"M ";
        bool first = true;
        for (const auto& pt : pts) {
            svg << (first ? "" : " L ") << mapX(pt.first) << " " << mapY(pt.second);
            first = false;
        }
        svg << "\" fill=\"none\" stroke=\"" << color << "\" stroke-width=\"2.4\" ";
        if (!dash.empty()) svg << "stroke-dasharray=\"" << dash << "\" ";
        svg << "/>\n";
    };

    drawRegPath(lagPts, "#f59e0b");
    drawRegPath(unityPts, "#94a3b8", "4,4");
    drawRegPath(leadPts, "#10b981");

    // Operating point pin
    double opPct = in.loadFraction * 100.0;
    if (opPct >= minX && opPct <= maxX) {
        double ox = mapX(opPct);
        double oy = mapY(out.voltageRegulationPct);
        svg << "  <circle cx=\"" << ox << "\" cy=\"" << oy << "\" r=\"5.5\" fill=\"#38bdf8\" stroke=\"#ffffff\" stroke-width=\"2\"/>\n";
        svg << "  <text x=\"" << ox << "\" y=\"" << (oy - 11) << "\" fill=\"#38bdf8\" font-size=\"10.5\" font-weight=\"bold\" text-anchor=\"middle\">Op ("
            << toFmt(out.voltageRegulationPct, 2) << "%)</text>\n";
    }

    // Legend
    svg << "  <g transform=\"translate(" << (W - 260) << ", 10)\">\n";
    svg << "    <line x1=\"0\" y1=\"8\" x2=\"16\" y2=\"8\" stroke=\"#f59e0b\" stroke-width=\"2.4\"/>\n";
    svg << "    <text x=\"21\" y=\"12\" fill=\"#f59e0b\" font-size=\"10\">Lagging</text>\n";
    svg << "    <line x1=\"74\" y1=\"8\" x2=\"90\" y2=\"8\" stroke=\"#94a3b8\" stroke-width=\"2.4\" stroke-dasharray=\"4,4\"/>\n";
    svg << "    <text x=\"95\" y=\"12\" fill=\"#94a3b8\" font-size=\"10\">Unity</text>\n";
    svg << "    <line x1=\"136\" y1=\"8\" x2=\"152\" y2=\"8\" stroke=\"#10b981\" stroke-width=\"2.4\"/>\n";
    svg << "    <text x=\"157\" y=\"12\" fill=\"#10b981\" font-size=\"10\">Leading</text>\n";
    svg << "  </g>\n";

    svg << "</svg>";
    return svg.str();
}

std::string generateLossesBreakdownSVG(const TransformerOutputs& out) {
    std::ostringstream svg;
    const int W = 620;
    const int H = 200;

    double totalW = out.ironLossW + out.copperLossW;
    double ironPct = (totalW > 0.0) ? (out.ironLossW / totalW) * 100.0 : 50.0;
    double cuPct = (totalW > 0.0) ? (out.copperLossW / totalW) * 100.0 : 50.0;

    double total24hLoss = out.allDayCoreLossKWh + out.allDayCopperLossKWh;
    double core24Pct = (total24hLoss > 0.0) ? (out.allDayCoreLossKWh / total24hLoss) * 100.0 : 50.0;
    double cu24Pct = (total24hLoss > 0.0) ? (out.allDayCopperLossKWh / total24hLoss) * 100.0 : 50.0;

    double barX = 20;
    double barW = 580;

    svg << "<svg viewBox=\"0 0 " << W << " " << H << "\" class=\"svg-chart\" xmlns=\"http://www.w3.org/2000/svg\">\n";
    svg << "  <rect width=\"100%\" height=\"100%\" fill=\"#0f172a\" rx=\"10\"/>\n";

    // Bar 1: Instantaneous Loss Distribution
    svg << "  <text x=\"20\" y=\"26\" fill=\"#f8fafc\" font-size=\"12.5\" font-weight=\"bold\">Instantaneous Losses at Operating Load ("
        << toFmt(out.totalLossKW, 3) << " kW Total)</text>\n";
    double ironBarW = (ironPct / 100.0) * barW;
    double cuBarW = (cuPct / 100.0) * barW;
    svg << "  <rect x=\"" << barX << "\" y=\"38\" width=\"" << ironBarW << "\" height=\"24\" fill=\"#8b5cf6\" rx=\"4\"/>\n";
    svg << "  <rect x=\"" << (barX + ironBarW) << "\" y=\"38\" width=\"" << cuBarW << "\" height=\"24\" fill=\"#f59e0b\" rx=\"4\"/>\n";

    svg << "  <circle cx=\"26\" cy=\"78\" r=\"5\" fill=\"#8b5cf6\"/>\n";
    svg << "  <text x=\"37\" y=\"82\" fill=\"#94a3b8\" font-size=\"11\">Constant Core Loss (Pi): <tspan fill=\"#f1f5f9\" font-weight=\"bold\">"
        << toFmt(out.ironLossW, 1) << " W (" << toFmt(ironPct, 1) << "%)</tspan></text>\n";

    svg << "  <circle cx=\"320\" cy=\"78\" r=\"5\" fill=\"#f59e0b\"/>\n";
    svg << "  <text x=\"331\" y=\"82\" fill=\"#94a3b8\" font-size=\"11\">Variable Copper Loss (Pcu): <tspan fill=\"#f1f5f9\" font-weight=\"bold\">"
        << toFmt(out.copperLossW, 1) << " W (" << toFmt(cuPct, 1) << "%)</tspan></text>\n";

    // Bar 2: 24-Hour All-Day Loss Energy Distribution
    svg << "  <text x=\"20\" y=\"118\" fill=\"#f8fafc\" font-size=\"12.5\" font-weight=\"bold\">24-Hour All-Day Loss Energy Breakdown ("
        << toFmt(total24hLoss, 2) << " kWh Lost / " << toFmt(out.allDayEnergyOutKWh, 1) << " kWh Delivered)</text>\n";
    double core24W = (core24Pct / 100.0) * barW;
    double cu24W = (cu24Pct / 100.0) * barW;
    svg << "  <rect x=\"" << barX << "\" y=\"130\" width=\"" << core24W << "\" height=\"24\" fill=\"#06b6d4\" rx=\"4\"/>\n";
    svg << "  <rect x=\"" << (barX + core24W) << "\" y=\"130\" width=\"" << cu24W << "\" height=\"24\" fill=\"#fb7185\" rx=\"4\"/>\n";

    svg << "  <circle cx=\"26\" cy=\"172\" r=\"5\" fill=\"#06b6d4\"/>\n";
    svg << "  <text x=\"37\" y=\"176\" fill=\"#94a3b8\" font-size=\"11\">24h Core Energy Loss: <tspan fill=\"#f1f5f9\" font-weight=\"bold\">"
        << toFmt(out.allDayCoreLossKWh, 2) << " kWh (" << toFmt(core24Pct, 1) << "%)</tspan></text>\n";

    svg << "  <circle cx=\"320\" cy=\"172\" r=\"5\" fill=\"#fb7185\"/>\n";
    svg << "  <text x=\"331\" y=\"176\" fill=\"#94a3b8\" font-size=\"11\">24h Copper Energy Loss: <tspan fill=\"#f1f5f9\" font-weight=\"bold\">"
        << toFmt(out.allDayCopperLossKWh, 2) << " kWh (" << toFmt(cu24Pct, 1) << "%)</tspan></text>\n";

    svg << "</svg>";
    return svg.str();
}
