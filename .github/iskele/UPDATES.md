# Updating İskele

The product lives on `main`. Keep `master` free of fork-specific changes. The upstream development line can include unreleased code. Check the [official releases](https://github.com/OpenTTD/OpenTTD/releases) separately when deciding what to ship.

From a checkout of this fork, run the following command to fetch both repositories and list outstanding changes. It does not update the remote branches or the working tree.

```sh
.github/iskele/upstream.sh --check
```

To advance the mirror and prepare a review, sign in with GitHub CLI using an account with push access to this fork. Then run the following command.

```sh
.github/iskele/upstream.sh --prepare
```

This manual command fast-forwards the fork's `master` and opens a draft PR from a snapshot under `sync/openttd-*` into the fork's `main`. It never force-pushes, merges the PR, or changes the official repository. If a sync PR is open, complete it and run the command again for subsequent updates. If history is incomplete, deepen the clone before trying again.

## Before merging

1. Inspect upstream changes, particularly workflow definitions, dependencies, networking and savegame changes. Resolve conflicts on the snapshot branch.
2. Test the combined tree in a separate checkout. Configure with `cmake -S . -B build`, build with `cmake --build build`, then run `ctest --test-dir build --output-on-failure`. See [build dependencies](../../COMPILING.md).
3. Load a copy of an existing save. Check the daylight default, all other lighting modes, labels, animated sprites, terrain and a full pause/resume cycle.
4. Use **Create a merge commit** so Git retains upstream ancestry. Tag and package a tested product version separately. Updating source does not update an installed application.
