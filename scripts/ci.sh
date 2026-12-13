#!/usr/bin/env bash
# Local CI pipeline for the hello service.
# Usage (from anywhere in the repo):  ./scripts/ci.sh
# Stages: 1 vet and test, 2 build image, 3 scan image, 4 load image into the k3d cluster.
set -euo pipefail                       # stop on any error, unset variable or failed pipe
cd "$(git rev-parse --show-toplevel)"   # always run from the repository root

IMAGE="local/hello"
TAG="$(git rev-parse --short HEAD)"     # the image tag is the commit it was built from
CLUSTER="lab"

# Refuse to build uncommitted code, otherwise the tag would lie about the content.
if [[ -n "$(git status --porcelain -- . ':!k8s')" ]]; then
  echo "Uncommitted changes outside k8s/. Commit first, then run again." >&2
  exit 1
fi

echo "==> 1/4 vet and test"
go vet ./...
go test ./...

echo "==> 2/4 build $IMAGE:$TAG"
docker build -t "$IMAGE:$TAG" .

echo "==> 3/4 scan for HIGH and CRITICAL vulnerabilities"
trivy image --severity HIGH,CRITICAL --exit-code 0 "$IMAGE:$TAG"   # --exit-code 1 makes findings fail the build

echo "==> 4/4 load the image into k3d cluster '$CLUSTER'"
k3d image import "$IMAGE:$TAG" -c "$CLUSTER"
echo "$TAG" > .last-build               # deploy-dev.sh reads this (ignored by Git)

echo "Built and loaded $IMAGE:$TAG. Next: ./scripts/deploy-dev.sh"