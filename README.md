# End-to-End ECC Hardware Auditor

A high-performance, cross-platform C utility designed to verify the integrity of the Error Correction Code (ECC) hardware chain. This tool audits the physical DRAM, Motherboard Chipset, and CPU Integrated Memory Controller (IMC) to determine if End-to-End ECC is fully operational.

## 🚀 Features
- **Cross-Platform Support**: Works natively on Windows, Linux, and macOS with platform-specific hardware detection.
- **Truth-Aware Logic**: Validates hardware by calculating real-time bit-width ratios (TotalWidth vs DataWidth) rather than relying on manufacturer strings.
- **Debug Telemetry**: Displays raw SMBIOS correction codes and IMC architecture signatures.
- **Colorized UI**: High-visibility ANSI terminal colors for instant status assessment (Cyan/Yellow/Green/Red).
- **Static & Stripped**: Built for maximum portability with zero external dependencies.
- **Non-Privileged**: Runs without sudo/administrator privileges on most systems.

## 🛠 Installation & Building

### Prerequisites
- **Compiler**: `gcc` (via MinGW-w64 on Windows, `build-essential` on Linux, or Xcode Command Line Tools on macOS).
- **Platform Tools**:
  - **Windows**: PowerShell 5.1+ (Required for WMI hardware access).
  - **Linux**: `lshw` (optional, improves hardware detection), `dmidecode` (optional, for detailed memory info).
  - **macOS**: Built-in `system_profiler` and `sysctl` commands.

### Build Commands
The project includes a robust Makefile to handle directory management and platform detection.

```bash
# Standard build (creates /build directory)
make

# Optimized release build (Statically linked & Stripped for size)
make release

# Run the auditor immediately
make run

# Package for distribution (Creates platform-specific archives)
make package

# Install system-wide (requires sudo on Linux/macOS)
make install

# Remove from system
make uninstall

# Clean build artifacts
make clean
```

## 🖥 Platform-Specific Notes

### Windows
- Uses PowerShell's `Get-CimInstance` for WMI queries
- Detects ECC via `Win32_PhysicalMemory` total/data width comparison
- No elevated privileges required

### Linux
- Primary detection via `/proc/cpuinfo`, `/sys/class/dmi/id/*` files
- Fallback to `lshw` for hardware information (install with `sudo apt install lshw`)
- Optional: `dmidecode` with sudo for detailed memory information
- Checks kernel messages (`dmesg`) for ECC/EDAC driver loading

### macOS
- Uses `system_profiler` and `sysctl` for hardware detection  
- ECC detection is limited due to Apple's restricted hardware access
- Works best with Mac Pro and other ECC-capable Apple hardware

## 📋 Usage

Simply run the executable after building:

```bash
# Direct execution
./build/ecc_audit        # Linux/macOS
build\ecc_audit.exe      # Windows

# Via Makefile
make run
```

## 🔍 Output Interpretation

The tool provides a three-layer analysis:

1. **DRAM (Physical)**: Checks memory modules for ECC capability via bit-width analysis
2. **Motherboard**: Validates chipset ECC support via SMBIOS error correction codes  
3. **CPU (IMC)**: Identifies processor families known to support ECC (Xeon, EPYC, Threadripper, etc.)

**Final Verdict**:
- ✅ **PASS**: All three layers report ECC active
- ❌ **FAIL**: One or more layers lack ECC support
