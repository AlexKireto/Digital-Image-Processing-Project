#include "BMPReader.h"
#include <fstream>
#include <stdexcept>
#include <iostream>
#include <vector>
#include <cmath>

#pragma pack(push, 1)
struct BITMAPFILEHEADER {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
};

struct BITMAPINFOHEADER {
    uint32_t biSize;
    int32_t biWidth;
    int32_t biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t biXPelsPerMeter;
    int32_t biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
};
#pragma pack(pop)

Image BMPReader::loadBMP(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    BITMAPFILEHEADER fh;
    file.read(reinterpret_cast<char*>(&fh), sizeof(fh));
    if (fh.bfType != 0x4D42) {
        throw std::runtime_error("Not a BMP file");
    }

    BITMAPINFOHEADER ih;
    file.read(reinterpret_cast<char*>(&ih), sizeof(ih));
    if ((ih.biBitCount != 24 && ih.biBitCount != 8 && ih.biBitCount != 16 && ih.biBitCount != 4) || (ih.biCompression != 0 && !(ih.biBitCount == 16 && ih.biCompression == 3))) {
        std::cout << "Unsupported BMP format: bitCount " << ih.biBitCount << ", compression " << ih.biCompression << std::endl;
        throw std::runtime_error("Unsupported BMP format: only 24-bit, 8-bit, 16-bit, and 4-bit uncompressed/BI_BITFIELDS supported");
    }

    int width = ih.biWidth;
    int height = std::abs(ih.biHeight);
    Image img(width, height, 3);

    std::vector<uint8_t> palette;
    if (ih.biBitCount <= 8) {
        int numColors = ih.biClrUsed ? ih.biClrUsed : (1 << ih.biBitCount);
        palette.resize(numColors * 4);
        file.read(reinterpret_cast<char*>(palette.data()), palette.size());
    }

    uint32_t rMask = 0, gMask = 0, bMask = 0;
    if (ih.biBitCount == 16 && ih.biCompression == 3) {
        file.read(reinterpret_cast<char*>(&rMask), 4);
        file.read(reinterpret_cast<char*>(&gMask), 4);
        file.read(reinterpret_cast<char*>(&bMask), 4);
    }

    file.seekg(fh.bfOffBits);
    int bytesPerPixel = ih.biBitCount / 8;
    if (ih.biBitCount == 4) bytesPerPixel = 1; // special
    int rowSize = ((width * bytesPerPixel + 3) / 4) * 4;
    if (ih.biBitCount == 4) rowSize = (((width + 1) / 2 + 3) / 4) * 4;
    std::vector<uint8_t> row(rowSize);

    // Compute shifts and bits for masks
    int rShift = 0, gShift = 0, bShift = 0;
    int rBits = 0, gBits = 0, bBits = 0;
    if (rMask) {
        uint32_t temp = rMask;
        rShift = 0;
        while ((temp & 1) == 0) { temp >>= 1; rShift++; }
        temp = rMask;
        rBits = 0;
        while (temp) { rBits += temp & 1; temp >>= 1; }
    }
    if (gMask) {
        uint32_t temp = gMask;
        gShift = 0;
        while ((temp & 1) == 0) { temp >>= 1; gShift++; }
        temp = gMask;
        gBits = 0;
        while (temp) { gBits += temp & 1; temp >>= 1; }
    }
    if (bMask) {
        uint32_t temp = bMask;
        bShift = 0;
        while ((temp & 1) == 0) { temp >>= 1; bShift++; }
        temp = bMask;
        bBits = 0;
        while (temp) { bBits += temp & 1; temp >>= 1; }
    }

    bool bottomUp = ih.biHeight > 0;
    for (int y = 0; y < height; ++y) {
        file.read(reinterpret_cast<char*>(row.data()), rowSize);
        int actualY = bottomUp ? height - 1 - y : y;
        for (int x = 0; x < width; ++x) {
            uint8_t r, g, b;
            if (ih.biBitCount == 24) {
                b = row[x * 3];
                g = row[x * 3 + 1];
                r = row[x * 3 + 2];
            } else if (ih.biBitCount == 8) {
                int index = row[x];
                b = palette[index * 4];
                g = palette[index * 4 + 1];
                r = palette[index * 4 + 2];
            } else if (ih.biBitCount == 16) {
                uint16_t pixel = row[x * 2] | (row[x * 2 + 1] << 8);
                if (ih.biCompression == 3) {
                    // BI_BITFIELDS
                    r = static_cast<uint8_t>(std::round( ((pixel & rMask) >> rShift) * 255.0 / ((1 << rBits) - 1) ));
                    g = static_cast<uint8_t>(std::round( ((pixel & gMask) >> gShift) * 255.0 / ((1 << gBits) - 1) ));
                    b = static_cast<uint8_t>(std::round( ((pixel & bMask) >> bShift) * 255.0 / ((1 << bBits) - 1) ));
                } else {
                    // Assume 565
                    r = ((pixel >> 11) & 0x1F) * 255 / 31;
                    g = ((pixel >> 5) & 0x3F) * 255 / 63;
                    b = (pixel & 0x1F) * 255 / 31;
                }
            } else if (ih.biBitCount == 4) {
                int byteIndex = x / 2;
                uint8_t byte = row[byteIndex];
                int shift = (x % 2 == 0) ? 4 : 0;
                int index = (byte >> shift) & 0xF;
                b = palette[index * 4];
                g = palette[index * 4 + 1];
                r = palette[index * 4 + 2];
            }
            img.setPixel(x, actualY, r, g, b);
        }
    }

    return img;
}

void BMPReader::saveBMP(const std::string& filename, const Image& img) {
    if (img.channels == 1) {
        Image rgbImg(img.width, img.height, 3);
        for (int y = 0; y < img.height; ++y) {
            for (int x = 0; x < img.width; ++x) {
                uint8_t g = img.getGray(x, y);
                rgbImg.setPixel(x, y, g, g, g);
            }
        }
        saveBMP(filename, rgbImg);
        return;
    }
    if (img.channels != 3) {
        throw std::runtime_error("Only RGB or grayscale images supported for saving");
    }

    int width = img.width;
    int height = img.height;
    int rowSize = ((width * 3 + 3) / 4) * 4;
    int dataSize = rowSize * height;
    int fileSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + dataSize;

    BITMAPFILEHEADER fh = {0x4D42, static_cast<uint32_t>(fileSize), 0, 0, sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER)};
    BITMAPINFOHEADER ih = {sizeof(BITMAPINFOHEADER), width, -height, 1, 24, 0, static_cast<uint32_t>(dataSize), 0, 0, 0, 0};

    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot create file: " + filename);
    }

    file.write(reinterpret_cast<char*>(&fh), sizeof(fh));
    file.write(reinterpret_cast<char*>(&ih), sizeof(ih));

    std::vector<uint8_t> row(rowSize, 0);
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            uint8_t r, g, b;
            img.getPixel(x, y, r, g, b);
            row[x * 3] = b;
            row[x * 3 + 1] = g;
            row[x * 3 + 2] = r;
        }
        file.write(reinterpret_cast<char*>(row.data()), rowSize);
    }
}

Image BMPReader::loadRAW(const std::string& filename, int width, int height) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open RAW file: " + filename);
    }
    Image img(width, height, 1);
    file.read(reinterpret_cast<char*>(img.data.data()), img.data.size());
    if (!file) {
        throw std::runtime_error("Not enough data in RAW file");
    }
    return img;
}
