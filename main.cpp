#include <iostream>
#include <fstream>
#include <cstdint>
#include <string>

using std::cout;
using std::cin;
using std::fstream;

int main(int argc, char*argv[])
{
    //choose encoding or decoding
    int choice;
    choice = 2;

    if(choice == 1)
    {
        //open image file
        fstream picture("book.bmp", std::ios::binary | std::ios::in | std::ios::out);
        if(!picture)
        {
            std::cerr << "Error opening file\n";
            exit(1);
        }

        //Read first 2 bytes
        char magic[2];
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

        //read file size
        picture.seekg(2, std::ios::beg);
        uint32_t size;
        if(!picture.read(reinterpret_cast<char*>(&size),4))
        {
            std::cerr << "Error reading file size\n";
            exit(1);
        }
        cout << "Size of file is " << size << " bytes\n";

        //read offset
        picture.seekg(10, std::ios::beg);
        uint32_t offset;
        if(!picture.read(reinterpret_cast<char*>(&offset),4))
        {
            std::cerr << "Error reading offset bytes\n";
            exit(1);
        }
        cout << "Pixel array starts at " << offset << " = 0x" <<std::hex<<offset<< "\n";

        //read compression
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

        size_t maxLength = (size - offset)/8;
        cout << "Maximum length of message is " <<std::dec<< maxLength << " bytes\n";

        std::string message;
        cout << "Ready to encode message!\n";
        cout << "Enter the message you would like to encode in the image (" << maxLength << " characters or less): \n";
        std::getline(cin, message);

        while(message.length() > maxLength)
        {
            cout << "Message is too long to fit inside the given image\n";
            cout << "Please enter a new message that is no longer than " << maxLength << " characters: \n";
            std::getline(cin, message);
        }

        //open new file to contain encoded message
        fstream messagePic("BookSecret.bmp", std::ios::binary | std::ios::out);
        if(!messagePic)
        {
            std::cerr << "Error opening file\n";
            exit(1);
        }

        //copy first 6 bytes
        uint8_t intro[6];
        picture.seekg(0L, std::ios::beg);//move to beginning of file
        picture.read(reinterpret_cast<char*>(intro), sizeof(intro));//read first 6 bytes
        messagePic.write(reinterpret_cast<char*>(intro), sizeof(intro));

        //write message size into file header
        uint32_t length = message.length();
        messagePic.write(reinterpret_cast<char*>(&length), sizeof(length));

        //copy rest of header
        uint8_t header[offset-10];
        picture.seekg(10, std::ios::beg);
        picture.read(reinterpret_cast<char*>(header), sizeof(header));
        messagePic.write(reinterpret_cast<char*>(header), sizeof(header));

        //copy pixel array
        uint8_t pixels[size-offset];
        picture.seekg(offset, std::ios::beg);
        picture.read(reinterpret_cast<char*>(pixels), sizeof(pixels));

        //encode message
        for(size_t i = 0; i < length; i++)
        {
            for(int j = 0; j < 8; j++)
            {
                if((message[i] >> (7-j)) & 1)
                {
                    pixels[(8*i)+j] |= 0b00000001;
                }
                else
                {
                    pixels[(8*i)+j] &= 0b11111110;
                }
            }
        }

        messagePic.write(reinterpret_cast<char*>(pixels), sizeof(pixels));
    }
    else if(choice == 2)
    {
        //open picture to read message from
        fstream codePic("BookSecret.bmp", std::ios::in | std::ios::binary);
        if(!codePic)
        {
            std::cerr << "Error opening file\n";
            exit(1);
        }

        //Read first 2 bytes
        char magic[2];
        if(!codePic.read(magic, sizeof(magic)))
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

        //read offset
        codePic.seekg(10, std::ios::beg);
        uint32_t offset;
        if(!codePic.read(reinterpret_cast<char*>(&offset),4))
        {
            std::cerr << "Error reading offset bytes\n";
            exit(1);
        }
        cout << "Pixel array starts at " << offset << " = 0x" <<std::hex<<offset<< "\n";

        //read compression
        codePic.seekg(16, std::ios::cur);
        uint32_t compression;
        if(!codePic.read(reinterpret_cast<char*>(&compression),4))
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

        uint32_t codeLength;
        //read size of encoded message
        codePic.seekg(6, std::ios::beg);
        codePic.read(reinterpret_cast<char*>(&codeLength), sizeof(codeLength));
        cout << "Hidden message is " << codeLength << " characters long\n";

        //read portion containing message
        std::string codeMessage;
        uint8_t secretPixels[codeLength*8]; 
        codePic.seekg(offset, std::ios::beg);
        codePic.read(reinterpret_cast<char*>(secretPixels), sizeof(secretPixels));

        //decode message from pixels
        for(size_t i = 0; i < codeLength; i++)
        {
            //decode each character
            uint8_t codeChar = 0; //store each individual character as it's decoded
            for(int j = 0; j < 8; j++)
            {
                if(secretPixels[8*i+j] & 0b00000001)
                {
                    codeChar = ((codeChar >> (7-j)) | 0b00000001) << (7-j);
                }
            }
            cout << "Hidden character: " << codeChar << std::endl;
            //add decoded character to string
            codeMessage += codeChar;
        }
        cout << "Hidden message: " << codeMessage << std::endl;
    }
    else
    {
        cout << "Invalid choice was selected\n";
    }

    return 0;
}