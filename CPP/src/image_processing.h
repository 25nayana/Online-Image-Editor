#ifndef IMAGE_PROCESSING_H
#define IMAGE_PROCESSING_H

#include <cstdint>
#include <vector>

uint8_t rangedAdd(uint8_t target, int8_t value);
void adjustChannels(uint8_t* data, size_t length, int8_t redValue, int8_t greenValue, int8_t blueValue);
void handleBrightness(uint8_t* data, size_t length, int8_t value);
void handleRGB(uint8_t* data, size_t length, int8_t redValue, int8_t greenValue, int8_t blueValue);
uint8_t adjustContrast(uint8_t value, float contrastFactor);
void handleContrast(uint8_t* data, size_t length, int32_t contrast);
void updateImg(uint8_t* data, size_t length, int8_t brightness, int32_t contrast, int8_t red, int8_t green, int8_t blue);

struct Pixel;
std::vector<Pixel> getPixels(const uint8_t* data, size_t length);
void pixelsToRaw(const std::vector<Pixel>& pixels, uint8_t* data);

void rotateRight(uint8_t* data, size_t length, size_t width);
void greyscale(uint8_t* data, size_t length);
void sepia(uint8_t* data, size_t length);
void invert(uint8_t* data, size_t length);
void blurImage(uint8_t* data, size_t length, size_t imageWidth, size_t blurRadius);
void sharpenImage(uint8_t* data, size_t length, size_t imageWidth, float sharpenAmount);

void vintage(std::vector<Pixel>& pixels);
void colorPop(std::vector<Pixel>& pixels);
void vignette(std::vector<Pixel>& pixels, size_t width, size_t height);

void applyVignette(uint8_t* data, size_t length, size_t width, size_t height);
void applyColorPop(uint8_t* data, size_t length);
void applyVintage(uint8_t* data, size_t length);

std::vector<Pixel> extractSubarray(
    const std::vector<Pixel>& pixels,
    size_t imageWidth,
    size_t imageHeight,
    size_t givenX,
    size_t givenY,
    size_t width,
    size_t height
);

void applyCrop(
    uint8_t* data, 
    size_t length,
    size_t width, 
    size_t height, 
    size_t givenX, 
    size_t givenY, 
    size_t imageWidth, 
    size_t imageHeight
);

#endif 