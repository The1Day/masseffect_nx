# Third-party dependencies

The primary runtime is included as the `runtime/` git submodule, pinned to the exact android32 revision used by Dead Space NX:

`50b352cfcf5979026789c25c85d058f55acb2b62`

Do not upgrade this pin until the Mass Effect adapter builds and its integration boundary is verified. Review newer runtime revisions in a separate change.

No other submodules are currently required. Add dependencies only after:
1. inspecting the upstream repository and build integration;
2. recording an exact commit and license;
3. confirming the dependency is not already supplied by android32;
4. documenting why the dependency is required.

Do not vendor proprietary APKs, game shared libraries, or game assets.
