# WebAssembly Integration Guide

This guide explains how to build the C++ image processing code to WebAssembly and integrate it with the React application.

## Prerequisites

- [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html)
- CMake (version 3.10 or higher)

## Building the WebAssembly Module

1. Navigate to the CPP directory:
   ```bash
   cd CPP
   ```

2. Create a build directory for WebAssembly:
   ```bash
   mkdir -p build_wasm
   cd build_wasm
   ```

3. Configure the build with Emscripten:
   ```bash
   emcmake cmake ..
   ```

4. Build the WebAssembly module:
   ```bash
   emmake make
   ```

5. Copy the generated files to the wasm_pkg directory:
   ```bash
   cp image_editor_wasm.js image_editor_wasm.wasm ../../wasm_pkg/
   ```

## Alternative: Using Docker for Building

If you don't want to install Emscripten locally, you can use Docker:

```bash
docker run --rm -v $(pwd):/src emscripten/emsdk bash -c "cd /src/CPP && mkdir -p build_wasm && cd build_wasm && emcmake cmake .. && emmake make && cp image_editor_wasm.js image_editor_wasm.wasm ../../wasm_pkg/"
```

## Integration with React

The React application is already configured to use the WebAssembly module from the `wasm_pkg` directory. The import statement in `src/Components/Editor.jsx` looks for:

```javascript
import init, {
    update_img, rotate_right, greyscale, sepia, invert, blur_image,
    apply_color_pop, apply_vignette, apply_vintage, apply_crop
} from "./../../wasm_pkg/image_editor_wasm.js"
```

All function calls have been updated to include the data length parameter required by the C++ implementation.

## Troubleshooting

1. **Module not found error**: Make sure the WebAssembly files are correctly copied to the `wasm_pkg` directory.

2. **Function signature mismatch**: If you see errors about function signatures, check that the C++ functions match the JavaScript imports.

3. **Memory access errors**: WebAssembly has strict memory boundaries. Make sure all array accesses are within bounds.

4. **Building errors**: If you encounter errors during the build process, check that Emscripten is properly installed and your C++ code is compatible with WebAssembly.

## Current Status

A placeholder JavaScript file has been created in `wasm_pkg/image_editor_wasm.js` that exports all the required functions. This allows the application to run while you're building the actual WebAssembly module. Once you've built the real module, replace this placeholder file with the compiled version. 