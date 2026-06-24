# C++ Image Processing Library

This directory contains a C++ implementation of image processing functions that were previously written in Rust. The library provides various image manipulation functions including brightness/contrast adjustment, RGB manipulation, filters like greyscale and sepia, and effects like blur, sharpen, and vignette.

## Features

- Basic image adjustments (brightness, contrast, RGB values)
- Image transformations (rotate, greyscale, sepia, invert)
- Effects (blur, sharpen, vintage, color pop, vignette)
- Image cropping

## Building the Library

### Prerequisites

- CMake (version 3.10 or higher)
- A C++17 compatible compiler
- Emscripten SDK (for WebAssembly compilation)

### Building a Native Library

```bash
mkdir build
cd build
cmake ..
make
```

### Building for WebAssembly with Emscripten

```bash
mkdir build_wasm
cd build_wasm
emcmake cmake ..
emmake make
```

This will produce a WebAssembly module that can be used in a web application.

## Integration with JavaScript

The WebAssembly build creates JavaScript bindings that can be imported into a web application. The API mirrors the original Rust functions:

```javascript
import init, {
  update_img, rotate_right, greyscale, sepia, invert, blur_image,
  apply_color_pop, apply_vignette, apply_vintage, apply_crop
} from './image_editor_wasm.js';

// Initialize the module
await init();

// Use the functions
update_img(imageData, brightness, contrast, red, green, blue);
greyscale(imageData);
// ... and so on
```

## Function Reference

See `image_processing.h` for a complete list of available functions and their parameters.

## Performance Considerations

The C++ implementation uses similar algorithms to the Rust version but may have slightly different performance characteristics. The code has been optimized for WebAssembly compatibility while maintaining the functionality of the original Rust implementation. 