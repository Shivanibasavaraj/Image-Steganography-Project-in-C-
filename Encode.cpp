#include "Encode.h"
#include "Constants.h"

#include <iostream>
#include <limits>

Encoder::Encoder(const std::string& sourceImage,
                 const std::string& secretFile,
                 const std::string& outputImage)
{
    this->sourceImage = sourceImage;
    this->secretFile = secretFile;
    this->outputImage = outputImage;
}


// Open all required files
bool Encoder::openFiles()
{
    source.open(sourceImage, std::ios::binary);
    secret.open(secretFile, std::ios::binary);
    output.open(outputImage, std::ios::binary);

    if (!source)
    {
        std::cerr << "Error: Cannot open source image: "
                  << sourceImage << '\n';
        return false;
    }

    if (!secret)
    {
        std::cerr << "Error: Cannot open secret file: "
                  << secretFile << '\n';
        return false;
    }

    if (!output)
    {
        std::cerr << "Error: Cannot create output image: "
                  << outputImage << '\n';
        return false;
    }

    return true;
}


// Basic BMP validation
bool Encoder::validateBMP()
{
    unsigned char header[BMP_HEADER_SIZE];

    source.seekg(0, std::ios::beg);

    source.read(reinterpret_cast<char*>(header), BMP_HEADER_SIZE);

    if (source.gcount() != BMP_HEADER_SIZE)
    {
        std::cerr << "Error: Invalid or incomplete BMP file.\n";
        return false;
    }

    // BMP signature must be 'B' 'M'
    if (header[0] != 'B' || header[1] != 'M')
    {
        std::cerr << "Error: Source file is not a BMP image.\n";
        return false;
    }

    // Bits per pixel stored at offset 28
    unsigned int bitsPerPixel =
        static_cast<unsigned int>(header[28]) |
        (static_cast<unsigned int>(header[29]) << 8);

    if (bitsPerPixel != 24)
    {
        std::cerr << "Error: Only 24-bit BMP images are supported.\n";
        return false;
    }

    source.clear();
    source.seekg(BMP_HEADER_SIZE, std::ios::beg);

    return true;
}


// Get extension of secret file
std::string Encoder::getFileExtension()
{
    std::size_t position = secretFile.find_last_of('.');

    if (position == std::string::npos)
    {
        return "";
    }

    return secretFile.substr(position);
}


// Get secret file size
std::uint32_t Encoder::getSecretFileSize()
{
    secret.clear();

    secret.seekg(0, std::ios::end);

    std::streamoff size = secret.tellg();

    secret.seekg(0, std::ios::beg);

    if (size < 0 ||
        static_cast<unsigned long long>(size) >
        std::numeric_limits<std::uint32_t>::max())
    {
        return 0;
    }

    return static_cast<std::uint32_t>(size);
}


// Check whether BMP has enough capacity
bool Encoder::checkCapacity()
{
    std::string extension = getFileExtension();

    if (extension.empty())
    {
        std::cerr << "Error: Secret file must have an extension.\n";
        return false;
    }

    std::uint32_t secretSize = getSecretFileSize();

    // Each encoded byte needs 8 image bytes.
    //
    // Required encoded bytes:
    //
    // Magic string
    // + extension length
    // + extension
    // + secret size
    // + secret data

    unsigned long long requiredBytes =
        MAGIC_STRING.size()
        + sizeof(std::uint32_t)
        + extension.size()
        + sizeof(std::uint32_t)
        + secretSize;

    unsigned long long requiredImageBytes =
        requiredBytes * BYTE_SIZE;

    source.clear();

    source.seekg(0, std::ios::end);

    std::streamoff totalFileSize = source.tellg();

    if (totalFileSize < BMP_HEADER_SIZE)
    {
        std::cerr << "Error: Invalid BMP file size.\n";
        return false;
    }

    unsigned long long imageDataSize =
        static_cast<unsigned long long>(
            totalFileSize - BMP_HEADER_SIZE
        );

    std::cout << "Image capacity available : "
              << imageDataSize / BYTE_SIZE
              << " bytes\n";

    std::cout << "Data required            : "
              << requiredBytes
              << " bytes\n";

    if (imageDataSize < requiredImageBytes)
    {
        std::cerr << "Error: Insufficient image capacity.\n";
        return false;
    }

    source.clear();
    source.seekg(BMP_HEADER_SIZE, std::ios::beg);

    return true;
}


// Copy BMP header
bool Encoder::copyBMPHeader()
{
    char header[BMP_HEADER_SIZE];

    // Go to beginning of source image
    source.clear();
    source.seekg(0, std::ios::beg);

    // Read actual BMP header
    source.read(header, BMP_HEADER_SIZE);

    if (source.gcount() != BMP_HEADER_SIZE)
    {
        std::cerr << "Error: Failed to read BMP header.\n";
        return false;
    }

    // Write BMP header to output
    output.write(header, BMP_HEADER_SIZE);

    if (!output)
    {
        std::cerr << "Error: Failed to write BMP header.\n";
        return false;
    }

    // IMPORTANT:
    // Encoding should start after the BMP header
    source.clear();
    source.seekg(BMP_HEADER_SIZE, std::ios::beg);

    return true;
}


// Encode one byte using LSB
bool Encoder::encodeByte(unsigned char data)
{
    char imageByte;

    for (int bit = 7; bit >= 0; bit--)
    {
        if (!source.get(imageByte))
        {
            return false;
        }

        unsigned char unsignedImageByte =
            static_cast<unsigned char>(imageByte);

        unsigned char secretBit =
            (data >> bit) & 1;

        // Clear LSB
        unsignedImageByte &= 0xFE;

        // Put secret bit into LSB
        unsignedImageByte |= secretBit;

        output.put(static_cast<char>(unsignedImageByte));

        if (!output)
        {
            return false;
        }
    }

    return true;
}


// Encode a 32-bit unsigned integer
bool Encoder::encodeUInt32(std::uint32_t value)
{
    for (int bit = 31; bit >= 0; bit--)
    {
        unsigned char currentBit =
            (value >> bit) & 1;

        // We need one image byte for each bit.
        char imageByte;

        if (!source.get(imageByte))
        {
            return false;
        }

        unsigned char unsignedImageByte =
            static_cast<unsigned char>(imageByte);

        unsignedImageByte &= 0xFE;
        unsignedImageByte |= currentBit;

        output.put(static_cast<char>(unsignedImageByte));

        if (!output)
        {
            return false;
        }
    }

    return true;
}


// Encode a string
bool Encoder::encodeString(const std::string& data)
{
    for (char ch : data)
    {
        if (!encodeByte(static_cast<unsigned char>(ch)))
        {
            return false;
        }
    }

    return true;
}


// Encode magic string
bool Encoder::encodeMagicString()
{
    return encodeString(MAGIC_STRING);
}


// Encode file extension
bool Encoder::encodeFileExtension()
{
    std::string extension = getFileExtension();

    if (extension.empty())
    {
        std::cerr << "Error: Secret file has no extension.\n";
        return false;
    }

    if (extension.size() >
        std::numeric_limits<std::uint32_t>::max())
    {
        return false;
    }

    if (!encodeUInt32(
            static_cast<std::uint32_t>(extension.size())))
    {
        return false;
    }

    return encodeString(extension);
}


// Encode secret file size
bool Encoder::encodeFileSize()
{
    std::uint32_t size = getSecretFileSize();

    if (size == 0 && secret.peek() != std::ifstream::traits_type::eof())
    {
        std::cerr << "Error: Cannot determine secret file size.\n";
        return false;
    }

    return encodeUInt32(size);
}


// Encode secret file data
bool Encoder::encodeSecretData()
{
    char ch;

    while (secret.get(ch))
    {
        if (!encodeByte(static_cast<unsigned char>(ch)))
        {
            std::cerr << "Error: Failed while encoding secret data.\n";
            return false;
        }
    }

    return true;
}


// Copy remaining image data
void Encoder::copyRemainingData()
{
    char ch;

    while (source.get(ch))
    {
        output.put(ch);
    }
}


// Close files
void Encoder::closeFiles()
{
    if (source.is_open())
        source.close();

    if (secret.is_open())
        secret.close();

    if (output.is_open())
        output.close();
}


// Main encoding function
bool Encoder::encode()
{
    if (!openFiles())
    {
        closeFiles();
        return false;
    }

    if (!validateBMP())
    {
        closeFiles();
        return false;
    }

    if (!checkCapacity())
    {
        closeFiles();
        return false;
    }

    if (!copyBMPHeader())
    {
        closeFiles();
        return false;
    }

    if (!encodeMagicString())
    {
        closeFiles();
        return false;
    }

    if (!encodeFileExtension())
    {
        closeFiles();
        return false;
    }

    if (!encodeFileSize())
    {
        closeFiles();
        return false;
    }

    if (!encodeSecretData())
    {
        closeFiles();
        return false;
    }

    copyRemainingData();

    closeFiles();

    return true;
}