#include "../include/svg_plotter.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

// ============================================================================
// Member 2: Aaditya Holla
// Module: svg_plotter.cpp
// ============================================================================

static std::string toFmt(double val, int prec = 1) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(prec) << val;
    return ss.str();
}

std::string generateEfficiencyCurveSVG(const TransformerInputs& in, const TransformerOutputs& out) {
    std::ostringstream svg;

    const int W = 680;
    const int H = 300;
    const int padL = 60;
    const int padR = 24;
    const int padT = 36;
    const int padB = 48;

    const double plotW = W - padL - padR;
    const double plotH = H - padT - padB;
    const double minX = 0.0;
    const double maxX = 140.0;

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
    svg << "  <rect width=\"100%\" height=\"100%\" fill=\"#ffffff\" rx=\"6\"/>\n";

    // Gridlines and Y-axis labels
    for (double eff = minY; eff <= maxY + 0.01; eff += yStep) {
        double yPos = mapY(eff);
        svg << "  <line x1=\"" << padL << "\" y1=\"" << yPos << "\" x2=\"" << (W - padR)
            << "\" y2=\"" << yPos << "\" stroke=\"#e2e8f0\" stroke-width=\"1\"/>\n";
        svg << "  <text x=\"" << (padL - 8) << "\" y=\"" << (yPos + 4)
            << "\" fill=\"#475569\" font-size=\"11\" text-anchor=\"end\">" << toFmt(eff, 0) << "%</text>\n";
    }

    // Gridlines and X-axis labels
    for (double pct = 0.0; pct <= maxX; pct += 20.0) {
        double xPos = mapX(pct);
        svg << "  <line x1=\"" << xPos << "\" y1=\"" << padT << "\" x2=\"" << xPos
            << "\" y2=\"" << (H - padB) << "\" stroke=\"#e2e8f0\" stroke-width=\"1\"/>\n";
        svg << "  <text x=\"" << xPos << "\" y=\"" << (H - padB + 18)
            << "\" fill=\"#475569\" font-size=\"11\" text-anchor=\"middle\">" << toFmt(pct, 0) << "%</text>\n";
    }

    // Axes
    svg << "  <line x1=\"" << padL << "\" y1=\"" << (H - padB) << "\" x2=\"" << (W - padR)
        << "\" y2=\"" << (H - padB) << "\" stroke=\"#64748b\" stroke-width=\"1.5\"/>\n";
    svg << "  <line x1=\"" << padL << "\" y1=\"" << padT << "\" x2=\"" << padL
        << "\" y2=\"" << (H - padB) << "\" stroke=\"#64748b\" stroke-width=\"1.5\"/>\n";

    // Axis titles
    double midY = padT + plotH / 2.0;
    svg << "  <text x=\"" << (padL + plotW / 2.0) << "\" y=\"" << (H - 10)
        << "\" fill=\"#1e293b\" font-size=\"12\" font-weight=\"600\" text-anchor=\"middle\">Load Percentage (%)</text>\n";
    svg << "  <text x=\"16\" y=\"" << midY
        << "\" fill=\"#1e293b\" font-size=\"12\" font-weight=\"600\" transform=\"rotate(-90 16 " << midY << ")\" text-anchor=\"middle\">Efficiency (%)</text>\n";

    auto drawCurve = [&](double pf, const std::string& color, const std::string& dash = "") {
        auto pts = calculateEfficiencyCurve(in, pf);
        svg << "  <path d=\"M ";
        bool first = true;
        for (const auto& pt : pts) {
            svg << (first ? "" : " L ") << mapX(pt.first) << " " << mapY(pt.second);
            first = false;
        }
        svg << "\" fill=\"none\" stroke=\"" << color << "\" stroke-width=\"2.2\" ";
        if (!dash.empty()) svg << "stroke-dasharray=\"" << dash << "\" ";
        svg << "/>\n";
    };

    // Reference unity PF curve & user's operating PF curve
    drawCurve(1.0, "#16a34a", "5,4");
    drawCurve(in.powerFactor, "#1d4ed8");

    // Current operating point
    double opPct = in.loadFraction * 100.0;
    if (opPct >= minX && opPct <= maxX) {
        svg << "  <circle cx=\"" << mapX(opPct) << "\" cy=\"" << mapY(out.efficiency)
            << "\" r=\"4.5\" fill=\"#1d4ed8\" stroke=\"#ffffff\" stroke-width=\"1.5\"/>\n";
    }

    // Peak efficiency point
    double peakPct = out.maxEffLoadFraction * 100.0;
    if (peakPct >= minX && peakPct <= maxX) {
        double px = mapX(peakPct);
        double py = mapY(out.maxEfficiency);
        svg << "  <circle cx=\"" << px << "\" cy=\"" << py << "\" r=\"5\" fill=\"#dc2626\" stroke=\"#ffffff\" stroke-width=\"1.5\"/>\n";
        svg << "  <text x=\"" << px << "\" y=\"" << (py - 10)
            << "\" fill=\"#dc2626\" font-size=\"11\" font-weight=\"600\" text-anchor=\"middle\">Max: "
            << toFmt(out.maxEfficiency, 2) << "%</text>\n";
    }

    // Legend
    svg << "  <g transform=\"translate(" << (W - 250) << ", 10)\">\n";
    svg << "    <line x1=\"0\" y1=\"8\" x2=\"18\" y2=\"8\" stroke=\"#1d4ed8\" stroke-width=\"2.2\"/>\n";
    svg << "    <text x=\"24\" y=\"12\" fill=\"#1e293b\" font-size=\"11\">PF = " << toFmt(in.powerFactor, 2) << "</text>\n";
    svg << "    <line x1=\"98\" y1=\"8\" x2=\"116\" y2=\"8\" stroke=\"#16a34a\" stroke-width=\"2.2\" stroke-dasharray=\"5,4\"/>\n";
    svg << "    <text x=\"122\" y=\"12\" fill=\"#1e293b\" font-size=\"11\">Unity PF (1.0)</text>\n";
    svg << "  </g>\n";

    svg << "</svg>";
    return svg.str();
}
