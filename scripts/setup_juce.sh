#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
JUCE_DIR="$ROOT_DIR/vendor/JUCE"
JUCE_TAG="8.0.6"

mkdir -p "$ROOT_DIR/vendor"

if [ -d "$JUCE_DIR/.git" ]; then
  echo "JUCE already exists at $JUCE_DIR"
  git -C "$JUCE_DIR" rev-parse --short HEAD
  exit 0
fi

git clone --depth 1 --branch "$JUCE_TAG" https://github.com/juce-framework/JUCE.git "$JUCE_DIR"

