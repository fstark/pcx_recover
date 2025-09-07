#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>
#include <string>
#include <map>

// Early PCX format header (16 bytes only)
#pragma pack(push, 1)
struct PCXHeader {
    uint8_t  manufacturer;      // 0x0A 
    uint8_t  version;           // Version
    uint8_t  encoding;          // 1 = RLE encoding
    uint8_t  bitsPerPixel;      // Always 2 for this format
    uint16_t xMin, yMin;        // Image coordinates
    uint16_t xMax, yMax;        // Image coordinates  
    uint16_t hDpi, vDpi;        // DPI values
};
#pragma pack(pop)

// Fixed 4-color CGA palette
struct Color {
    uint8_t r, g, b;
};

const Color CGA_PALETTE[4] = {
    {0, 0, 0},       // Black
    {0, 255, 255},   // Cyan
    {255, 0, 255},   // Magenta
    {255, 255, 255}  // White
};

std::pair<std::vector<uint8_t>, size_t> decodeRLE(const std::vector<uint8_t>& rleData, int expectedSize) {
    std::vector<uint8_t> decoded;
    decoded.reserve(expectedSize);
    
    size_t i = 0;
    for (; i < rleData.size() && decoded.size() < static_cast<size_t>(expectedSize);) {
        uint8_t byte = rleData[i++];
        
        if ((byte & 0xC0) == 0xC0) {
            // RLE encoded byte
            int count = byte & 0x3F;
            if (i >= rleData.size()) break;
            
            uint8_t value = rleData[i++];
            for (int j = 0; j < count && decoded.size() < static_cast<size_t>(expectedSize); ++j) {
                decoded.push_back(value);
            }
        } else {
            // Literal byte
            decoded.push_back(byte);
        }
    }
    
    return std::make_pair(decoded, i);
}

void convertToPixels(const std::vector<uint8_t>& rawData, std::vector<uint8_t>& pixels, int width, int height) {
    pixels.clear();
    pixels.reserve(width * height);
    
    int bytesPerLine = (width * 2 + 7) / 8;  // 2 bits per pixel
    
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int byteIndex = y * bytesPerLine + (x * 2) / 8;
            int bitPos = (x * 2) % 8;
            
            if (byteIndex < static_cast<int>(rawData.size())) {
                uint8_t byte = rawData[byteIndex];
                uint8_t pixelValue = (byte >> (6 - bitPos)) & 3;
                pixels.push_back(pixelValue);
            } else {
                pixels.push_back(0);
            }
        }
    }
}

void writePPM(const std::string& filename, const std::vector<uint8_t>& pixels, int width, int height) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create PPM file " << filename << std::endl;
        return;
    }
    
    // PPM header
    file << "P3\n";
    file << width << " " << height << "\n";
    file << "255\n";
    
    // Write pixels
    for (int i = 0; i < width * height; ++i) {
        uint8_t colorIndex = pixels[i] & 3;  // Ensure valid palette index
        const Color& color = CGA_PALETTE[colorIndex];
        
        file << (int)color.r << " " << (int)color.g << " " << (int)color.b;
        
        if ((i + 1) % width == 0) {
            file << "\n";
        } else {
            file << " ";
        }
    }
    
    file.close();
    std::cout << "✅ PPM image saved as: " << filename << std::endl;
}

void writeRawBitmap(const std::string& filename, const std::vector<uint8_t>& pixels, int width, int height) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create bitmap file " << filename << std::endl;
        return;
    }
    
    // Simple BMP header for 24-bit RGB
    uint32_t fileSize = 54 + (width * height * 3);
    uint32_t imageSize = width * height * 3;
    
    // BMP file header
    file.write("BM", 2);
    file.write(reinterpret_cast<const char*>(&fileSize), 4);
    uint32_t reserved = 0;
    file.write(reinterpret_cast<const char*>(&reserved), 4);
    uint32_t offset = 54;
    file.write(reinterpret_cast<const char*>(&offset), 4);
    
    // BMP info header
    uint32_t headerSize = 40;
    file.write(reinterpret_cast<const char*>(&headerSize), 4);
    file.write(reinterpret_cast<const char*>(&width), 4);
    file.write(reinterpret_cast<const char*>(&height), 4);
    uint16_t planes = 1;
    file.write(reinterpret_cast<const char*>(&planes), 2);
    uint16_t bitsPerPixel = 24;
    file.write(reinterpret_cast<const char*>(&bitsPerPixel), 2);
    uint32_t compression = 0;
    file.write(reinterpret_cast<const char*>(&compression), 4);
    file.write(reinterpret_cast<const char*>(&imageSize), 4);
    uint32_t xPelsPerMeter = 2835;  // 72 DPI
    file.write(reinterpret_cast<const char*>(&xPelsPerMeter), 4);
    file.write(reinterpret_cast<const char*>(&xPelsPerMeter), 4);
    uint32_t colorsUsed = 0;
    file.write(reinterpret_cast<const char*>(&colorsUsed), 4);
    file.write(reinterpret_cast<const char*>(&colorsUsed), 4);
    
    // Write pixel data (BMP is bottom-up)
    int padding = (4 - (width * 3) % 4) % 4;
    
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            uint8_t colorIndex = pixels[y * width + x] & 3;
            const Color& color = CGA_PALETTE[colorIndex];
            
            // BMP uses BGR order
            file.put(color.b);
            file.put(color.g);
            file.put(color.r);
        }
        
        // Add padding
        for (int p = 0; p < padding; ++p) {
            file.put(0);
        }
    }
    
    file.close();
    std::cout << "✅ BMP image saved as: " << filename << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "PCX Recovery Tool - Early PCX variant" << std::endl;
        std::cout << "Usage: " << argv[0] << " <filename.pcx>" << std::endl;
        std::cout << "Assumes: 16-byte header, 2bpp, 320x200, RLE encoding" << std::endl;
        return 1;
    }
    
    std::string inputFile = argv[1];
    std::string baseName = inputFile.substr(0, inputFile.find_last_of('.'));
    
    std::cout << "PCX Recovery - Processing: " << inputFile << std::endl;
    std::cout << "================================================" << std::endl;
    
    std::ifstream file(inputFile, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file " << inputFile << std::endl;
        return 1;
    }
    
    // Read 16-byte header
    PCXHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    
    if (!file.good()) {
        std::cerr << "Error: Failed to read PCX header" << std::endl;
        return 1;
    }
    
    // Display header info
    std::cout << "Header Analysis:" << std::endl;
    std::cout << "• Manufacturer: 0x" << std::hex << (int)header.manufacturer << std::dec;
    if (header.manufacturer == 0x0A) std::cout << " ✅";
    std::cout << std::endl;
    
    std::cout << "• Version: " << (int)header.version << std::endl;
    std::cout << "• Encoding: " << (int)header.encoding;
    if (header.encoding == 1) std::cout << " (RLE) ✅";
    std::cout << std::endl;
    
    std::cout << "• Bits per pixel: " << (int)header.bitsPerPixel;
    if (header.bitsPerPixel == 2) std::cout << " ✅";
    std::cout << std::endl;
    
    // Fixed dimensions for this format
    const int WIDTH = 320;
    const int HEIGHT = 200;
    const int BYTES_PER_LINE = 80;  // 320 pixels * 2 bits / 8 bits per byte
    
    int headerWidth = header.xMax - header.xMin + 1;
    int headerHeight = header.yMax - header.yMin + 1;
    
    std::cout << "• Dimensions from header: " << headerWidth << "x" << headerHeight << std::endl;
    std::cout << "• Using fixed dimensions: " << WIDTH << "x" << HEIGHT << " ✅" << std::endl;
    
    // Skip to offset 128 (full header size, even though only first 16 bytes are meaningful)
    file.seekg(128, std::ios::beg);
    
    // Read RLE data from offset 128
    std::vector<uint8_t> rleData;
    uint8_t byte;
    while (file.read(reinterpret_cast<char*>(&byte), 1)) {
        rleData.push_back(byte);
    }
    file.close();
    
    std::cout << "\nRLE Data Analysis:" << std::endl;
    std::cout << "• RLE compressed size: " << rleData.size() << " bytes" << std::endl;
    
    // Decode RLE
    int expectedSize = BYTES_PER_LINE * HEIGHT;
    auto rleResult = decodeRLE(rleData, expectedSize);
    std::vector<uint8_t> decodedData = rleResult.first;
    size_t bytesConsumed = rleResult.second;
    
    std::cout << "• Expected decoded size: " << expectedSize << " bytes" << std::endl;
    std::cout << "• Actual decoded size: " << decodedData.size() << " bytes";
    if (decodedData.size() == static_cast<size_t>(expectedSize)) {
        std::cout << " ✅" << std::endl;
    } else {
        std::cout << " ⚠️" << std::endl;
    }
    
    std::cout << "• RLE bytes consumed: " << bytesConsumed << " of " << rleData.size();
    if (bytesConsumed == rleData.size()) {
        std::cout << " ✅ (all data consumed)" << std::endl;
    } else if (bytesConsumed < rleData.size()) {
        size_t unused = rleData.size() - bytesConsumed;
        std::cout << " ⚠️ (" << unused << " bytes unused)" << std::endl;
    } else {
        std::cout << " ⚠️ (overread)" << std::endl;
    }
    
    if (decodedData.empty()) {
        std::cerr << "Error: No data decoded" << std::endl;
        return 1;
    }
    
    // Convert to pixel array
    std::vector<uint8_t> pixels;
    convertToPixels(decodedData, pixels, WIDTH, HEIGHT);
    
    std::cout << "• Converted to " << pixels.size() << " pixels" << std::endl;
    
    // Analyze content
    std::map<uint8_t, int> colorFreq;
    for (uint8_t pixel : pixels) {
        colorFreq[pixel & 3]++;
    }
    
    std::cout << "\nColor Usage:" << std::endl;
    for (int i = 0; i < 4; ++i) {
        const Color& color = CGA_PALETTE[i];
        double percent = (100.0 * colorFreq[i]) / pixels.size();
        std::cout << "• Color " << i << " RGB(" << (int)color.r << "," << (int)color.g << "," << (int)color.b << "): " 
                  << colorFreq[i] << " pixels (" << percent << "%)" << std::endl;
    }
    
    // Check if image appears to be blank (single color dominates > 95%)
    bool isBlank = false;
    for (const auto& pair : colorFreq) {
        if (pair.second > pixels.size() * 0.95) {
            isBlank = true;
            std::cout << "\n📝 Image appears to be blank (single color dominates)" << std::endl;
            break;
        }
    }
    
    if (!isBlank) {
        std::cout << "\n🖼️  Image appears to contain actual content" << std::endl;
    }
    
    // Save output files
    std::cout << "\nGenerating Output Files:" << std::endl;
    writePPM(baseName + ".ppm", pixels, WIDTH, HEIGHT);
    writeRawBitmap(baseName + ".bmp", pixels, WIDTH, HEIGHT);
    
    std::cout << "\n✅ Conversion complete!" << std::endl;
    std::cout << "View with: display " << baseName << ".bmp (or any image viewer)" << std::endl;
    
    return 0;
}
