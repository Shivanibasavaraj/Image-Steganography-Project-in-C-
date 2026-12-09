#ifndef ENCODE_H
#define ENCODE_H

#include <fstream>
#include <string>
#include <cstdint>
using namespace std ;

class Encoder
{
private:
    string sourceImage;
    string secretFile;
    string outputImage;

    ifstream source;
    ifstream secret;
    ofstream output;

public:
    Encoder(const string& sourceImage,
            const string& secretFile,
            const string& outputImage);

    bool encode();

private:
    bool openFiles();
    bool validateBMP();
    bool checkCapacity();
    bool copyBMPHeader();

    bool encodeMagicString();
    bool encodeFileExtension();
    bool encodeFileSize();
    bool encodeSecretData();

    bool encodeByte(unsigned char data);
    bool encodeUInt32(uint32_t value);
    bool encodeString(const string& data);

    string getFileExtension();
    uint32_t getSecretFileSize();

    void copyRemainingData();
    void closeFiles();
};

#endif