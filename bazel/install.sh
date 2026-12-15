#!/usr/bin/env bash
# Installs Flake Personalization Manager from a Bazel build. Run it through
# Bazel:
#
#   bazel run //:install -- [options]
#   bazel build //:install && sudo bazel-bin/install [options]
#
# Options:
#   --prefix=DIR   installation prefix (default: /usr/local)
#   --destdir=DIR  stage the files under DIR, as DESTDIR does for make
set -euo pipefail

prefix=/usr/local
destdir=
for arg in "$@"; do
  case "$arg" in
    --prefix=*) prefix="${arg#*=}" ;;
    --destdir=*) destdir="${arg#*=}" ;;
    -h|--help) sed -n '2,9s/^# \{0,1\}//p' "$0"; exit 0 ;;
    *) echo "install: unknown option: $arg" >&2; exit 64 ;;
  esac
done

# `bazel run` starts us inside the runfiles tree; bazel-bin/install does not.
runfiles="${RUNFILES_DIR:-$0.runfiles}"
src="$runfiles/_main/src/flake_personalization_manager"
if [[ ! -x "$src" ]]; then
  echo "install: no build found in $src; run this through Bazel (see above)" >&2
  exit 1
fi

resolve() {
  case "$1" in
    /*|'') printf '%s' "$1" ;;
    *) printf '%s/%s' "${BUILD_WORKING_DIRECTORY:-$PWD}" "$1" ;;
  esac
}
destdir="$(resolve "$destdir")"
root="$destdir$prefix"

install -Dm755 "$src" "$root/bin/flake-personalization-manager"

echo "Installed flake-personalization-manager to $root"
