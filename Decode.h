#ifndef DECODE_H
#define DECODE_H

#include <fstream>
#include <string>
#include <cstdint>

class Decoder
{
private:
    std::string stegoImage;
    std::string outputFile;

    std::ifstream stego;
    std::ofstream secret;

public:
    explicit Decoder(const std::string& stegoImage);

    bool decode();

private:
    bool openStegoFile();
    bool validateBMP();
    bool skipBMPHeader();

    bool decodeMagicString();
    bool decodeFileExtension();
    bool decodeFileSize();
    bool decodeSecretData();

    bool decodeByte(unsigned char& data);
    bool decodeUInt32(std::uint32_t& value);
    bool decodeString(std::string& data, std::uint32_t length);

    bool openSecretFile(const std::string& extension);
    bool isValidExtension(const std::string& extension);

    void closeFiles();
};

#endif