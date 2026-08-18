#!/usr/bin/env bash
#
# Fetches the Limine bootloader binary release used to make ABN OS bootable.
#
# The binaries are NOT vendored in this repository (only include/limine.h and
# the license are). They are downloaded into build/limine, which is ignored by
# git, and the small 'limine' host utility is built there.
set -euo pipefail

LIMINE_BRANCH="${LIMINE_BRANCH:-v8.x-binary}"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEST_DIR="${ROOT_DIR}/build/limine"

if [ -x "${DEST_DIR}/limine" ]; then
    echo "limine: already present in ${DEST_DIR}"
    exit 0
fi

mkdir -p "${ROOT_DIR}/build"
rm -rf "${DEST_DIR}"

echo "limine: cloning ${LIMINE_BRANCH} into ${DEST_DIR}"
git clone --depth=1 --branch "${LIMINE_BRANCH}" \
    https://github.com/limine-bootloader/limine.git "${DEST_DIR}"

echo "limine: building host utility"
make -C "${DEST_DIR}"

echo "limine: ready"
