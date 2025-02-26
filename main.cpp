#include <iostream>
#include <fstream>
#include <cstdint>

using std::cout;
using std::fstream;

int main()
{
    fstream picture("NICcp.bmp", std::ios::binary | std::ios::in | std::ios::out);
    if(!picture)
    {
        std::cerr << "Error opening file\n";
        exit(1);
    }
    //Read first 2 bytes
    char magic[2];
    picture.read(magic, sizeof(magic));
    if(!picture.read(magic, sizeof(magic)))
    {
        std::cerr << "Error reading first 2 bytes\n";
        exit(1);
    }

    if(magic[0] == 'B' && magic[1] == 'M')
    {
        cout << "It is a BMP file\n";
    }
    else
    {
        cout << "Not a BMP file\n";
    }

    picture.seekg(10, std::ios::beg);
    uint32_t offset;
    if(!picture.read(reinterpret_cast<char*>(&offset),4))
    {
        std::cerr << "Error reading offset bytes\n";
        exit(1);
    }
    cout << "Pixel array starts at " << offset << " = 0x" <<std::hex<<offset<< "\n";

    picture.seekg(16, std::ios::cur);
    uint32_t compression;
    if(!picture.read(reinterpret_cast<char*>(&compression),4))
    {
        std::cerr << "Error reading compression\n";
        exit(1);
    }
    if(compression == 0)
    {
        cout << "File has no compression\n";
    }
    else
    {
        cout << "File is compressed - it cannot be processed.\n";
    }


    return 0;
}