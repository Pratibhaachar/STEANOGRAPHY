#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include "common.h"

/* 
   DECODING PROCESS 
   
   This file reads a stego BMP image and extracts the
   hidden secret file from it using the LSB decoding method.

   Steps followed:
   1. Read and check the input arguments.
   2. Open the stego image file.
   3. Decode the magic string to confirm stego image.
   4. Decode secret file extension and its size.
   5. Decode secret file size and actual hidden data.
   6. Write decoded data into a new output file.
*/


/* 
   Function Name : read_and_validate_decode_args
   Purpose       : To validate decoding command line arguments.
   
   Points:
   - Checks if stego image name is given and ends with .bmp.
   - Checks for output file name and avoids multiple extensions.
   - If output name not given, sets default name "decoded".
*/
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (argv[2] == NULL)
    {
        printf("ERROR: Please provide stego image file name.\n");
        return e_failure;
    }

    // check for valid .bmp image
    if (strstr(argv[2], ".bmp") == NULL || strcmp(strstr(argv[2], ".bmp"), ".bmp") != 0)
    {
        printf("ERROR: Invalid image format. Only .bmp supported.\n");
        return e_failure;
    }
    decInfo->stego_image_fname = argv[2]; // store image name

    // check output file name
    if (argv[3] != NULL)
    {
        int dot_count = 0;
        for (int i = 0; argv[3][i] != '\0'; i++)
        {
            if (argv[3][i] == '.')
            {
                dot_count++; // count dots to avoid multiple extensions
            }
        }

        if (dot_count > 1)
        {
            printf("ERROR: Invalid output file. Multiple extensions not allowed.\n");
            return e_failure;
        }

        // separate name and extension
        char *dot = strchr(argv[3], '.');
        if (dot)
        {
            *dot = '\0'; // remove extension part
        }
        decInfo->output_fname = argv[3];
    }
    else
    {
        decInfo->output_fname = "decoded"; // default output name
    }

    return e_success;
}

/* 
   Function Name : open_files_decode
   Purpose       : To open the stego image file for decoding.
   
   Points:
   - Opens the image file in read-binary mode.
   - Checks if the file exists.
   - Returns success or failure.
*/
Status open_files_decode(DecodeInfo *decInfo)
{
    printf("INFO: Opening required files\n");

    // open stego image in read mode
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }

    printf("INFO: Opened %s\n", decInfo->stego_image_fname);
    return e_success;
}

/* 
   Function Name : decode_byte_from_lsb
   Purpose       : To extract one byte of data from 8 image bytes.
   
   Points:
   - Reads LSBs of 8 bytes and forms one secret byte.
*/
char decode_byte_from_lsb(char *image_buffer)
{
    char data = 0;

    // read each LSB bit from 8 bytes to form a character
    for (int i = 0; i < 8; i++)
    {
        data = (data << 1) | (image_buffer[i] & 1);
    }

    return data;
}

/* 
   Function Name : decode_int_from_lsb
   Purpose       : To extract integer values like file size or extension size.
   
   Points:
   - Reads 32 image bytes.
   - Collects LSBs to form an integer value.
*/
int decode_int_from_lsb(FILE *fptr_stego_image)
{
    char arr[32];
    fread(arr, 1, 32, fptr_stego_image); // read 32 bytes from image

    int value = 0;
    // combine 32 bits to form integer
    for (int i = 0; i < 32; i++)
    {
        value = (value << 1) | (arr[i] & 1);
    }

    return value;
}

/* 
   Function Name : decode_magic_string
   Purpose       : To verify if the image contains hidden data.
   
   Points:
   - Reads the magic string "#*" from the image.
   - Confirms if the stego image is valid.
*/
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char arr[8], ch;

    printf("INFO: Decoding Magic String Signature\n");
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET); // skip BMP header

    // read and compare each character of magic string
    for (int i = 0; i < strlen(magic_string); i++)
    {
        fread(arr, 1, 8, decInfo->fptr_stego_image);
        ch = decode_byte_from_lsb(arr);

        if (ch != magic_string[i])
        {
            printf("ERROR: Magic string mismatch. Invalid stego file.\n");
            return e_failure;
        }
    }

    printf("INFO: Done\n");
    return e_success;
}

/* 
   Function Name : decode_secret_file_extn_size
   Purpose       : To get the size of the secret file extension.
   
   Points:
   - Uses decode_int_from_lsb to read 32 bits.
*/
int decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    int size = decode_int_from_lsb(decInfo->fptr_stego_image); // decode 32 bits for extn size
    return size;
}

/* 
   Function Name : decode_secret_file_extn
   Purpose       : To extract the secret file’s extension (like ".txt").
   
   Points:
   - Reads each character of the extension.
   - Stores it into extn array.
*/
Status decode_secret_file_extn(char *extn, int size, DecodeInfo *decInfo)
{
    char arr[8];

    // read 8 bytes for each char in extension
    for (int i = 0; i < size; i++)
    {
        fread(arr, 1, 8, decInfo->fptr_stego_image);
        extn[i] = decode_byte_from_lsb(arr);
    }

    extn[size] = '\0'; // terminate extension string

    printf("INFO: Decoding Output File Extension\n");
    printf("INFO: Done\n");

    return e_success;
}

/* 
   Function Name : decode_secret_file_size
   Purpose       : To get total size of the hidden secret file.
   
   Points:
   - Reads 32 bits and converts to integer size.
*/
long decode_secret_file_size(DecodeInfo *decInfo)
{
    long size = decode_int_from_lsb(decInfo->fptr_stego_image); // decode 32 bits for file size
    return size;
}

/* 
   Function Name : decode_secret_file_data
   Purpose       : To extract the actual hidden content of secret file.
   
   Points:
   - Creates a new output file to store extracted data.
   - Reads bytes from image and reconstructs original data.
*/
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char arr[8];
    char ch;
    char final_output_name[50];

    // form output filename (decoded + extension)
    strcpy(final_output_name, decInfo->output_fname);
    strcat(final_output_name, decInfo->extn_secret_file);

    // open file to write decoded data
    FILE *fptr_output = fopen(final_output_name, "w");
    if (fptr_output == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open output file %s\n", final_output_name);
        return e_failure;
    }

    printf("INFO: Output File not mentioned. Creating %s as default\n", final_output_name);
    printf("INFO: Opened %s\n", final_output_name);

    // decode file data byte by byte
    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        fread(arr, 1, 8, decInfo->fptr_stego_image);
        ch = decode_byte_from_lsb(arr); // extract one character
        fputc(ch, fptr_output); // write to output file
    }

    fclose(fptr_output); // close output file

    printf("INFO: Done\n");
    return e_success;
}

/* 
   Function Name : do_decoding
   Purpose       : Main decoding function that runs all decoding steps.
   
   Points:
   - Opens stego image and checks magic string.
   - Decodes extension, file size and file data.
   - Writes extracted data to output file.
*/
Status do_decoding(DecodeInfo *decInfo)
{
    printf("INFO: ## Decoding Procedure Started ##\n");

    // open stego image file
    if (open_files_decode(decInfo) == e_failure)
    {
        return e_failure;
    }

    // get size for reference (not mandatory)
    get_image_size_for_bmp(decInfo->fptr_stego_image);

    // check magic string to verify image
    if (decode_magic_string("#*", decInfo) == e_failure)
    {
        return e_failure;
    }

    // decode secret file extension size and extension
    int extn_size = decode_secret_file_extn_size(decInfo);
    decode_secret_file_extn(decInfo->extn_secret_file, extn_size, decInfo);

    // decode file size
    decInfo->size_secret_file = decode_secret_file_size(decInfo);
    printf("INFO: Decoding %s File Size\n", decInfo->extn_secret_file);
    printf("INFO: Done\n");

    // decode file data
    printf("INFO: Decoding %s File Data\n", decInfo->extn_secret_file);
    decode_secret_file_data(decInfo);
    printf("INFO: Done\n");

    fclose(decInfo->fptr_stego_image); // close stego file

    printf("INFO: ## Decoding Done Successfully ##\n");
    return e_success;
}
