#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include "common.h"

/* 
  
   
   This file controls both Encoding and Decoding processes.

   Steps followed:
   1. Checks if enough command line arguments are given.
   2. Decides if user wants to encode or decode.
   3. Calls respective functions for encoding or decoding.
   4. Displays result messages after completion.
*/

int main(int argc, char *argv[])
{
    // check if user has given required arguments
    if (argc < 2)
    {
        printf("ERROR: Insufficient arguments!\n");
        printf("Usage for Encoding: ./encode -e <input.bmp> <secret.txt> <output.bmp>\n");
        printf("Usage for Decoding: ./encode -d <stego.bmp> <output.txt>\n");
        return 1;
    }

    /* 
       Operation Type Check
       Purpose : To find whether user wants to Encode or Decode.

       Points:
       - If -e is entered, encoding process is started.
       - If -d is entered, decoding process is started.
       - Any other argument will show an error message.
    */

    // check if operation is encoding
    if (strcmp(argv[1], "-e") == 0)
    {
        EncodeInfo encInfo; // structure to hold encoding information

        printf("INFO: Starting Encoding Process...\n");

        // step 1: validate input and output files
        if (read_and_validate_encode_args(argv, &encInfo) == e_failure)
        {
            printf("ERROR: read_and_validate_encode_args failed\n");
            return 1;
        }

        // step 2: perform encoding process
        if (do_encoding(&encInfo) == e_failure)
        {
            printf("ERROR: Encoding failed!\n");
            return 1;
        }

        printf("INFO: Encoding done successfully!\n");
    }

    // check if operation is decoding
    else if (strcmp(argv[1], "-d") == 0)
    {
        DecodeInfo decInfo; // structure to hold decoding information

        printf("INFO: Starting Decoding Process...\n");

        // step 1: validate decoding arguments
        if (read_and_validate_decode_args(argv, &decInfo) == e_failure)
        {
            printf("ERROR: read_and_validate_decode_args failed\n");
            return 1;
        }

        // step 2: perform decoding process
        if (do_decoding(&decInfo) == e_failure)
        {
            printf("ERROR: Decoding failed!\n");
            return 1;
        }

        printf("INFO: Decoding done successfully!\n");
    }

    // invalid input (not -e or -d)
    else
    {
        printf("ERROR: Invalid operation type!\n");
        printf("Use -e for encoding or -d for decoding.\n");
        return 1;
    }

    return 0; // program ends successfully
}
