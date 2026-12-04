# Third-party components

## Runtime

The `runtime/` Git submodule points to [android32](https://github.com/aks796/android32) at the pinned revision:

`50b352cfcf5979026789c25c85d058f55acb2b62`

The submodule retains its own license and copyright notices. It is not covered by this repository's top-level license.

## Droid Sans fonts

The port includes Droid Sans system fonts under Apache License 2.0. See [droid-sans/README.md](droid-sans/README.md), [droid-sans/NOTICE.md](droid-sans/NOTICE.md) and [droid-sans/LICENSE.txt](droid-sans/LICENSE.txt).

## Adding dependencies

Before adding another third-party component:
1. inspect the upstream source and exact revision;
2. verify redistribution and modification terms;
3. record attribution and required notices;
4. document why the dependency is needed;
5. avoid committing proprietary game assets or unrelated binary files.
