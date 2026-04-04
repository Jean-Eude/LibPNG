// Constructeurs
// Constructeur 1 : image vide
template<typename T>
pngdp<T>::pngdp(unsigned width, unsigned height, unsigned pngMode, const std::string& filename) : width(width), height(height), pngModes(pngMode), filename(filename) {
    nbBits = sizeof(T) * 8;
    unsigned channels = (pngModes == PNG_COLOR_TYPE_GRAY || pngModes == PNG_COLOR_TYPE_GRAY_ALPHA) ? 1 : 3;
    if (pngModes == PNG_COLOR_TYPE_GRAY_ALPHA || pngModes == PNG_COLOR_TYPE_RGBA) channels++;
    image.resize(width * height * channels, 0);
}

// Constructeur 2 : lecture immédiate d'un fichier
template<typename T>
pngdp<T>::pngdp(const std::string& filename, unsigned pngMode) : filename(filename), width(0), height(0), pngModes(pngMode) {
    nbBits = sizeof(T) * 8;
    readPNG(filename);
}

// Fonctions utiles
template<typename T>
bool pngdp<T>::readPNG(const std::string& file) {
    const std::string& fn = file.empty() ? filename : file;
    FILE* fp = fopen(fn.c_str(),"rb");
    if(!fp) { std::cerr<<"Erreur ouverture "<<fn<<"\n"; return false; }

    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING,nullptr,nullptr,nullptr);
    png_infop info = png_create_info_struct(png);
    if(!png || !info) { fclose(fp); return false; }
    if(setjmp(png_jmpbuf(png))) { fclose(fp); return false; }

    png_init_io(png, fp);
    png_read_info(png, info);

    width  = png_get_image_width(png, info);
    height = png_get_image_height(png, info);
    png_byte color_type = png_get_color_type(png, info);
    png_byte bit_depth  = png_get_bit_depth(png, info);

    // Conversion vers mode voulu
    if(color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png);
    if(color_type == PNG_COLOR_TYPE_RGB && pngModes == PNG_COLOR_TYPE_GRAY)
        png_set_rgb_to_gray_fixed(png,1,-1,-1);
    if(color_type == PNG_COLOR_TYPE_RGBA && pngModes == PNG_COLOR_TYPE_GRAY)
        png_set_rgb_to_gray_fixed(png,1,-1,-1);
    if(color_type & PNG_COLOR_MASK_ALPHA && !(pngModes & PNG_COLOR_MASK_ALPHA))
        png_set_strip_alpha(png);

    if(bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png);
    if(bit_depth == 16 && sizeof(T)==1) png_set_strip_16(png); // 16->8 bits

    png_read_update_info(png, info);

    // Nombre de canaux
    int channels = png_get_channels(png, info);

    image.resize(width*height*channels);
    std::vector<png_byte> buffer(width*height*channels*(bit_depth==16 ? 2 : 1));
    std::vector<png_bytep> rows(height);
    size_t row_bytes = width*channels*(bit_depth==16 ? 2 : 1);
    for(size_t y=0;y<height;y++) rows[y] = buffer.data() + y*row_bytes;

    png_read_image(png, rows.data());
    png_destroy_read_struct(&png,&info,nullptr);
    fclose(fp);

    // Conversion template-safe
    if constexpr(std::is_same_v<T,uint8_t>) {
        if(bit_depth==16) {
            for(size_t i=0;i<width*height*channels;i++)
                image[i] = buffer[2*i+1]; // bits faibles
        } else {
            for(size_t i=0;i<width*height*channels;i++)
                image[i] = buffer[i];
        }
    } else if constexpr(std::is_same_v<T,uint16_t>) {
        if(bit_depth==16) {
            for(size_t i=0;i<width*height*channels;i++)
                image[i] = (buffer[2*i]<<8)|buffer[2*i+1];
        } else {
            for(size_t i=0;i<width*height*channels;i++)
                image[i] = buffer[i]*257; // 8->16 bits
        }
    }

    return true;
}

template<typename T>
bool pngdp<T>::writePNG(const std::string& file) {
    const std::string& fn = file.empty() ? filename : file;
    FILE* fp = fopen(fn.c_str(),"wb");
    if(!fp) return false;

    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING,nullptr,nullptr,nullptr);
    png_infop info = png_create_info_struct(png);
    if(!png || !info) { fclose(fp); return false; }
    if(setjmp(png_jmpbuf(png))) { fclose(fp); return false; }

    png_init_io(png, fp);

    int channels = (pngModes == PNG_COLOR_TYPE_GRAY || pngModes == PNG_COLOR_TYPE_GRAY_ALPHA) ? 1 : 3;
    if(pngModes == PNG_COLOR_TYPE_GRAY_ALPHA || pngModes == PNG_COLOR_TYPE_RGBA) channels +=1;

    png_set_IHDR(png, info, width, height, nbBits, pngModes, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_DEFAULT);

    size_t bytesPerPixel = (nbBits==16) ? 2 : 1;
    std::vector<png_byte> buffer(width*height*channels*bytesPerPixel);

    if constexpr(std::is_same_v<T,uint8_t>) {
        for(size_t i=0;i<width*height*channels;i++) buffer[i] = image[i];
    } else if constexpr(std::is_same_v<T,uint16_t>) {
        for(size_t i=0;i<width*height*channels;i++) {
            buffer[2*i]   = (image[i]>>8)&0xFF;
            buffer[2*i+1] = image[i]&0xFF;
        }
    }

    std::vector<png_bytep> rows(height);
    for(size_t y=0;y<height;y++) rows[y] = buffer.data() + y*width*channels*bytesPerPixel;

    png_set_rows(png, info, rows.data());
    png_write_png(png, info, PNG_TRANSFORM_IDENTITY,nullptr);

    png_destroy_write_struct(&png,&info);
    fclose(fp);

    return true;
}

// Gestion des pixels
template<typename T>
T pngdp<T>::getPixel(unsigned x, unsigned y, char channel) const {
    unsigned channels = (pngModes == PNG_COLOR_TYPE_GRAY || pngModes == PNG_COLOR_TYPE_GRAY_ALPHA) ? 1 : 3;
    if (pngModes == PNG_COLOR_TYPE_GRAY_ALPHA || pngModes == PNG_COLOR_TYPE_RGBA) channels++;

    size_t base = y * width * channels + x * channels;

    switch(channel) {
        case 'L': case 'R': return image[base + 0]; // Gray ou Red
        case 'G': if (channels >= 3) return image[base + 1]; break;
        case 'B': if (channels >= 3) return image[base + 2]; break;
        case 'A': if (channels == 2 || channels == 4) return image[base + channels - 1]; break;
        default: return 0;
    }
    return 0;
}

template<typename T>
T pngdp<T>::getPixel(unsigned x, unsigned y) const {
    unsigned channels = (pngModes == PNG_COLOR_TYPE_GRAY || pngModes == PNG_COLOR_TYPE_GRAY_ALPHA) ? 1 : 3;
    if (pngModes == PNG_COLOR_TYPE_GRAY_ALPHA || pngModes == PNG_COLOR_TYPE_RGBA) channels++;

    size_t base = y * width * channels + x * channels;

    if (channels == 1 || channels == 2) return image[base]; // Gray / GrayAlpha
    return (image[base] + image[base+1] + image[base+2]) / 3;  // RGB / RGBA
}

template<typename T>
void pngdp<T>::setPixel(unsigned x, unsigned y, char channel, T value) {
    unsigned channels = (pngModes == PNG_COLOR_TYPE_GRAY || pngModes == PNG_COLOR_TYPE_GRAY_ALPHA) ? 1 : 3;
    if (pngModes == PNG_COLOR_TYPE_GRAY_ALPHA || pngModes == PNG_COLOR_TYPE_RGBA) channels++;

    size_t base = y * width * channels + x * channels;

    switch(channel) {
        case 'L': case 'R': image[base + 0] = value; break;
        case 'G': if (channels >= 3) image[base + 1] = value; break;
        case 'B': if (channels >= 3) image[base + 2] = value; break;
        case 'A': if (channels == 2 || channels == 4) image[base + channels - 1] = value; break;
        default: break; // canal inexistant, ne rien faire
    }
}

template<typename T>
void pngdp<T>::setPixel(unsigned x, unsigned y, T value) {
    unsigned channels = (pngModes == PNG_COLOR_TYPE_GRAY || pngModes == PNG_COLOR_TYPE_GRAY_ALPHA) ? 1 : 3;
    bool hasAlpha = (pngModes == PNG_COLOR_TYPE_GRAY_ALPHA || pngModes == PNG_COLOR_TYPE_RGBA);
    if (hasAlpha) channels++; // inclure alpha dans le compte total

    size_t base = y * width * channels + x * channels;

    // Remplir tous les canaux sauf alpha
    for (unsigned c = 0; c < channels - (hasAlpha ? 1 : 0); c++)
        image[base + c] = value;
}

// Getters
template<typename T>
const std::string& pngdp<T>::getFilename() const {
    return filename;
}

template<typename T>
unsigned pngdp<T>::getWidth() const {
    return width;
}

template<typename T>
unsigned pngdp<T>::getHeight() const {
    return height;
}

template<typename T>
unsigned pngdp<T>::getNbBits() const {
    return nbBits;
}

template<typename T>
unsigned pngdp<T>::getPngMode() const {
    return pngModes;
}

template<typename T>
std::vector<T>& pngdp<T>::getDatas() {
    return image;
}

// Setters
template<typename T>
void pngdp<T>::setFilename(const std::string& f) {
    filename = f;
}

template<typename T>
void pngdp<T>::setWidth(unsigned w) {
    width = w;
    image.resize(width * height);
}

template<typename T>
void pngdp<T>::setHeight(unsigned h) {
    height = h;
    image.resize(width * height);
}

template<typename T>
void pngdp<T>::setNbBits(unsigned b) {
    nbBits = b;
}

template<typename T>
void pngdp<T>::setPngMode(unsigned p) {
    pngModes = p;
}

template<typename T>
void pngdp<T>::setDatas(const std::vector<T>& img) {
    image = img;
}