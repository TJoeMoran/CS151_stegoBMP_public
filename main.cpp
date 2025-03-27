#include <iostream>
#include <fstream>
#include <cstdint>
#include <string>
#include <cstring>
#include "stego.h"

using std::cout;
using std::cerr;
using std::cin;
using std::fstream;

int main(int argc, char*argv[])
{
    //check for a valid set of arguments
    if(strcmp(argv[0], "./stegoBMP") || argc < 4 || argc > 6)
    {
        cout << "Error: the arguments you entered are invalid#1\n";
        showHelp();
        exit(1);  
    }

    //check for encoding or decoding flags
    int choice;
    bool foundE = false,
            foundD = false;
    for(int i = 1; i < argc; i++)
    {
        if(!strcmp(argv[i],"-e") && !foundE)
        {
            choice = 1;
            foundE = true;
            break;
        }
        else if(!strcmp(argv[i],"-d") && !foundD)
        {
            choice = 2;
            foundD = true;
            break;
        }
    }
    if(!foundE && !foundD)
    {
        cout << "Error: the arguments you entered are invalid#2\n";
        showHelp();
        exit(1);   
    }

    //ENCODING STEP
    if(choice == 1 && argc == 6)
    {
        //get names of input and output images
        char *inputPic, *outputPic;
        bool foundInput = false,
             foundOutput = false;
        for(int i = 1; i < argc-1; i++)
        {
            if(!strcmp(argv[i],"-f") && !foundInput)
            {
                inputPic = argv[i+1]; //file name for input
                foundInput = true;
            }
            else if(!strcmp(argv[i],"-o") && !foundOutput)
            {
                outputPic = argv[i+1]; //file name for output
                foundOutput = true;
            }
        }
        if(!foundInput || !foundOutput)
        {
            cout << "Error: the arguments you entered are invalid#3\n";
            showHelp();
            exit(1);   
        }

        //open input image file
        fstream picture(inputPic, std::ios::binary | std::ios::in | std::ios::out);
        if(!picture)
        {
            cerr << "Error opening file\n";
            exit(1);
        }

        //Read first 2 bytes
        char magic[2];
        if(!picture.read(magic, sizeof(magic)))
        {
            cerr << "Error reading first 2 bytes\n";
            exit(1);
        }
        if(magic[0] != 'B' || magic[1] != 'M')
        {
            cerr << "Error: input file is not a BMP file\n";
            exit(1);
        }

        //read file size
        picture.seekg(2, std::ios::beg);
        uint32_t size;
        if(!picture.read(reinterpret_cast<char*>(&size),4))
        {
            std::cerr << "Error reading file size\n";
            exit(1);
        }

        //read offset
        picture.seekg(10, std::ios::beg);
        uint32_t offset;
        if(!picture.read(reinterpret_cast<char*>(&offset),4))
        {
            cerr << "Error reading offset bytes\n";
            exit(1);
        }

        //read compression
        picture.seekg(16, std::ios::cur);
        uint32_t compression;
        if(!picture.read(reinterpret_cast<char*>(&compression),4))
        {
            std::cerr << "Error reading compression\n";
            exit(1);
        }
        if(compression)
        {
            cout << "Error: input file is compressed and cannot be processed.\n";
            exit(1);
        }

        //find maximum character length of message
        size_t maxLength = (size - offset)/8;

        //display prompt
        std::string message;
        cout << "Ready to encode message!\n";
        cout << "Enter the message you would like to encode in " << inputPic << " (" << maxLength << " characters or less): \n";
        std::getline(cin, message);

        while(message.length() > maxLength)
        {
            cout << "Message is too long to fit inside the given image\n";
            cout << "Please enter a new message that is no longer than " << maxLength << " characters: \n";
            std::getline(cin, message);
        }

        //open new file to contain encoded message
        fstream messagePic(outputPic, std::ios::binary | std::ios::out);
        if(!messagePic)
        {
            cerr << "Error opening file\n";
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

    //DECODING STEP
    else if(choice == 2 && argc == 4)
    {
        //get name of input image
        char* inputPic;
        bool foundInput = false;
        for(int i = 1; i < argc-1; i++)
        {
            if(!strcmp(argv[i],"-f"))
            {
                inputPic = argv[i+1]; //file name for input
                foundInput = true;
                break;
            }
        }
        if(!foundInput)
        {
            cout << "Error: the arguments you entered are invalid#4\n";
            showHelp();
            exit(1);   
        }

        //open picture to read message from
        fstream codePic(inputPic, std::ios::in | std::ios::binary);
        if(!codePic)
        {
            cerr << "Error opening file\n";
            exit(1);
        }

        //Read first 2 bytes
        char magic[2];
        if(!codePic.read(magic, sizeof(magic)))
        {
            std::cerr << "Error reading first 2 bytes\n";
            exit(1);
        }
        if(magic[0] != 'B' || magic[1] != 'M')
        {
            cerr << "Error: input file is not a BMP file\n";
        }

        //read offset
        codePic.seekg(10, std::ios::beg);
        uint32_t offset;
        if(!codePic.read(reinterpret_cast<char*>(&offset),4))
        {
            cerr << "Error reading offset bytes\n";
            exit(1);
        }

        //read compression
        codePic.seekg(16, std::ios::cur);
        uint32_t compression;
        if(!codePic.read(reinterpret_cast<char*>(&compression),4))
        {
            std::cerr << "Error reading compression\n";
            exit(1);
        }
        if(compression)
        {
            cout << "Error: input file is compressed and cannot be processed.\n";
        }
        
        uint32_t codeLength;
        //read size of encoded message
        codePic.seekg(6, std::ios::beg);
        codePic.read(reinterpret_cast<char*>(&codeLength), sizeof(codeLength));

        //read portion containing message
        std::string codeMessage = "";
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
            //add decoded character to string
            codeMessage += codeChar;
        }

        //display decoded message
        if(codeMessage == "")
        {
            cout << "This file does not contain an encoded message\n";
        }
        else
        {
            cout << "Hidden message: \n" << codeMessage << std::endl;
        }
    }
    else  //if # of arguments does not fit with choice
    {
        cout << "Error: the arguments you entered are invalid#5\n";
        showHelp();   
    }

    return 0;
}