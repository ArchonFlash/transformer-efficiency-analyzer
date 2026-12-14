# Transformer Efficiency Analyzer

An interactive engineering dashboard for diagnosing electrical transformer losses, equivalent circuit parameters, voltage regulation, and 24-hour all-day efficiency.

## 👥 Team Responsibilities

| Member | Module | Implemented Features |
| :--- | :--- | :--- |
| **Member 1 (Electrical Modeling Lead)** | `include/transformer_core.hpp`<br>`src/transformer_core.cpp` | Rated currents, equivalent circuit parameters ($R_{eq2}, X_{eq2}, Z_{eq2}$), instantaneous efficiency ($\eta$), peak efficiency ($x_{max} = \sqrt{P_i / P_{cu}}$), voltage regulation ($\%VR$) for lagging/leading/unity PF, 24-hour all-day efficiency ($\eta_{all-day}$), multi-load sweep table, and analytical working steps. |
| **Member 2 (Analytics & Validation Lead)** | `include/svg_plotter.hpp`<br>`src/svg_plotter.cpp`<br>`include/validator.hpp` | Strict bounds & finite-number validation (including 24-hour cycle sum check), Efficiency vs. Load SVG curves, Voltage Regulation vs. Load SVG curves, and instantaneous/24h loss breakdown bar charts. |
| **Member 3 (Architecture & Server Lead)** | `src/main.cpp` | HTTP server routing (`GET /`, `POST /calculate`, `GET /health`), transformer preset profiles (`25 kVA`, `50 kVA`, `100 kVA`, `500 kVA`), parameter parsing, and pipeline orchestration. |
| **Member 4 (Interface & Design Lead)** | `include/ui_templates.hpp`<br>`src/ui_templates.cpp` | Responsive engineering dashboard UI, preset selector pills, 24-hour duty cycle editor, 5 KPI cards, equivalent circuit summary strip, load sweep table, and viva working reference list. |

## 🚀 How to Run

### Quick Start
Double-click `build.bat` in the project root directory.

### Manual Compilation
From the project folder:
```bash
g++ -std=c++17 -O2 -Iinclude src/main.cpp src/transformer_core.cpp src/svg_plotter.cpp src/ui_templates.cpp -lws2_32 -o transformer_analyzer.exe
./transformer_analyzer.exe
```

Access the dashboard at:
**http://localhost:8080**
