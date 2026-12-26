# f28388d_lab

Personal TMS320F28388D project using all three cores (CPU1, CPU2, CM).
Code follows BARR-C:2018 and MISRA C. MISRA wins when the two conflict.

## Repository layout

| Path               | Content                                              |
|--------------------|------------------------------------------------------|
| f28388d_lab_cpu1/  | CPU1 (C28x): sources, CMakeLists.txt, CCS project    |
| f28388d_lab_cpu2/  | CPU2 (C28x): sources, CMakeLists.txt, CCS project    |
| f28388d_lab_cm/    | CM (Cortex-M4): sources, CMakeLists.txt, CCS project |
| CMakeLists.txt     | Top-level CMake file (settings shared by all cores)  |
| CMakePresets.json  | Build presets: cpu1, cpu2, cm                        |
| cmake/             | CMake toolchain files (TI C2000, TI ARM)             |
| external/emb-hal/  | Git submodule: hardware abstraction layer (emb-hal)  |
| templates/         | module.h / module.c templates (BARR-C App. B, C)     |
| tools/             | Setup, build and check scripts, git hooks            |
| docs/              | Coding rules, MISRA plan, deviations, other notes    |
| .clang-format      | Formatting rules for our own code                    |

## Required tools (versions in use)

- Code Composer Studio 12.8.1 (editing and debugging)
  - TI C2000 compiler 22.6.3.LTS (CPU1, CPU2)
  - TI ARM compiler 20.2.7.LTS (CM)
- C2000Ware 6.00.01.00 (driverlib is copied into each project; the
  installed C2000Ware is not used by the build)
- CMake 3.25 or newer (3.31.5 in use) and Ninja (1.12.1 in use)
- Git for Windows (Git Bash)
- clang-format 19.1.7
- Cppcheck 2.16.0 with the MISRA addon, and Python 3

The compilers are expected at their CCS 12.8.1 location. If they are
elsewhere, set TI_C2000_ROOT and TI_ARM_ROOT to the compiler folders.

## Setup on a new PC

1. Clone the repository with its submodules into any folder. Avoid
   spaces and non-ASCII characters in the path. Example, in C:/projects:

       git clone --recurse-submodules https://github.com/sertanaraz/f28388d_lab.git

   A plain "git clone" leaves external/emb-hal empty; step 2 fixes that.
2. REQUIRED: in Git Bash, from the repository root, run:

       tools/setup.sh

   It sets the Git options, gets the submodules, enables the hook, checks the
   tools and runs a self-test. It must end with "Setup complete."
3. CCS: open the repository folder as the workspace, then
   File -> Import -> CCS Projects and select the three project folders.
   Do not select "Copy projects into workspace": they are already there.
4. CCS preferences (Window -> Preferences, "Show advanced settings"):
   - General -> Workspace: text file encoding UTF-8, line delimiter Unix
   - General -> Editors -> Text Editors: tab width 4, insert spaces for
     tabs, print margin 80
   - C/C++ -> Code Style -> Formatter: Import
     tools/ccs_formatter_barr_c.xml and make "BARR-C" the active profile

## Build

The official build is CMake. Each core has its own build folder
(build/cpu1, build/cpu2, build/cm):

    cmake --preset cpu1           # configure (first time only)
    cmake --build --preset cpu1   # build

To build all three cores: tools/build_all.sh

The program is `build/<core>/f28388d_lab_<core>/f28388d_lab_<core>.out`.
CMake is the only build. CCS is used only to load and debug these .out
files (through a target configuration); build settings live in the
CMakeLists.txt files only.

## Daily use

- Format a file: clang-format -i <file> (own code only, never device/).
  Inside CCS: Ctrl+A, then Ctrl+Shift+F.
- Static analysis: tools/run_cppcheck.sh
- Every commit runs the pre-commit hook: build of all three cores, tab/CR,
  clang-format and Cppcheck. Emergency bypass only: git commit --no-verify
- New module: copy templates/module.h and templates/module.c, then rename.
- After git pull, run git submodule update (updates external/emb-hal).
- Never edit external/emb-hal here: change the emb-hal repository.

## Rules and exceptions

| Document | Content |
|----------|---------|
| docs/coding_rules.md | Project coding rules (adds to BARR-C and MISRA) |
| docs/gep.md | MISRA guideline enforcement plan: how each rule is checked |
| docs/deviations.md | Accepted deviations from BARR-C / MISRA |
| docs/implementation_defined.md | Compiler behaviour, extensions, assembly (Dir 1.1, 1.2, 4.2) |
| docs/abbreviations.md | Abbreviations used in names and comments |
| docs/vendor_changes.md | Changes made to C2000Ware files |

Vendor files (device/, startup_cm.c) are not reformatted and are not
analysed.

## Enforcement

- main is protected on GitHub: no direct pushes, no force pushes, no deletion.
- Every change goes through a pull request from a separate branch.
- A pull request can be merged only when the CI workflow (checks) passes.
  CI installs the TI compilers and runs the format and static analysis
  checks; it does not build yet.
- The pre-commit hook runs the build and the same checks locally before
  each commit.
