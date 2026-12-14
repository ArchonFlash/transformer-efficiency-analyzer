# Transformer Efficiency Analyzer

A C++ web application for calculating single-phase transformer losses, operating efficiency, maximum efficiency load condition, and plotting efficiency vs. load curves.

## Team Members

| Member | Name | Module | Responsibilities |
| :--- | :--- | :--- | :--- |
| **Member 1** | **Satvik M Hosamani** | `include/transformer_core.hpp`<br>`src/transformer_core.cpp` | Core electrical calculations: rated currents, losses, efficiency, maximum efficiency condition ($x_{max} = \sqrt{P_i / P_{cu}}$), load table, and calculation steps. |
| **Member 2** | **Aaditya Holla** | `include/validator.hpp`<br>`include/svg_plotter.hpp`<br>`src/svg_plotter.cpp` | Input bounds validation and pure C++ SVG graph generation for Efficiency vs. Load curves. |
| **Member 3** | **Shrivijay G K** | `src/main.cpp` | HTTP server setup (`httplib.h`), request routing (`GET /`, `POST /calculate`), and browser auto-launch. |
| **Member 4** | **Dulip Kumar** | `include/ui_templates.hpp`<br>`src/ui_templates.cpp` | HTML/CSS interface, result summary cards, load comparison table, and step-by-step display. |

## How to Run

### Option 1: Double-Click
Double-click `build.bat` in the project folder to compile and launch the dashboard.

### Option 2: Terminal
```bash
g++ -std=c++17 -O2 -Iinclude src/main.cpp src/transformer_core.cpp src/svg_plotter.cpp src/ui_templates.cpp -lws2_32 -o transformer_analyzer.exe
./transformer_analyzer.exe
```

Then open **http://localhost:8080** in your browser (opens automatically on Windows).
