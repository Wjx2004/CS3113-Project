#!/bin/zsh
cd "$(dirname "$0")" || exit 1
make || exit 1
./raylib_app
