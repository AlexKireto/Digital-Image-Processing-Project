#ifndef BMPREADER_H
#define BMPREADER_H

#include "Image.h"
#include <string>

class BMPReader {
public:
    static Image loadBMP(const std::string& filename);
    static void saveBMP(const std::string& filename, const Image& img);
    static Image loadRAW(const std::string& filename, int width, int height);
};

#endif // BMPREADER_H
