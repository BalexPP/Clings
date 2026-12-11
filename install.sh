#!/usr/bin/env bash
# Build the C-lings exercise runner in this directory.
# The repository is already cloned; this script does not clone or delete sources.

set -euo pipefail

cd "$(dirname "$0")"

echo "Let's get you set up with C-lings!"
echo "Checking requirements..."

if command -v gcc >/dev/null 2>&1; then
    CC=gcc
    echo "GCC is installed."
elif command -v clang >/dev/null 2>&1; then
    CC=clang
    echo "Clang is installed."
else
    echo "Install GCC or Clang, then run this script again."
    exit 1
fi

echo "Building the exercise runner..."
"$CC" -std=c11 -Wall -Wextra -Werror -o compile compile.c

echo
echo "All done. Start the exercises with:"
echo "  ./compile watch"
echo
echo "Check every exercise without the prompts with:"
echo "  ./compile verify"
