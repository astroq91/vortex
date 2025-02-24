#!/bin/bash

# Compiles all shaders used by the examples.

cd ../examples/resources/shaders
mkdir -p bin

for file in *.{vert,frag}; do 
    if [ -f "$file" ]; then
        filename=$(basename "$file")
        echo "Compiling $file..."
        glslc "$file" -o "bin/${filename}"
    fi
done
