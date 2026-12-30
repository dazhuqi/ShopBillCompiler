# Contributing

## PR branch flow

Use this sequence for every change:

| PR source | PR target | Result |
| --- | --- | --- |
| A topic branch, such as `feature/add-discount` | `develop` | Allowed |
| `develop` | `main` | Allowed |
| A topic branch | `main` | Rejected by CI |
| Any other source and target combination | Any branch | Rejected by CI |

Create topic branches from the latest `develop` branch. Send each topic branch to `develop` in a PR. After that PR is merged, promote `develop` to `main` in a separate PR. Do not send a topic branch directly to `main`.

Before using this flow for the first time, a maintainer must create the remote `develop` branch from `main` if it does not exist yet. Run this only when `origin/develop` is absent, before enabling branch protection:

```sh
git fetch origin
git push origin origin/main:refs/heads/develop
```

Then protect both branches in GitHub. This is a one-time repository setup.

## Start work

If `develop` is already available locally:

```sh
git fetch origin
git switch develop
git pull --ff-only origin develop
git switch -c feature/add-discount
```

If this is a fresh clone and there is no local `develop` branch yet:

```sh
git fetch origin
git switch --track -c develop origin/develop
git switch -c feature/add-discount
```

Choose a short branch name with a `feature/`, `fix/`, `docs/`, or `ci/` prefix. Replace `feature/add-discount` in the examples with the name for your change.

## Commit and open a PR to develop

After making and reviewing your changes:

```sh
git add path/to/changed-file
git commit -m "Add discount calculation"
git push -u origin feature/add-discount
gh pr create --base develop --head feature/add-discount --title "Add discount calculation" --body "Describe the change and how it was checked."
```

Replace `path/to/changed-file` and the sample branch and commit text with the paths and names for your change. The PR must target `develop`. Wait for the required checks and review, then merge it through GitHub.

## Promote develop to main

Once the topic PR has been merged into `develop`, update your local branch and open the promotion PR:

```sh
git fetch origin
git switch develop
git pull --ff-only origin develop
gh pr create --base main --head develop --title "Promote develop to main" --body "Promote the reviewed develop changes to main."
```

The promotion PR must use `develop` as its source and `main` as its target. Merge it through GitHub after its required checks and review pass.

If GitHub CLI is not installed, push the branch with the commands above, then create the PR in the repository's **Pull requests** page with the same source and target branches.

## Build and run tests

Install Flex, Bison, GCC, G++, and GNU Make, then run:

```sh
make
make test
```

Use `make clean` to remove generated files from `build/`.

## Repository settings

The workflow rejects PRs with the wrong source and target. It runs from the target branch, so the first PR that installs the workflow on `develop` and the first promotion that installs it on `main` are bootstrap steps. After the workflow is present on both branches, maintainers must protect `develop` and `main`, require the **Validate PR branch flow** status check, and require PRs before merging. These settings make the check block merges and prevent direct pushes from bypassing the sequence.
