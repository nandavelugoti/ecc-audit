# End-to-End ECC Hardware Auditor

A cross-platform C utility that performs comprehensive hardware auditing to verify Error Correction Code (ECC) capability across the entire memory subsystem. This tool examines three critical layers: physical DRAM modules, motherboard chipset, and CPU integrated memory controller (IMC) to determine end-to-end ECC operational status.

## 🚀 Features
- **Multi-Platform Support**: Native hardware detection for Windows, Linux, and macOS
- **Hardware-Level Analysis**: Analyzes memory width ratios (TotalWidth vs DataWidth) and SMBIOS error correction codes
- **Real-Time Detection**: Queries live system information rather than cached data
- **Colorized Output**: ANSI color-coded table display for instant visual assessment
- **Zero Dependencies**: Statically linked binary with no external runtime requirements
- **Privilege-Aware**: Operates without root/administrator access using available system APIs
- **Professional CPU Detection**: Identifies ECC-capable processor families (Xeon, EPYC, Threadripper, etc.)

## 🛠 Installation & Building

### Prerequisites
- **Compiler**: GCC (MinGW-w64 for Windows, build-essential for Linux, Xcode Command Line Tools for macOS)
- **Platform Tools**:
  - **Windows**: PowerShell 5.1+ for WMI (`Win32_PhysicalMemory`, `Win32_BaseBoard`, `Win32_Processor`) queries
  - **Linux**: Built-in `/proc/cpuinfo`, `/sys/class/dmi/id/*` files; optional `lshw` for enhanced detection
  - **macOS**: Built-in `system_profiler` and `sysctl` commands for hardware enumeration

### Build Commands
The included Makefile provides cross-platform build automation with automatic OS detection:

```bash
# Build executable in build/ directory
make

# Create optimized release build (stripped binary)
make release

# Build and run immediately  
make run

# Create distribution archive (platform-specific .zip/.tar.gz)
make package

# Install to system PATH (Linux/macOS: /usr/local/bin, Windows: %USERPROFILE%\bin)
make install

# Remove installed binary
make uninstall

# Clean all build artifacts and packages
make clean
```

**Build Configuration**:
- Compiler flags: `-O3 -Wall -static` for optimized, portable binaries
- Output: `ecc_audit` (Linux/macOS) or `ecc_audit.exe` (Windows) in `build/` directory

## 🖥 Platform-Specific Implementation

### Windows Detection Methods
- **Memory**: `Get-CimInstance Win32_PhysicalMemory` for TotalWidth/DataWidth analysis and manufacturer/part number
- **Motherboard**: `Get-CimInstance Win32_BaseBoard` for manufacturer and product identification  
- **CPU**: `Get-CimInstance Win32_Processor` for manufacturer and model detection
- **ECC Logic**: Compares TotalWidth > DataWidth ratio and MemoryErrorCorrection codes (5/6 = ECC)

### Linux Detection Methods
- **Memory**: System vendor from `/sys/class/dmi/id/sys_vendor`, memory size from `/proc/meminfo`
- **Motherboard**: Board vendor/name from `/sys/class/dmi/id/board_*` with `lshw` fallback
- **CPU**: Vendor ID and model from `/proc/cpuinfo`, core count via `nproc`
- **ECC Logic**: Scans `dmesg` for ECC/EDAC indicators, checks `/sys/devices/system/edac/mc/`

### macOS Detection Methods  
- **Memory**: Apple system defaults with `system_profiler SPMemoryDataType` for part numbers
- **Motherboard**: Hardware model via `system_profiler SPHardwareDataType`
- **CPU**: Brand string from `sysctl machdep.cpu.brand_string`, core count from `hw.physicalcpu`
- **ECC Logic**: Limited ECC detection due to Apple hardware abstraction

## 📋 Usage

Simply run the executable after building:

```bash
# Direct execution
./build/ecc_audit        # Linux/macOS
build\ecc_audit.exe      # Windows

# Via Makefile
make run
```

## 📊 Output Analysis

The utility generates a formatted table analyzing three hardware layers:

### Hardware Layer Breakdown

| Layer | Detection Method | Active Status |
|-------|------------------|---------------|
| **DRAM (Physical)** | TotalWidth > DataWidth ratio analysis | Width: 72T/64D = ECC Active |
| **Motherboard** | SMBIOS MemoryErrorCorrection codes | Code 5/6 = ECC Support |  
| **CPU (IMC)** | Processor model signature matching | Xeon/EPYC/Threadripper/Ryzen = Pro-grade |

### Status Indicators
- **Green "Active"**: Component supports and enables ECC
- **Red "Inactive"**: Component lacks ECC capability or support is disabled
- **Technical Details**: Real-time hardware parameters and detection rationale

### Final Verdict Logic
- ✅ **PASS**: All three layers (DRAM + Motherboard + CPU) report ECC active  
- ❌ **FAIL**: Any layer reports ECC inactive or unsupported

### Example Output
```
==============================================================================
                         END-TO-END ECC HARDWARE AUDIT  
==============================================================================
LAYER              | MANUFACTURER | PRODUCT NAME                 | STATUS   | TECHNICAL DETAILS                    
---------------------------------------------------------------------------------
DRAM (Physical)    | Samsung      | M393A2K43CB2-CTD             | Active   | Width: 72T/64D | Ratio: 1.125        
Motherboard        | Supermicro   | X11SPM-TPF                   | Active   | SMBIOS Correction Code: 6 (5/6=ECC) 
CPU (IMC)          | GenuineIntel | Intel(R) Xeon(R) E-2288G     | Active   | Cores: 8 | Sig: PRO/ENT           
---------------------------------------------------------------------------------
                         FINAL VERDICT: PASS - End-to-End ECC is operational.
==============================================================================
```
