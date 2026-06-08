#!/bin/bash

conan install . --build=missing -s compiler.cppstd=20

cmake --preset conan-release
cmake --build --preset conan-release

