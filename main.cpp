#include <iostream>
#include <string>

#include "Types.h"
#include "Encode.h"
#include "Decode.h"


Operation checkOperation(const std::string& operation)
{
    if (operation == "-e")
        return Operation::ENCODE;

    if (operation == "-d")
        return Operation::DECODE;

    return Operation::INVALID;
}


void printUsage()
{
    std::cout << "\n";
    std::cout << "Steganography\n";
    std::cout << "-------------\n";
    std::cout << "Encoding:\n";
    std::cout << "  ./steg -e source.bmp secret.txt\n";
    std::cout << "  ./steg -e source.bmp secret.txt output.bmp\n";
    std::cout << "\n";

    std::cout << "Decoding:\n";
    std::cout << "  ./steg -d stego.bmp\n";
    std::cout << "\n";
}


int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        printUsage();
        return 1;
    }

    Operation operation =
        checkOperation(argv[1]);



    // ENCODE
    if (operation == Operation::ENCODE)
    {
        if (argc != 4 && argc != 5)
        {
            std::cerr << "Error: Invalid encoding arguments.\n";
            printUsage();

            return 1;
        }

        std::string sourceImage = argv[2];
        std::string secretFile = argv[3];

        std::string outputImage;

        if (argc == 5)
        {
            outputImage = argv[4];
        }
        else
        {
            outputImage = "stego.bmp";
        }

        Encoder encoder(
            sourceImage,
            secretFile,
            outputImage
        );

        if (encoder.encode())
        {
            std::cout << "\nEncoding successful!\n";
            std::cout << "Stego image: "
                      << outputImage
                      << '\n';

            return 0;
        }

        std::cerr << "\nEncoding failed.\n";

        return 1;
    }


    // DECODE
  

    if (operation == Operation::DECODE)
    {
        if (argc != 3)
        {
            std::cerr << "Error: Invalid decoding arguments.\n";
            printUsage();

            return 1;
        }

        std::string stegoImage = argv[2];

        Decoder decoder(stegoImage);

        if (decoder.decode())
        {
            std::cout << "\nDecoding successful!\n";

            return 0;
        }

        std::cerr << "\nDecoding failed.\n";

        return 1;
    }


    // INVALID
    std::cerr << "Error: Invalid operation '"
              << argv[1]
              << "'.\n";

    printUsage();

    return 1;
}