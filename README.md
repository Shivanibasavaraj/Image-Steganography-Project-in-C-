# Image Steganography in C++

## Project Overview

Image Steganography is a C++ application that allows users to hide secret information inside BMP image files and retrieve the hidden information through a decoding process.

The project uses Least Significant Bit (LSB) steganography to embed secret data into image pixels without causing noticeable visual changes to the original image.

## Features

- Encode secret data into BMP images.
- Decode and retrieve hidden information.
- Supports command-line argument handling using `argc` and `argv`.
- Performs image file handling and binary data manipulation.
- Maintains the BMP image format during encoding and decoding.

## Technologies Used

- Programming Language: C++
- Compiler: GCC / G++
- Standard: C++17
- File Handling
- Bitwise Operations

## Concepts Implemented

- Command-line arguments (`argc` and `argv`)
- File handling in C++.
- Binary file processing.
- Bitwise operations.
- LSB-based data encoding and decoding.
- Error handling and validation.

## Project Structure

```text
Image-Steganography/
│
├── encode.cpp
├── decode.cpp
├── types.h
├── common.h
├── main.cpp
└── README.md
```

*Note: Update the filenames above to match your actual project structure.*

## Compilation

Compile the project using G++:

```bash
g++ *.cpp -std=c++17 -o steganography
```

## Execution

Run the program with the required command-line arguments:

```bash
./steganography
```

Provide the appropriate encoding or decoding options and file arguments supported by the application.

## Applications

- Secure information sharing.
- Data hiding in digital images.
- Information security research.
- Digital media security.

## Learning Outcomes

- Understanding image steganography.
- Implementing LSB encoding and decoding.
- Working with BMP image files.
- Understanding binary file operations.
- Applying bitwise operations in C++.
- Developing command-line applications.

## Author

Shivani B.
