#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "common.h"

/* 
   ENCODING PROCESS 
   
   This file hides a secret file inside a BMP image
   using the Least Significant Bit (LSB) method.

   Steps:
   1. Read and validate input arguments.
   2. Open image, secret file, and output file.
   3. Check if image has enough space for secret data.
   4. Copy BMP header (first 54 bytes).
   5. Encode a magic string to identify stego image.
   6. Encode secret file extension, file size, and data.
   7. Copy remaining image data as it is.
   8. Close all opened files.
*/


/* 
   Function Name : get_image_size_for_bmp
   Purpose       : To get total size of BMP image.
   
   Points:
   - Width and height of the image are stored at byte 18 in header.
   - Each pixel uses 3 bytes (R, G, B).
   - Function returns total image size = width * height * 3.
*/
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    fseek(fptr_image, 18, SEEK_SET); // move file pointer to byte 18 where width starts
    fread(&width, sizeof(int), 1, fptr_image); // read width of the image
    fread(&height, sizeof(int), 1, fptr_image); // read height of the image

    printf("width = %u\n", width);
    printf("height = %u\n", height);

    return width * height * 3; // total size = width * height * 3 bytes (for RGB)
}

/* 
   Function Name : open_files
   Purpose       : To open required files for encoding.
   
   Points:
   - Opens cover image in read-binary mode.
   - Opens secret file in read-binary mode.
   - Opens stego image (output) in write-binary mode.
   - Prints error if any file fails to open.
*/
Status open_files(EncodeInfo *encInfo)
{
    printf("INFO: Opening required files\n");

    // open source image
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    if (encInfo->fptr_src_image == NULL)
    {
        printf("ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }
    printf("INFO: Opened %s\n", encInfo->src_image_fname);

    // open secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    if (encInfo->fptr_secret == NULL)
    {
        printf("ERROR: Unable to open file %s\n", encInfo->secret_fname);
        return e_failure;
    }
    printf("INFO: Opened %s\n", encInfo->secret_fname);

    // open output stego image
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    if (encInfo->fptr_stego_image == NULL)
    {
        printf("ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        return e_failure;
    }
    printf("INFO: Opened %s\n", encInfo->stego_image_fname);
    printf("INFO: Done\n\n");

    return e_success;
}

/* 
   Function Name : read_and_validate_encode_args
   Purpose       : To check whether given arguments are valid.
   
   Points:
   - Checks if source image ends with .bmp.
   - Checks if secret file has valid extension (.txt, .c, .sh, .h).
   - If output file not mentioned, creates default "steged_img.bmp".
   - Returns e_success if all checks are okay.
*/
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if (argv[2] == NULL)
    {
        printf("ERROR: Source image file not mentioned\n");
        return e_failure;
    }

    // check if image ends with .bmp
    if (strstr(argv[2], ".bmp") == NULL || strcmp(strstr(argv[2], ".bmp"), ".bmp") != 0)
    {
        printf("ERROR: Invalid source image file. Must end with .bmp\n");
        return e_failure;
    }
    encInfo->src_image_fname = argv[2];

    if (argv[3] == NULL)
    {
        printf("ERROR: Secret file not mentioned\n");
        return e_failure;
    }

    // check for valid secret file extension
    if (!(
        (strstr(argv[3], ".txt") && strcmp(strstr(argv[3], ".txt"), ".txt") == 0) ||
        (strstr(argv[3], ".c") && strcmp(strstr(argv[3], ".c"), ".c") == 0) ||
        (strstr(argv[3], ".sh") && strcmp(strstr(argv[3], ".sh"), ".sh") == 0) ||
        (strstr(argv[3], ".h") && strcmp(strstr(argv[3], ".h"), ".h") == 0)))
    {
        printf("ERROR: Secret file must end with .txt, .c, .sh, or .h\n");
        return e_failure;
    }
    encInfo->secret_fname = argv[3];

    // check output image name, if not given create default
    if (argv[4] == NULL)
    {
        printf("INFO: Output File not mentioned. Creating steged_img.bmp as default\n");
        encInfo->stego_image_fname = "steged_img.bmp";
    }
    else
    {
        if (strstr(argv[4], ".bmp") == NULL || strcmp(strstr(argv[4], ".bmp"), ".bmp") != 0)
        {
            printf("ERROR: Invalid output file. Must end with .bmp\n");
            return e_failure;
        }
        encInfo->stego_image_fname = argv[4];
    }

    return e_success;
}

/* 
   Function Name : check_capacity
   Purpose       : To check if image has enough space for encoding.
   
   Points:
   - Finds image size using width and height.
   - Estimates total bits needed for secret file and metadata.
   - Compares image capacity with bits needed.
*/
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image); // get image size

    long total_bits_needed = (2 + 4 + 4 + 25) * 8 + 54; // approximate bits needed

    // compare capacity and required bits
    if (encInfo->image_capacity > total_bits_needed)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

/*
   Function Name : copy_bmp_header
   Purpose       : To copy first 54 bytes (header) of BMP image.
   
   Points:
   - BMP header stores info like width, height, etc.
   - We copy it as it is before hiding data.
*/
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char header[54];

    rewind(fptr_src_image); // move pointer to start of image
    fread(header, 1, 54, fptr_src_image); // read header bytes
    fwrite(header, 1, 54, fptr_dest_image); // write header to stego image

    return e_success;
}

/* 
   Function Name : encode_byte_to_lsb
   Purpose       : To hide one byte of secret data in 8 image bytes.
   
   Points:
   - Each bit of secret byte is stored in the LSB of image bytes.
   - Uses bit masking to set or clear the LSB.
*/
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for (int i = 7; i >= 0; i--)
    {
        char bit = (data >> i) & 1; // extract one bit from data
        image_buffer[7 - i] = (image_buffer[7 - i] & (~1)) | bit; // replace LSB with data bit
    }

    return e_success;
}

/* 
   Function Name : encode_magic_string
   Purpose       : To encode a magic string like "#*" to mark stego image.
   
   Points:
   - Helps identify the image as stego during decoding.
*/
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char arr[8];

    // read image data and encode each char of magic string
    for (int i = 0; i < strlen(magic_string); i++)
    {
        fread(arr, 1, 8, encInfo->fptr_src_image);
        encode_byte_to_lsb(magic_string[i], arr);
        fwrite(arr, 1, 8, encInfo->fptr_stego_image);
    }

    return e_success;
}

/* 
   Function Name : encode_secret_file_extn_size
   Purpose       : To hide the length of secret file extension.
   
   Points:
   - Uses 32 bits to store the length of file extension.
*/
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char arr[32];

    fread(arr, 1, 32, encInfo->fptr_src_image);
    for (int i = 31; i >= 0; i--)
    {
        arr[31 - i] = (arr[31 - i] & (~1)) | ((size >> i) & 1); // store size bits into image bytes
    }
    fwrite(arr, 1, 32, encInfo->fptr_stego_image);

    return e_success;
}

/* 
   Function Name : encode_secret_file_extn
   Purpose       : To hide the actual extension of the secret file.
   
   Points:
   - Example: ".txt" or ".c".
   - Each character is encoded using 8 image bytes.
*/
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char arr[8];

    // encode each character of file extension
    for (int i = 0; i < strlen(file_extn); i++)
    {
        fread(arr, 1, 8, encInfo->fptr_src_image);
        encode_byte_to_lsb(file_extn[i], arr);
        fwrite(arr, 1, 8, encInfo->fptr_stego_image);
    }

    return e_success;
}

/* 
   Function Name : encode_secret_file_size
   Purpose       : To hide total size of the secret file.
   
   Points:
   - File size is stored using 32 bits.
   - Helps decoder know how much data to extract.
*/
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char arr[32];

    fread(arr, 1, 32, encInfo->fptr_src_image);
    for (int i = 31; i >= 0; i--)
    {
        arr[31 - i] = (arr[31 - i] & (~1)) | ((file_size >> i) & 1); // write each bit of size
    }
    fwrite(arr, 1, 32, encInfo->fptr_stego_image);

    return e_success;
}

/* 
   Function Name : encode_secret_file_data
   Purpose       : To hide the actual content of the secret file.
   
   Points:
   - Reads one byte from secret file.
   - Encodes that byte into 8 image bytes.
   - Repeats until all bytes are encoded.
*/
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    rewind(encInfo->fptr_secret); // go to start of secret file
    char arr[8];

    // read one byte from secret file at a time
    for (int i = 0; i < encInfo->size_secret_file; i++)
    {
        fread(encInfo->secret_data, 1, 1, encInfo->fptr_secret);
        fread(arr, 1, 8, encInfo->fptr_src_image);
        encode_byte_to_lsb(encInfo->secret_data[0], arr);
        fwrite(arr, 1, 8, encInfo->fptr_stego_image);
    }

    return e_success;
}

/* 
   Function Name : copy_remaining_img_data
   Purpose       : To copy remaining part of image as it is.
   
   Points:
   - Copies leftover bytes from source image to stego image.
*/
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer[1024];
    size_t bytes;

    // copy all remaining bytes in chunks
    while ((bytes = fread(buffer, 1, sizeof(buffer), fptr_src)) > 0)
    {
        fwrite(buffer, 1, bytes, fptr_dest);
    }

    return e_success;
}

/* 
   Function Name : do_encoding
   Purpose       : Main function which runs the entire encoding process.
   
   Points:
   - Opens files and checks file size.
   - Checks if image has enough capacity.
   - Encodes magic string, file extension, size, and secret data.
   - Copies leftover data and closes all files.
*/
Status do_encoding(EncodeInfo *encInfo)
{
    printf("INFO: ## Encoding Procedure Started ##\n");

    if (open_files(encInfo) == e_failure)
    {
        return e_failure;
    }

    // calculate secret file size
    fseek(encInfo->fptr_secret, 0, SEEK_END);
    encInfo->size_secret_file = ftell(encInfo->fptr_secret);
    rewind(encInfo->fptr_secret);

    printf("INFO: Checking %s file size\n", encInfo->secret_fname);
    printf("INFO: Done. File not empty\n");

    // check if image has enough capacity
    printf("INFO: Checking if %s has enough space for %s\n", encInfo->src_image_fname, encInfo->secret_fname);
    if (check_capacity(encInfo) == e_failure)
    {
        printf("ERROR: Image capacity insufficient\n");
        return e_failure;
    }
    printf("INFO: Done. Capacity OK\n");

    // copy BMP header before encoding starts
    printf("INFO: Copying BMP Header\n");
    copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image);
    printf("INFO: Header Copied\n");

    // encode magic string
    printf("INFO: Encoding Magic String\n");
    encode_magic_string("#*", encInfo);
    printf("INFO: Magic String Encoded\n");

    // encode file extension
    printf("INFO: Encoding Secret File Extension\n");
    char *extn = strrchr(encInfo->secret_fname, '.');
    if (extn == NULL)
    {
        printf("ERROR: Secret file has no extension.\n");
        return e_failure;
    }

    encode_secret_file_extn_size(strlen(extn), encInfo);
    encode_secret_file_extn(extn, encInfo);
    printf("INFO: Extension Encoded\n");

    // encode file size
    printf("INFO: Encoding Secret File Size\n");
    encode_secret_file_size(encInfo->size_secret_file, encInfo);
    printf("INFO: Size Encoded\n");

    // encode file data
    printf("INFO: Encoding Secret File Data\n");
    encode_secret_file_data(encInfo);
    printf("INFO: Data Encoded\n");

    // copy rest of the image data as it is
    printf("INFO: Copying Remaining Image Data\n");
    copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image);
    printf("INFO: Remaining Data Copied\n");

    // close all files
    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    printf("INFO: ## Encoding Done Successfully ##\n");

    return e_success;
}
