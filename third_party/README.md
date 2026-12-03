# Third-party dependencies

This directory is reserved for external dependencies and audited upstream submodules.

No submodules are added in the initial scaffold. Add them only after:

1. inspecting the upstream repository and build integration;
2. selecting and recording an exact commit;
3. reviewing the applicable license and attribution requirements;
4. confirming that the dependency belongs in this repository rather than being provided by the android32 build environment.

Expected primary runtime dependency: **android32**.

Do not vendor proprietary APKs, game shared libraries, or game assets here. Reference repositories are documented in [docs/REFERENCE_PROJECTS.md](../docs/REFERENCE_PROJECTS.md).
