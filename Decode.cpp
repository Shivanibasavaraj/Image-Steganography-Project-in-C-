#include "Decode.h"
#include "Constants.h"

#include <iostream>
#include <limits>
#include <cctype>

Decoder::Decoder(const std::string& stegoImage)
{
    this->stegoImage = stegoImage;
}


// Open stego image
bool Decoder::openStegoFile()
{
    stego.open(stegoImage, std::ios::binary);

    if (!stego)
    {
        std::cerr << "Error: Cannot open stego image: "
                  << stegoImage << '\n';

        return false;
    }

    return true;
}


// Validate BMP
bool Decoder::validateBMP()
{
    unsigned char header[BMP_HEADER_SIZE];

    stego.seekg(0, std::ios::beg);

    stego.read(reinterpret_cast<char*>(header),
               BMP_HEADER_SIZE);

    if (stego.gcount() != BMP_HEADER_SIZE)
    {
        std::cerr << "Error: Invalid BMP file.\n";
        return false;
    }

    if (header[0] != 'B' || header[1] != 'M')
    {
        std::cerr << "Error: File is not a BMP image.\n";
        return false;
    }

    unsigned int bitsPerPixel =
        static_cast<unsigned int>(header[28]) |
        (static_cast<unsigned int>(header[29]) << 8);

    if (bitsPerPixel != 24)
    {
        std::cerr << "Error: Only 24-bit BMP images are supported.\n";
        return false;
    }

    return true;
}


// Move after BMP header
bool Decoder::skipBMPHeader()
{
    stego.clear();

    stego.seekg(BMP_HEADER_SIZE, std::ios::beg);

    if (!stego)
    {
        std::cerr << "Error: Cannot move past BMP header.\n";
        return false;
    }

    return true;
}


// Decode one byte
bool Decoder::decodeByte(unsigned char& data)
{
    data = 0;

    char imageByte;

    for (int bit = 7; bit >= 0; bit--)
    {
        if (!stego.get(imageByte))
        {
            return false;
        }

        unsigned char unsignedImageByte =
            static_cast<unsigned char>(imageByte);

        unsigned char extractedBit =
            unsignedImageByte & 1;

        data |= extractedBit << bit;
    }

    return true;
}


// Decode 32-bit unsigned integer
bool Decoder::decodeUInt32(std::uint32_t& value)
{
    value = 0;

    for (int bit = 31; bit >= 0; bit--)
    {
        char imageByte;

        if (!stego.get(imageByte))
        {
            return false;
        }

        unsigned char unsignedImageByte =
            static_cast<unsigned char>(imageByte);

        unsigned char extractedBit =
            unsignedImageByte & 1;

        value |=
            static_cast<std::uint32_t>(extractedBit) << bit;
    }

    return true;
}


// Decode string
bool Decoder::decodeString(std::string& data,
                           std::uint32_t length)
{
    data.clear();

    for (std::uint32_t i = 0; i < length; i++)
    {
        unsigned char byte;

        if (!decodeByte(byte))
        {
            return false;
        }

        data += static_cast<char>(byte);
    }

    return true;
}


// Decode magic string
bool Decoder::decodeMagicString()
{
    std::string magic;

    if (!decodeString(
            magic,
            static_cast<std::uint32_t>(MAGIC_STRING.size())))
    {
        std::cerr << "Error: Cannot decode magic string.\n";
        return false;
    }

    if (magic != MAGIC_STRING)
    {
        std::cerr << "Error: Invalid steganography image.\n";
        return false;
    }

    return true;
}


// Validate extension
bool Decoder::isValidExtension(
    const std::string& extension)
{
    if (extension.empty())
        return false;

    if (extension[0] != '.')
        return false;

    if (extension.size() > 20)
        return false;

    for (std::size_t i = 1;
         i < extension.size();
         i++)
    {
        unsigned char ch =
            static_cast<unsigned char>(extension[i]);

        if (!(std::isalnum(ch) ||
              extension[i] == '_' ||
              extension[i] == '-'))
        {
            return false;
        }
    }

    return true;
}


// Open output secret file
bool Decoder::openSecretFile(
    const std::string& extension)
{
    outputFile = "decoded" + extension;

    secret.open(outputFile, std::ios::binary);

    if (!secret)
    {
        std::cerr << "Error: Cannot create output file: "
                  << outputFile << '\n';

        return false;
    }

    std::cout << "Output file: "
              << outputFile << '\n';

    return true;
}


// Decode file extension
bool Decoder::decodeFileExtension()
{
    std::uint32_t extensionLength;

    if (!decodeUInt32(extensionLength))
    {
        std::cerr << "Error: Cannot decode extension length.\n";
        return false;
    }

    if (extensionLength == 0 ||
        extensionLength > 20)
    {
        std::cerr << "Error: Invalid extension length.\n";
        return false;
    }

    std::string extension;

    if (!decodeString(extension, extensionLength))
    {
        std::cerr << "Error: Cannot decode extension.\n";
        return false;
    }

    if (!isValidExtension(extension))
    {
        std::cerr << "Error: Invalid file extension in image.\n";
        return false;
    }

    std::cout << "Decoded extension: "
              << extension << '\n';

    // IMPORTANT:
    // Output file is opened ONLY AFTER extension has been decoded.

    return openSecretFile(extension);
}

// Decode secret file size
bool Decoder::decodeFileSize()
{
    std::uint32_t size;

    if (!decodeUInt32(size))
    {
        std::cerr << "Error: Cannot decode secret file size.\n";
        return false;
    }

    std::cout << "Secret file size: "
              << size
              << " bytes\n";

    return true;
}


// Decode secret data
bool Decoder::decodeSecretData()
{
    // File size is decoded separately.
    // We need to decode it again from the stream position,
    // so this function is intentionally not used directly
    // without the size being supplied.
    // This implementation is replaced below through
    // decode() where size is passed locally.

    return true;
}


// Close files
void Decoder::closeFiles()
{
    if (stego.is_open())
        stego.close();

    if (secret.is_open())
        secret.close();
}


// Main decoding function
bool Decoder::decode()
{
    if (!openStegoFile())
    {
        closeFiles();
        return false;
    }

    if (!validateBMP())
    {
        closeFiles();
        return false;
    }

    if (!skipBMPHeader())
    {
        closeFiles();
        return false;
    }

    if (!decodeMagicString())
    {
        closeFiles();
        return false;
    }

    // IMPORTANT:
    // Extension is decoded BEFORE output file is opened.
    if (!decodeFileExtension())
    {
        closeFiles();
        return false;
    }

    std::uint32_t secretSize;

    if (!decodeUInt32(secretSize))
    {
        std::cerr << "Error: Cannot decode secret file size.\n";
        closeFiles();
        return false;
    }

    std::cout << "Secret file size: "
              << secretSize
              << " bytes\n";

    for (std::uint32_t i = 0;
         i < secretSize;
         i++)
    {
        unsigned char byte;

        if (!decodeByte(byte))
        {
            std::cerr << "Error: Failed while decoding secret data.\n";
            closeFiles();
            return false;
        }

        secret.put(static_cast<char>(byte));

        if (!secret)
        {
            std::cerr << "Error: Failed writing decoded file.\n";
            closeFiles();
            return false;
        }
    }

    closeFiles();

    return true;
}