#ifndef IMAGE_H
#define IMAGE_H

#include <vector>
#include <cstdint>

class Image {
public:
    int width;
    int height;
    int channels;
    std::vector<uint8_t> data;

    Image();
    Image(int w, int h, int c);
    Image(const Image& other);
    Image& operator=(const Image& other);
    ~Image();

    uint8_t& at(int x, int y, int c = 0);
    const uint8_t& at(int x, int y, int c = 0) const;

    void setPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b);
    void getPixel(int x, int y, uint8_t& r, uint8_t& g, uint8_t& b) const;

    // For grayscale
    void setGray(int x, int y, uint8_t val);
    uint8_t getGray(int x, int y) const;
};

#endif // IMAGE_H
