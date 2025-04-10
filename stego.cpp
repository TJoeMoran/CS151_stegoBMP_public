/**
 * @file stego.cpp
 * @author Joseph Moran
 * @brief Function/class implementation file
 * @version 0.1
 * @date 2025-03-14
 */
#include "stego.h"

/**
 * @brief Image constructor that accepts file name and determines open mode
 * 
 * @param fileName  name of file
 * @param mode  selects between input only, output only, or both
 */
Image::Image(char* fileName, int mode)  //open for reading or writing based on choice/flag
{
    //open file
    if(mode == 1)
    {
        mObject.open(fileName, std::ios::binary | std::ios::in | std::ios::out);
    }
    else if(mode == 2)
    {
        mObject.open(fileName, std::ios::binary | std::ios::out);
    }
    else
    {
        mObject.open(fileName, std::ios::binary | std::ios::in);
    }
    //error check
    if(!mObject)
    {
        cerr << "Error: failed to open file\n";
        exit(1);
    }
}

/**
 * @brief checks image to ensure it is in BMP file format
 * 
 * @return true  if file is a BMP
 * @return false  if file is not a BMP
 */
bool Image::isBMP()
{
    char magic[2];
    //read first 2 bytes  
    if(!mObject.read(magic, sizeof(magic)))
    {
        cerr << "Error: unable to identify file type\n";
        exit(1);
    }
    if(magic[0] != 'B' || magic[1] != 'M')
    {
        return false;
    }
    return true;
}

/**
 * @brief reads file size from file header
 * 
 * @return uint32_t   file size
 */
uint32_t Image::getSize()
{
    mObject.seekg(2, std::ios::beg);
    if(!mObject.read(reinterpret_cast<char*>(&mSize),4))
    {
        cerr << "Error: failed to read file size\n";
        exit(1);
    }
    return mSize;
}

/**
 * @brief reads pixel array offset from file header
 * 
 * @return uint32_t   pixel array offset
 */
uint32_t Image::getOffset()
{
    mObject.seekg(10, std::ios::beg);
    if(!mObject.read(reinterpret_cast<char*>(&mOffset),4))
    {
        cerr << "Error: failed to read offset bytes\n";
        exit(1);
    }
    return mOffset;
}

/**
 * @brief checks if file has any compression
 * 
 * @return true   if file is compressed
 * @return false   if file is not compressed
 */
bool Image::isCompressed()
{
    uint32_t compression;
    mObject.seekg(16, std::ios::cur);
    if(!mObject.read(reinterpret_cast<char*>(&compression),4))
    {
        cerr << "Error: failed to read file compression\n";
        exit(1);
    }
    if(compression)
    {
        return true;
    }
    return false;
}

Image::~Image()
{
    mObject.close();
    //cout << "Destructor is called\n";
}

/**
 * @brief Displays a help menu before exiting the program
 * when the user enters an invalid list of arguments in the command line
 */
void showHelp()
{
    cout << "Steganography Tool Command Format\n";
    cout << "To encode a message: ./stegoBMP -e -f <inputFile.bmp> -o <outputFile.bmp>\n";
    cout << "To decode a message: ./stegoBMP -d -f <inputFile.bmp>\n";
    cout << "Try running the program again using either of these formats\n";
}

/**
 * @brief checks argument list to detect too few or too many arguments
 * 
 * @param argc  # of arguments
 * @return true   if # of arguments is allowed
 * @return false   if # of arguments is too many or too few
 */
bool checkArgNum(int argc)
{
    if(argc < 4 || argc > 6)
    {
        return false;
    }
    return true;
}

/**
 * @brief identify "-e" or "-d" flag from argument list
 * 
 * @param argc  # of arguments
 * @param argv  argument list
 * @return int   1 for encoding, 2 for decoding, 0 if not found
 */
int getChoice(int argc, char*argv[])
{
    for(int i = 1; i < argc; i++)
    {
        if(!strcmp(argv[i],"-e"))
        {
            return 1;  //encoding
        }
        else if(!strcmp(argv[i],"-d"))
        {
            return 2;  //decoding
        }
    }
    return 0;
}

/**
 * @brief checks for an input file and returns file name
 * 
 * @param argc # of arguments
 * @param argv  argument list
 * @param input  file name
 * @return true  if input file was found
 * @return false   if input file wasa not found
 */
bool findInput(int argc, char*argv[], char* &input)
{
    for(int i = 1; i < argc-1; i++)
    {
        if(!strcmp(argv[i],"-f"))
        {
            input = argv[i+1]; //file name for input
            return true;
        }
    }
    return false;
}

/**
 * @brief checks for an output file and returns file name
 * 
 * @param argc # of arguments
 * @param argv  argument list
 * @param output  file name
 * @return true  if output file was found
 * @return false   if output file wasa not found
 */
bool findOutput(int argc, char*argv[], char* &output)
{
    for(int i = 1; i < argc-1; i++)
    {
        if(!strcmp(argv[i],"-o"))
        {
            output = argv[i+1]; //file name for output
            return true;
        }
    }
    return false;
}

/**
 * @brief copies bytes from one Image file to another; starts at the given position
 * in the input file and copies through the given range
 * 
 * @param startPos  starting position in input file
 * @param range     # of bytes to copy
 * @param source    source Image
 * @param dest      destination Image
 */
void copyBytes(int startPos, int range, Image &source, Image &dest)
{
    uint8_t intro[range];
    (source.getObject())->seekg(startPos, std::ios::beg);//move to start position
    (source.getObject())->read(reinterpret_cast<char*>(intro), sizeof(intro));//read first 6 bytes
    (dest.getObject())->write(reinterpret_cast<char*>(intro), sizeof(intro));
}