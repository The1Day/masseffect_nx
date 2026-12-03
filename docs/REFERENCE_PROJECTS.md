# Reference projects and intended use

This file records the upstream projects that inform the port. Revisions are intentionally **not pinned yet**: first inspect the repositories, select compatible revisions, and record their commit hashes before integrating them.

| Project | Repository | Intended use | Not its role |
|---|---|---|---|
| android32 | https://github.com/aks796/android32 | ARM32 Android runtime on Horizon OS | Not a game-specific Mass Effect adapter |
| Dead Space NX | https://github.com/hazevauks/deadspace_nx | Primary structural/integration reference for an Android32-backed Switch port | Not proof that Mass Effect has the same JNI/API requirements |
| Mass Effect Vita | https://github.com/v-atamanenko/masseffect-vita | Mass Effect startup, game-specific JNI glue, resource handling, compatibility patches | Not the runtime to transplant wholesale to Switch |
| Mass Effect Infiltrator Revived | https://github.com/RedMemories/MassEffectInfiltratorRevived | Supplementary game-specific research | Not the target runtime |
| Mass Effect native ARM | https://github.com/EapRules/masseffect-native-arm | Supplementary native ARM startup/debugging comparison | Not the Switch platform foundation |
| Modern Combat 4 NX | https://github.com/Kaays/mc4_nx | Additional example of Android32 game integration on Switch | Not the source of Mass Effect game logic |

## Audit checklist

Before adding a project as a submodule or copying code:

- [ ] Fetch the exact repository tree and inspect its current build system.
- [ ] Record the selected commit SHA and license.
- [ ] Identify any nested submodules and their revisions.
- [ ] Locate the actual android32 integration boundary in the example port.
- [ ] Separate portable game logic from Vita/Switch-specific platform code.
- [ ] Identify code that can be reused, code that must be adapted, and code that must not be copied.
- [ ] Record every imported implementation and its upstream path.

## Source revision log

| Component | Selected revision | Audit status |
|---|---|---|
| android32 | TBD | Not yet pinned |
| Dead Space NX | TBD | Not yet pinned |
| Mass Effect Vita | TBD | Not yet pinned |
| Supplementary references | TBD | Not yet pinned |

Do not treat a repository's current default branch as a stable dependency. Pin exact commits after compatibility and license review.
