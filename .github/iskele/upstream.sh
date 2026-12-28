#!/bin/sh
# Check the official development branch. Only --prepare writes to GitHub.
set -eu
case ${1:---check} in
  --check|--prepare) mode=${1:---check} ;;
  *) echo "Usage: $0 [--check|--prepare]" >&2; exit 2 ;;
esac
repo=productdevbook/OpenTTD
cd "$(git rev-parse --show-toplevel)"
git fetch --no-tags https://github.com/OpenTTD/OpenTTD.git refs/heads/master:refs/remotes/upstream/master
git fetch --no-tags "https://github.com/$repo.git" refs/heads/main:refs/remotes/origin/main refs/heads/master:refs/remotes/origin/master
tip=$(git rev-parse refs/remotes/upstream/master)
mirror=$(git rev-parse refs/remotes/origin/master)
product=$(git rev-parse refs/remotes/origin/main)
printf 'OpenTTD %s\nMirror  %s\nIskele  %s\n' "$tip" "$mirror" "$product"
if ! git merge-base --is-ancestor "$mirror" "$tip"; then
  echo 'Mirror diverged or history is incomplete. Inspect the history before syncing.' >&2
  exit 1
fi
if ! git merge-base "$tip" "$product" >/dev/null; then
  echo 'No common history available. Fetch more history before continuing.' >&2
  exit 1
fi
git log --oneline -12 "$product..$tip"
if [ "$mode" = --check ]; then
  printf 'Upstream commits pending review: %s\n' "$(git rev-list --count "$product..$tip")"
  exit 0
fi
if [ "$tip" != "$mirror" ]; then
  git -c credential.helper= -c "credential.helper=!gh auth git-credential" push "https://github.com/$repo.git" "$tip:refs/heads/master"
fi
if git merge-base --is-ancestor "$tip" "$product"; then
  echo 'All upstream commits are included.'
  exit 0
fi
branch="sync/openttd-$(git rev-parse --short=12 "$tip")"
existing=$(gh pr list -R "$repo" --base main --state open --json headRefName,url --jq '.[] | select(.headRefName | startswith("sync/openttd-")) | .url')
if [ -n "$existing" ]; then
  printf 'An integration PR is already open. Finish it first.\n%s\n' "$existing"
  exit 0
fi
git -c credential.helper= -c "credential.helper=!gh auth git-credential" push "https://github.com/$repo.git" "$tip:refs/heads/$branch"
gh pr create -R "$repo" --base main --head "$branch" --draft \
  --title "Review OpenTTD updates through $(git rev-parse --short=12 "$tip")" \
  --body "Review upstream changes through https://github.com/OpenTTD/OpenTTD/commit/$tip. Resolve conflicts on this PR branch, build the merged result and run the test suite. Verify lighting, save loading and NewGRF rendering before merging."
