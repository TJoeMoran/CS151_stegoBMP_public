#include "stego.h"

void showHelp()
{
    cout << "Steganography Tool Command Line Help\n";
    cout << "To encode a message: ./stegoBMP -e -f <inputFile.bmp> -o <outputFile.bmp>\n";
    cout << "To decode a message: ./stegoBMP -d -f <inputFile.bmp>\n";
    cout << "Try running the program again using either of these formats\n";
}