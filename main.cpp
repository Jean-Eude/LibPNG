#include <pngdp.hpp>

int main() {
    pngdp<uint16_t> img("test.png", PNG_COLOR_TYPE_GRAY);
    if (!img.readPNG()) return 1;

    auto maxVal = img.getNbBits() == 16 ? MAX_VAL_16_BIT : MAX_VAL_8_BIT;

    for (unsigned y = 0; y < img.getHeight(); y++) {
        for (unsigned x = 0; x < img.getWidth(); x++) {
            uint16_t val = img.getPixel(x, y);
            if(val > static_cast<double>(MAX_VAL_16_BIT / 2.)) {
                img.setPixel(x, y, 'L', MAX_VAL_16_BIT);       
            } else {
                img.setPixel(x, y, 'L', 0);       
            }
        }
    }

    img.writePNG("main.png");
    return 0;
}