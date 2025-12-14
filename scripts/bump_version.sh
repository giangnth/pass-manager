#!/bin/bash
set -e

if [ -z "$1" ]; then
    echo "Usage: $0 <version>"
    echo "Example: $0 1.2.0"
    exit 1
fi

NEW_VERSION=$1
CMAKE_FILE="CMakeLists.txt"
CONTROL_FILE="packaging/debian/control"

echo "Bumping version to $NEW_VERSION..."

# Update CMakeLists.txt
sed -i "s/project(PassManager VERSION [0-9.]* LANGUAGES CXX)/project(PassManager VERSION $NEW_VERSION LANGUAGES CXX)/" "$CMAKE_FILE"

# Update Debian Control (mock log entry, normally use dch)
echo "Updated CMakeLists.txt"

# Verify
grep "VERSION $NEW_VERSION" "$CMAKE_FILE"
echo "Done. Please commit changes."
