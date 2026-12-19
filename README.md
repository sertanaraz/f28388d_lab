# f28388d_lab

Personal TMS320F28388D project using all three cores (CPU1, CPU2, CM).
Code follows BARR-C:2018 and MISRA C. MISRA wins when the two conflict.

## Repository layout

| Path               | Content                                              |
|--------------------|------------------------------------------------------|
| f28388d_lab_cpu1/  | CCS project, CPU1 (C28x)                             |
| f28388d_lab_cpu2/  | CCS project, CPU2 (C28x)                             |
| f28388d_lab_cm/    | CCS project, CM (Cortex-M4)                          |
| templates/         | module.h / module.c templates (BARR-C App. B, C)     |
| tools/             | Setup script, formatter profile, Cppcheck, git hooks |
| docs/              | Deviations and vendor file changes                   |
| .clang-format      | Formatting rules for our own code                    |

## Required tools (versions in use)

- Code Composer Studio 12.8.1
  - TI C2000 compiler 22.6.3.LTS (CPU1, CPU2)
  - TI ARM compiler 20.2.7.LTS (CM)
- C2000Ware 6.00.01.00 (driverlib is copied into each project; the
  installed C2000Ware is not used by the build)
- Git for Windows (Git Bash)
- clang-format 19.1.7
- Cppcheck 2.16.0 with the MISRA addon, and Python 3

## Setup on a new PC

1. Clone the repository to any folder. Avoid spaces and non-ASCII
   characters in the path (example: C:/projects/f28388d_lab).
2. REQUIRED: in Git Bash, from the repository root, run:

       tools/setup.sh

   It sets the Git options, enables the pre-commit hook, checks the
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

## Daily use

- Build: in CCS, build each project with its *_FLASH configuration.
- Format a file: clang-format -i <file> (own code only, never device/).
  Inside CCS: Ctrl+A, then Ctrl+Shift+F.
- Static analysis: tools/run_cppcheck.sh
- Every commit runs the pre-commit hook (tab/CR, clang-format, Cppcheck).
  Emergency bypass only: git commit --no-verify
- New module: copy templates/module.h and templates/module.c, then rename.

## Rules and exceptions

- Deviations from BARR-C / MISRA: docs/deviations.md
- Vendor files (device/, startup_cm.c) are not reformatted.
  Changes made to them: docs/vendor_changes.md

## Enforcement

- main is protected on GitHub: no direct pushes, no force pushes, no deletion.
- Every change goes through a pull request from a separate branch.
- A pull request can be merged only when the CI workflow (checks) passes.
- The pre-commit hook runs the same checks locally before each commit.
