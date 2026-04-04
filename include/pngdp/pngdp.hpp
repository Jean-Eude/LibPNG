#pragma once

// pngdp = PNG ....

#include <iostream>
#include <string>
#include <vector>
#include <cstdint>
#include <png.h>

#define MAX_VAL_8_BIT 255
#define MAX_VAL_16_BIT 65535

template<typename T>
class pngdp {
    public:
        // Constructeurs
        pngdp(unsigned width, unsigned height, unsigned pngMode = PNG_COLOR_TYPE_GRAY, const std::string& filename = "");
        pngdp(const std::string& filename, unsigned pngMode = PNG_COLOR_TYPE_GRAY);
        pngdp(const pngdp& other) = default;
        pngdp(pngdp&& other) noexcept = default;
        ~pngdp() = default;

        // Fonctions utiles
        bool readPNG(const std::string& file = "");
        bool writePNG(const std::string& file = "");

        // Gestion des pixels
        T getPixel(unsigned x, unsigned y, char channel) const;
        T getPixel(unsigned x, unsigned y) const;
        void setPixel(unsigned x, unsigned y, char channel, T value);
        void setPixel(unsigned x, unsigned y, T value);

        // Getters
        const std::string& getFilename() const;
        unsigned getWidth() const;
        unsigned getHeight() const;
        unsigned getNbBits() const;
        unsigned getPngMode() const;
        std::vector<T>& getDatas();

        // Setters
        void setFilename(const std::string& filename);
        void setWidth(unsigned width);
        void setHeight(unsigned height);
        void setNbBits(unsigned nbBits);
        void setPngMode(unsigned pngMode);
        void setDatas(const std::vector<T>& image);

    private:

        std::string filename;
        unsigned width;
        unsigned height;
        unsigned nbBits;
        unsigned pngModes;

        std::vector<T> image;
};

#include <pngdp.tpp>