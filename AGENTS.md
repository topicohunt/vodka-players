# Working on VODKA Players

VODKA Players is a Windows x64 profile picker for VODKA with a VISE pause plugin. Read README.md, docs/ARCHITECTURE.md and docs/DATA.md before changing persistence or input. The public support languages are English and Russian.

Use a Linux checkout and the steps in docs/BUILD.md. Run bash scripts/build.sh followed by bash scripts/test.sh. VISE_ZIP can point to an existing matching archive. Do not weaken the bundle integrity check. Keep game files, local user IDs, saves, screenshots of real accounts and binaries out of commits.

The Windows UI and the in-game plugin share translations from src/i18n.txt. Change this file instead of generated headers. Keep the active profile visible and the default restart answer negative. Do not overwrite custom names, recycle profile directories, copy story progress, or remove other plugins. Preserve the on-disk catalog and shared mapping contracts. Cover fixes with a focused regression test.

Describe which checks ran. Label simulation results separately from in-game observations. Releases and upstream publication are maintainer actions.
