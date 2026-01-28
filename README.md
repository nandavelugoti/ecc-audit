# End-to-End ECC Hardware Auditor

A high-performance, statically-linked C utility designed to verify the integrity of the Error Correction Code (ECC) hardware chain. This tool audits the physical DRAM, Motherboard Chipset, and CPU Integrated Memory Controller (IMC) to determine if End-to-End ECC is fully operational.

## 🚀 Features
- **Cross-Platform Bridge**: Optimized for Windows and WSL using a C-to-PowerShell telemetry bridge.
- **Truth-Aware Logic**: Validates hardware by calculating real-time bit-width ratios (TotalWidth vs DataWidth) rather than relying on manufacturer strings.
- **Debug Telemetry**: Displays raw SMBIOS correction codes and IMC architecture signatures.
- **Colorized UI**: High-visibility ANSI terminal colors for instant status assessment (Cyan/Yellow/Green/Red).
- **Static & Stripped**: Built for maximum portability with zero external dependencies.

## 🛠 Installation & Building

### Prerequisites
- **Compiler**: `gcc` (via MinGW-w64 on Windows or `build-essential` on Linux/WSL).
- **Environment**: PowerShell 5.1+ (Required for hardware access on Windows/WSL).

### Build Commands
The project includes a robust Makefile to handle directory management and platform detection.

```bash
# Standard build (creates /build directory)
make

# Optimized release build (Statically linked & Stripped for size)
make release

# Run the auditor immediately
make run

# Package for distribution (Zip/Tar + Docs)
make package
