#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
node art/Mugi/export.mjs --check
node art/Mugi/Tests/check.mjs
cc -std=c11 -Wall -Wextra -Werror art/Mugi/Tests/data.c -lm -o "$work/data"
"$work/data"
if [[ "$(uname -s)" == Darwin ]]; then
  sdk=$(xcrun --sdk iphoneos --show-sdk-path)
  for language in objective-c objective-c++; do
    xcrun --sdk iphoneos clang -x "$language" -fobjc-arc -fsyntax-only -Wall \
      -target arm64-apple-ios16.0 -isysroot "$sdk" art/Mugi/Tests/Native.m
  done
  xcrun --sdk macosx clang -fobjc-arc -Wall -framework Foundation -framework CoreGraphics \
    -framework QuartzCore art/Mugi/Tests/Native.m -o "$work/shape-test"
  "$work/shape-test"
fi
