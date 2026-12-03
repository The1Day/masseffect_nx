# Implementation roadmap

The work is split into verifiable milestones. Later milestones depend on evidence from earlier ones.

## M0 — Source and interface audit

- [ ] Inspect the actual android32 tree, build scripts, exported interfaces, and dependency model.
- [ ] Inspect the actual Dead Space NX tree and identify its android32 integration boundary.
- [ ] Inspect the Mass Effect Vita startup path, JNI bridge, patches, assets, and platform dependencies.
- [ ] Verify the user-provided APK identity and native library metadata.
- [ ] Inventory required game data and confirm the expected directory layout.
- [ ] Pin audited upstream commits and document licensing/provenance.

**Exit criteria:** a source-backed integration map, dependency revisions, and a documented list of unresolved runtime requirements.

## M1 — Minimal Switch adapter shell

- [ ] Create the project structure expected by the selected android32 integration.
- [ ] Add a minimal Mass Effect-specific adapter with no proprietary game binaries.
- [ ] Build the shell using the documented toolchain and build scripts.
- [ ] Record exact commands, toolchain versions, and output artifacts.

**Exit criteria:** reproducible build of the adapter/shell. This is not yet a game boot.

## M2 — Original library loading and basic platform glue

- [ ] Connect the original ARM32 game library through android32's supported loader path.
- [ ] Implement only the Mass Effect-specific JNI/application pieces that are missing from android32.
- [ ] Resolve required imports systematically; maintain a symbol/API inventory.
- [ ] Capture startup logs and classify failures.

**Exit criteria:** game library loads and reaches a known initialization milestone, with logs.

## M3 — EA/engine initialization and assets

- [ ] Port the exact required EA/engine startup sequence.
- [ ] Provide the expected asset/resource paths without committing the assets.
- [ ] Verify resource opening and first scene/menu initialization.
- [ ] Document any game-specific compatibility patches and their evidence.

**Exit criteria:** stable progress through engine initialization with required resources available.

## M4 — Graphics, audio, and input

- [ ] Verify required GLES/EGL functionality against the android32 backend.
- [ ] Verify EA audio initialization and connect it to the available audio backend.
- [ ] Map Switch controller input to the game's expected controls.
- [ ] Verify pause/resume and lifecycle behavior.

**Exit criteria:** usable input, rendering, and audio in a repeatable test scene/menu.

## M5 — Main menu and gameplay

- [ ] Reach the main menu consistently.
- [ ] Verify gamepad navigation and all essential UI flows.
- [ ] Start and complete representative gameplay sections.
- [ ] Investigate stability, save/load, performance, and memory behavior.

**Exit criteria:** documented working gameplay scope with known limitations.

## M6 — Packaging and release preparation

- [ ] Add reproducible NRO build/package steps after the app integration is stable.
- [ ] Document required user-provided game files and installation paths.
- [ ] Add version/build metadata and troubleshooting documentation.
- [ ] Verify that no proprietary game data is included in release artifacts or Git history.

**Exit criteria:** reproducible package and clear user setup instructions.

## Progress policy

A milestone is complete only when its exit criteria are met and the evidence is recorded in [Build status](BUILD_STATUS.md). A successful compile does not imply successful library loading, menu boot, or gameplay.
