#ifdef __EMSCRIPTEN__
#include <emscripten/bind.h>
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#define EMSCRIPTEN_BINDINGS(x)
#endif

#include "image_processing.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdint>

using namespace std;

#ifdef __EMSCRIPTEN__
using namespace emscripten;
#endif

template<typename T>
T clamp(T value, T min, T max) {
    return (value < min) ? min : ((value > max) ? max : value);
}

uint8_t rangedAdd(uint8_t target, int8_t value) {
    int16_t val = static_cast<int16_t>(target) + static_cast<int16_t>(value);
    if (val < 0) {
        return 0;
    } else if (val > 255) {
        return 255;
    } else {
        return static_cast<uint8_t>(val);
    }
}

void adjustChannels(uint8_t* data, size_t length, int8_t redValue, int8_t greenValue, int8_t blueValue) {
    for (size_t i = 0; i < length; i += 4) {
        data[i] = rangedAdd(data[i], redValue);
        data[i + 1] = rangedAdd(data[i + 1], greenValue);
        data[i + 2] = rangedAdd(data[i + 2], blueValue);
    }
}

void handleBrightness(uint8_t* data, size_t length, int8_t value) {
    adjustChannels(data, length, value, value, value);
}

void handleRGB(uint8_t* data, size_t length, int8_t redValue, int8_t greenValue, int8_t blueValue) {
    adjustChannels(data, length, redValue, greenValue, blueValue);
}

uint8_t adjustContrast(uint8_t value, float contrastFactor) {
    float midpoint = 128.0f;
    float newValue = midpoint + (value - midpoint) * contrastFactor;
    return static_cast<uint8_t>(clamp(newValue, 0.0f, 255.0f));
}

void handleContrast(uint8_t* data, size_t length, int32_t contrast) {
    float contrastFactor = (259.0f * (contrast + 255.0f)) / (255.0f * (259.0f - contrast));

    for (size_t i = 0; i < length; i += 4) {
        data[i] = adjustContrast(data[i], contrastFactor);
        data[i + 1] = adjustContrast(data[i + 1], contrastFactor);
        data[i + 2] = adjustContrast(data[i + 2], contrastFactor);
    }
}

void updateImg(uint8_t* data, size_t length, int8_t brightness, int32_t contrast, int8_t red, int8_t green, int8_t blue) {
    handleRGB(data, length, red, green, blue);
    handleBrightness(data, length, brightness);
    handleContrast(data, length, contrast);
}

struct Pixel {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t alpha;

    Pixel() : r(0), g(0), b(0), alpha(0) {}
    Pixel(uint8_t r, uint8_t g, uint8_t b, uint8_t alpha) : r(r), g(g), b(b), alpha(alpha) {}
    Pixel clone() const {
        return Pixel(r, g, b, alpha);
    }
};

vector<Pixel> getPixels(const uint8_t* data, size_t length) {
    vector<Pixel> pixels;
    pixels.reserve(length / 4);

    for (size_t i = 0; i < length; i += 4) {
        Pixel pixel(data[i], data[i + 1], data[i + 2], data[i + 3]);
        pixels.push_back(pixel);
    }

    return pixels;
}

void pixelsToRaw(const vector<Pixel>& pixels, uint8_t* data) {
    for (size_t i = 0; i < pixels.size(); ++i) {
        size_t base = i * 4;
        data[base] = pixels[i].r;
        data[base + 1] = pixels[i].g;
        data[base + 2] = pixels[i].b;
        data[base + 3] = pixels[i].alpha;
    }
}

void rotateRight(uint8_t* data, size_t length, size_t width) {
    size_t height = length / (4 * width);
    vector<Pixel> pixels = getPixels(data, length);
    vector<Pixel> temp;
    temp.reserve(pixels.size());

    for (size_t col = 0; col < width; ++col) {
        for (size_t row = height; row > 0; --row) {
            temp.push_back(pixels[(row - 1) * width + col].clone());
        }
    }

    pixelsToRaw(temp, data);
}

void greyscale(uint8_t* data, size_t length) {
    for (size_t i = 0; i < length; i += 4) {
        uint8_t avg = static_cast<uint8_t>(
            (data[i] * 0.299f) +
            (data[i + 1] * 0.587f) +
            (data[i + 2] * 0.114f)
        );
        data[i] = avg;
        data[i + 1] = avg;
        data[i + 2] = avg;
    }
}

void sepia(uint8_t* data, size_t length) {
    for (size_t i = 0; i < length; i += 4) {
        double r = static_cast<double>(data[i]);
        double g = static_cast<double>(data[i + 1]);
        double b = static_cast<double>(data[i + 2]);

        data[i] = static_cast<uint8_t>(min(0.393 * r + 0.769 * g + 0.189 * b, 255.0));
        data[i + 1] = static_cast<uint8_t>(min(0.349 * r + 0.686 * g + 0.168 * b, 255.0));
        data[i + 2] = static_cast<uint8_t>(min(0.272 * r + 0.534 * g + 0.131 * b, 255.0));
    }
}

void invert(uint8_t* data, size_t length) {
    for (size_t i = 0; i < length; i += 4) {
        data[i] = 255 - data[i];
        data[i + 1] = 255 - data[i + 1];
        data[i + 2] = 255 - data[i + 2];
    }
}

void blurImage(uint8_t* data, size_t length, size_t imageWidth, size_t blurRadius) {
    vector<Pixel> pixels = getPixels(data, length);
    size_t imageHeight = pixels.size() / imageWidth;

    vector<vector<Pixel>> pixelGrid(imageHeight, vector<Pixel>(imageWidth));
    for (size_t index = 0; index < pixels.size(); ++index) {
        size_t row = index / imageWidth;
        size_t col = index % imageWidth;
        pixelGrid[row][col] = pixels[index];
    }

    vector<vector<Pixel>> blurredPixels(imageHeight, vector<Pixel>(imageWidth));

    for (size_t row = 0; row < imageHeight; ++row) {
        for (size_t col = 0; col < imageWidth; ++col) {
            uint32_t rSum = 0, gSum = 0, bSum = 0, alphaSum = 0;
            size_t validNeighbors = 0;

            for (int dRow = -static_cast<int>(blurRadius); dRow <= static_cast<int>(blurRadius); ++dRow) {
                for (int dCol = -static_cast<int>(blurRadius); dCol <= static_cast<int>(blurRadius); ++dCol) {
                    int neighborRow = static_cast<int>(row) + dRow;
                    int neighborCol = static_cast<int>(col) + dCol;

                    if (neighborRow >= 0 && neighborRow < static_cast<int>(imageHeight) &&
                        neighborCol >= 0 && neighborCol < static_cast<int>(imageWidth)) {
                        const Pixel& neighbor = pixelGrid[neighborRow][neighborCol];
                        rSum += neighbor.r;
                        gSum += neighbor.g;
                        bSum += neighbor.b;
                        alphaSum += neighbor.alpha;
                        validNeighbors++;
                    }
                }
            }

            blurredPixels[row][col] = Pixel(
                static_cast<uint8_t>(rSum / validNeighbors),
                static_cast<uint8_t>(gSum / validNeighbors),
                static_cast<uint8_t>(bSum / validNeighbors),
                static_cast<uint8_t>(alphaSum / validNeighbors)
            );
        }
    }

    vector<Pixel> flattenedPixels;
    flattenedPixels.reserve(imageHeight * imageWidth);
    for (size_t row = 0; row < imageHeight; ++row) {
        for (size_t col = 0; col < imageWidth; ++col) {
            flattenedPixels.push_back(blurredPixels[row][col]);
        }
    }

    pixelsToRaw(flattenedPixels, data);
}

void sharpenImage(uint8_t* data, size_t length, size_t imageWidth, float sharpenAmount) {
    vector<Pixel> pixels = getPixels(data, length);
    size_t imageHeight = pixels.size() / imageWidth;

    vector<vector<Pixel>> pixelGrid(imageHeight, vector<Pixel>(imageWidth));
    for (size_t index = 0; index < pixels.size(); ++index) {
        size_t row = index / imageWidth;
        size_t col = index % imageWidth;
        pixelGrid[row][col] = pixels[index];
    }

    vector<vector<Pixel>> sharpenedPixels(imageHeight, vector<Pixel>(imageWidth));

    for (size_t row = 0; row < imageHeight; ++row) {
        for (size_t col = 0; col < imageWidth; ++col) {
            int32_t rSum = 0, gSum = 0, bSum = 0;

            for (int dRow = -1; dRow <= 1; ++dRow) {
                for (int dCol = -1; dCol <= 1; ++dCol) {
                    int neighborRow = static_cast<int>(row) + dRow;
                    int neighborCol = static_cast<int>(col) + dCol;

                    if (neighborRow >= 0 && neighborRow < static_cast<int>(imageHeight) &&
                        neighborCol >= 0 && neighborCol < static_cast<int>(imageWidth)) {
                        int weight = (dRow == 0 && dCol == 0) ? 5 : -1;
                        const Pixel& neighbor = pixelGrid[neighborRow][neighborCol];
                        rSum += neighbor.r * weight;
                        gSum += neighbor.g * weight;
                        bSum += neighbor.b * weight;
                    }
                }
            }

            uint8_t r = clamp(static_cast<int>(pixelGrid[row][col].r + sharpenAmount * rSum), 0, 255);
            uint8_t g = clamp(static_cast<int>(pixelGrid[row][col].g + sharpenAmount * gSum), 0, 255);
            uint8_t b = clamp(static_cast<int>(pixelGrid[row][col].b + sharpenAmount * bSum), 0, 255);

            sharpenedPixels[row][col] = Pixel(r, g, b, pixelGrid[row][col].alpha);
        }
    }

    vector<Pixel> flattenedPixels;
    flattenedPixels.reserve(imageHeight * imageWidth);
    for (size_t row = 0; row < imageHeight; ++row) {
        for (size_t col = 0; col < imageWidth; ++col) {
            flattenedPixels.push_back(sharpenedPixels[row][col]);
        }
    }

    pixelsToRaw(flattenedPixels, data);
}

void vintage(vector<Pixel>& pixels) {
    for (auto& pixel : pixels) {
        pixel.r = clamp(static_cast<int>(pixel.r * 0.9 + 20), 0, 255);
        pixel.g = clamp(static_cast<int>(pixel.g * 0.8 + 30), 0, 255);
        pixel.b = clamp(static_cast<int>(pixel.b * 0.6 + 50), 0, 255);
    }
}

void colorPop(vector<Pixel>& pixels) {
    for (auto& pixel : pixels) {
        if (pixel.r > max(pixel.g, pixel.b) * 1.2) {
            // Keep red colors
        } else {
            uint8_t avg = static_cast<uint8_t>((pixel.r + pixel.g + pixel.b) / 3);
            pixel.r = avg;
            pixel.g = avg;
            pixel.b = avg;
        }
    }
}

void vignette(vector<Pixel>& pixels, size_t width, size_t height) {
    float centerX = width / 2.0f;
    float centerY = height / 2.0f;
    float maxDistance = sqrt(centerX * centerX + centerY * centerY);
    
    for (size_t y = 0; y < height; ++y) {
        for (size_t x = 0; x < width; ++x) {
            float dx = x - centerX;
            float dy = y - centerY;
            float distance = sqrt(dx * dx + dy * dy);
            float vignetteFactor = 1.0f - pow(distance / maxDistance, 2.0f);
            
            size_t index = y * width + x;
            pixels[index].r = static_cast<uint8_t>(pixels[index].r * vignetteFactor);
            pixels[index].g = static_cast<uint8_t>(pixels[index].g * vignetteFactor);
            pixels[index].b = static_cast<uint8_t>(pixels[index].b * vignetteFactor);
        }
    }
}

void applyVignette(uint8_t* data, size_t length, size_t width, size_t height) {
    vector<Pixel> pixels = getPixels(data, length);
    vignette(pixels, width, height);
    pixelsToRaw(pixels, data);
}

void applyColorPop(uint8_t* data, size_t length) {
    vector<Pixel> pixels = getPixels(data, length);
    colorPop(pixels);
    pixelsToRaw(pixels, data);
}

void applyVintage(uint8_t* data, size_t length) {
    vector<Pixel> pixels = getPixels(data, length);
    vintage(pixels);
    pixelsToRaw(pixels, data);
}

vector<Pixel> extractSubarray(
    const vector<Pixel>& pixels,
    size_t imageWidth,
    size_t imageHeight,
    size_t givenX,
    size_t givenY,
    size_t width,
    size_t height
) {
    vector<Pixel> result;
    result.reserve(width * height);

    for (size_t y = 0; y < height; ++y) {
        for (size_t x = 0; x < width; ++x) {
            size_t srcY = givenY + y;
            size_t srcX = givenX + x;
            
            if (srcY < imageHeight && srcX < imageWidth) {
                result.push_back(pixels[srcY * imageWidth + srcX]);
            } else {
                result.push_back(Pixel(0, 0, 0, 0));
            }
        }
    }

    return result;
}

void applyCrop(
    uint8_t* data, 
    size_t length,
    size_t width, 
    size_t height, 
    size_t givenX, 
    size_t givenY, 
    size_t imageWidth, 
    size_t imageHeight
) {
    vector<Pixel> pixels = getPixels(data, length);
    vector<Pixel> croppedPixels = extractSubarray(pixels, imageWidth, imageHeight, givenX, givenY, width, height);
    
    for (size_t i = 0; i < width * height && i < pixels.size(); ++i) {
        size_t base = i * 4;
        if (base + 3 < length) {
            data[base] = croppedPixels[i].r;
            data[base + 1] = croppedPixels[i].g;
            data[base + 2] = croppedPixels[i].b;
            data[base + 3] = croppedPixels[i].alpha;
        }
    }
}

// Wrapper functions that are exposed to JavaScript
extern "C" {

// ... rest of your code ...

} 
