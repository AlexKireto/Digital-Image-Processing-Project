#include "Image.h"
#include <stdexcept>

Image::Image() : width(0), height(0), channels(0), data(0) {}

Image::Image(int w, int h, int c) : width(w), height(h), channels(c), data(w * h * c) {}

Image::Image(const Image& other) : width(other.width), height(other.height), channels(other.channels), data(other.data) {}

Image& Image::operator=(const Image& other) {
    if (this != &other) {
        width = other.width;
        height = other.height;
        channels = other.channels;
        data = other.data;
    }
    return *this;
}

Image::~Image() {}

uint8_t& Image::at(int x, int y, int c) {
    if (x < 0 || x >= width || y < 0 || y >= height || c < 0 || c >= channels) {
        throw std::out_of_range("Index out of range");
    }
    return data[y * width * channels + x * channels + c];
}

const uint8_t& Image::at(int x, int y, int c) const {
    if (x < 0 || x >= width || y < 0 || y >= height || c < 0 || c >= channels) {
        throw std::out_of_range("Index out of range");
    }
    return data[y * width * channels + x * channels + c];
}

void Image::setPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    if (channels != 3) throw std::runtime_error("Not RGB image");
    at(x, y, 0) = r;
    at(x, y, 1) = g;
    at(x, y, 2) = b;
}

void Image::getPixel(int x, int y, uint8_t& r, uint8_t& g, uint8_t& b) const {
    if (channels != 3) throw std::runtime_error("Not RGB image");
    r = at(x, y, 0);
    g = at(x, y, 1);
    b = at(x, y, 2);
}

void Image::setGray(int x, int y, uint8_t val) {
    if (channels != 1) throw std::runtime_error("Not grayscale image");
    at(x, y, 0) = val;
}

uint8_t Image::getGray(int x, int y) const {
    if (channels != 1) throw std::runtime_error("Not grayscale image");
    return at(x, y, 0);
}
