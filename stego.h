/**
 * @file stego.h
 * @author Joseph Moran
 * @brief Function/class definition file
 * @version 0.1
 * @date 2025-03-14
 */
#ifndef STEGO_H
#define STEGO_H

#include <iostream>
#include <fstream>
#include <cstdint>
#include <cstring>
using std::cout;
using std::cerr;

class Image
{
public:
    Image() {}  //default constructor
    Image(char* fileName, int mode);  //open for reading or writing based on choice/flag
    bool isBMP();
    uint32_t getSize();
    uint32_t getOffset();
    bool isCompressed();
    std::fstream* getObject() {return &mObject;}
    const std::fstream* getObject()const {
        return &mObject;
    }
    ~Image(); //close file
private:
    std::fstream mObject;
    uint32_t mSize;
    uint32_t mOffset;
};

void showHelp();
bool checkArgNum(int argc);
int getChoice(int argc, char*argv[]);
bool findInput(int argc, char*argv[], char* &input);
bool findOutput(int argc, char*argv[], char* &output);
void copyBytes(int startPos, int range, Image &source, Image &dest);

#endif