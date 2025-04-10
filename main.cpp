/**
 * @file main.cpp
 * @author Joseph Moran
 * @brief This is a digital steganography command line tool.
 * @version 0.1
 * @date 2025-03-14
 */
#include <iostream>
#include <fstream>
#include <cstdint>
#include <string>
#include "stego.h"
using std::cout;
using std::cin;

int main(int argc, char*argv[])
{
    //check for a valid range of arguments
    if(!checkArgNum(argc))
    {
        cout << "Error: you entered too many or too few arguments\n\n";
        showHelp();
        exit(1);  
    }

    //check for encoding or decoding flags
    int choice = getChoice(argc, argv);
    if(!choice)
    {
        cout << "Error: you must include an encoding or decoding flag\n\n";
        showHelp();
        exit(1);   
    }

    //indicates file opening mode - 1 for input/output, 2 for output only, 3 for input only
    int fileMode;

    //ENCODING STEP
    if(choice == 1 && argc == 6)
    {
        //get names of input and output images
        char *inputPic, *outputPic;
        bool foundI = findInput(argc, argv, inputPic);
        bool foundO = findOutput(argc, argv, outputPic);
        //check if file names were not found
        if(!foundI || !foundO)
        {
            cout << "Error: you must specify an input and output file\n\n";
            showHelp();
            exit(1);   
        }

        //open input image
        fileMode = 1;  //input and output
        Image pic1(inputPic, fileMode);

        //Read first 2 bytes
        if(!pic1.isBMP())
        {
            cout << "Error: input file is not a BMP file\n\n";
            exit(1);
        }

        //read file size
        uint32_t size = pic1.getSize();
        
        //read offset
        uint32_t offset = pic1.getOffset();
        
        //read compression
        if(pic1.isCompressed())
        {
            cout << "Error: input file is compressed and cannot be processed.\n";
            exit(1);
        }

        //find maximum character length of message
        size_t maxLength = (size - offset)/8;

        //display prompt
        std::string message;
        cout << "Ready to encode message!\n";
        cout << "Enter the message you would like to encode in the image " << inputPic << " (" << maxLength << " characters or less): \n";
        std::getline(cin, message);

        //check message length
        while(message.length() > maxLength)
        {
            cout << "Message is too long to fit inside the given image\n";
            cout << "Please enter a new message that is no longer than " << maxLength << " characters: \n";
            std::getline(cin, message);
        }

        //open new file to contain encoded message
        fileMode = 2; //output only
        Image pic2(outputPic, fileMode);
        
        //copy first 6 bytes
        copyBytes(0, 6, pic1, pic2);
        
        //write message size into file header
        uint32_t length = message.length();
        (pic2.getObject())->write(reinterpret_cast<char*>(&length), sizeof(length));

        //copy rest of header
        copyBytes(10, offset-10, pic1, pic2);
        
        //encode message
        //copy pixel array
        uint8_t pixels[size-offset];
        (pic1.getObject())->seekg(offset, std::ios::beg);
        (pic1.getObject())->read(reinterpret_cast<char*>(pixels), sizeof(pixels));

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

        (pic2.getObject())->write(reinterpret_cast<char*>(pixels), sizeof(pixels));
        cout << "Message encoded successfully\n";
    }

    //DECODING STEP
    else if(choice == 2 && argc == 4)
    {
        //get name of input image
        char *inputPic;
        bool foundI = findInput(argc, argv, inputPic);
        //check if file names were not found
        if(!foundI)
        {
            cout << "Error: you must specify an input file\n\n";
            showHelp();
            exit(1);   
        }

        //open picture to read message from
        fileMode = 3;  //input and output
        Image pic3(inputPic, fileMode);

        //Read first 2 bytes
        if(!pic3.isBMP())
        {
            cout << "Error: input file is not a BMP file\n";
            exit(1);
        }

        //read offset
        uint32_t offset = pic3.getOffset();

        //read compression
        if(pic3.isCompressed())
        {
            cout << "Error: input file is compressed and cannot be processed.\n";
            exit(1);
        }
        
        //read size of encoded message
        uint32_t codeLength;
        (pic3.getObject())->seekg(6, std::ios::beg);
        (pic3.getObject())->read(reinterpret_cast<char*>(&codeLength), sizeof(codeLength));

        //read portion containing message
        std::string codeMessage = "";
        uint8_t secretPixels[codeLength*8]; 
        (pic3.getObject())->seekg(offset, std::ios::beg);
        (pic3.getObject())->read(reinterpret_cast<char*>(secretPixels), sizeof(secretPixels));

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
        cout << "Error: the arguments you entered are invalid\n\n";
        showHelp();   
    }

    return 0;
}