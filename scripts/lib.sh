#!/bin/bash

echo "Building the library..."
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON .. -B ../build
cmake --build ../build --target Vortex 
