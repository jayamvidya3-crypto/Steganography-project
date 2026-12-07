#include <stdio.h>
#include "decode.h"
#include "types.h"
#include<string.h>
#include "common.h"
#define MAX_FILE_SUFFIX 5 
Status read_and_validate_decode_args(char *argv[],
                                     DecodeInfo *decInfo)
{
    if (strstr(argv[2], ".bmp") != NULL)
    {
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        printf("ERROR: Invalid BMP Image\n");
        return e_failure;
    }

    if (argv[3] != NULL)
    {
        strcpy(decInfo->output_fname, argv[3]);
    }
    else
    {
        strcpy(decInfo->output_fname, "decoded.txt");
    }

    return e_success;
}
Status open_decode_files(DecodeInfo *decInfo)
{
    /* Open stego image in binary read mode */
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        printf("ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }
    
    /* Open decoded output file */
    decInfo->fptr_output = fopen(decInfo->output_fname, "w");

    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        printf("ERROR: Unable to create file %s\n", decInfo->output_fname);
        return e_failure;
    }

    return e_success;
}
/* Decode magic string */
Status decode_magic_string(DecodeInfo *decInfo)
{
    char magic_str[3];

    /* Skip BMP header */
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    /* Decode 2 characters of the magic string */
    if (decode_data_from_image(magic_str, 2,
                               decInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Failed to decode magic string\n");
        return e_failure;
    }

    magic_str[2] = '\0';

    printf("Decoded Magic String : %s\n", magic_str);

    /* Verify magic string */
    if (strcmp(magic_str, MAGIC_STRING) == 0)
    {
        printf("INFO: Magic string matched\n");
        return e_success;
    }
    else
    {
        printf("ERROR: Magic string mismatch\n");
        return e_failure;
    }
}
Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    *data = 0;

    for (int i = 0; i < 8; i++)
    {
        *data = (*data << 1) | (image_buffer[i] & 0x01);
    }

    return e_success;
}
Status decode_data_from_image(char *data, int size,
                              FILE *fptr_stego_image)
{
    char image_buffer[8];

    for (int i = 0; i < size; i++)
    {
        if (fread(image_buffer, 1, 8, fptr_stego_image) != 8)
        {
            return e_failure;
        }

        if (decode_byte_from_lsb(&data[i], image_buffer) == e_failure)
        {
            return e_failure;
        }
    }

    return e_success;
}
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char ch;

    /* Decode one character at a time */
    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        if (decode_data_from_image(&ch,
                                   1,
                                   decInfo->fptr_stego_image) == e_failure)
        {
            printf("ERROR: Failed to decode secret file data\n");
            return e_failure;
        }

        /* Write decoded character into output file */
        fwrite(&ch, 1, 1, decInfo->fptr_output);
    }

    printf("INFO: Secret file data decoded successfully\n");

    return e_success;
}
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    if (decode_data_from_image((char *)&decInfo->size_secret_file,
                               sizeof(long),
                               decInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Failed to decode secret file size\n");
        return e_failure;
    }

    printf("INFO: Secret file size decoded successfully\n");
    printf("Secret File Size : %ld\n", decInfo->size_secret_file);

    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    /* Decode only 4 bytes (.txt) */
    if (decode_data_from_image(decInfo->extn_secret_file,
                               4,
                               decInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Failed to decode secret file extension\n");
        return e_failure;
    }

    decInfo->extn_secret_file[4] = '\0';

    printf("INFO: Secret file extension decoded successfully\n");
    printf("Extension : %s\n", decInfo->extn_secret_file);

    return e_success;
}
Status do_decoding(DecodeInfo *decInfo)
{
    /* Decode Magic String */
    if (decode_magic_string(decInfo) == e_failure)
    {
        printf("ERROR: Magic string verification failed\n");
        return e_failure;
    }

    /* Decode Secret File Extension */
    if (decode_secret_file_extn(decInfo) == e_failure)
    {
        printf("ERROR: Secret file extension decoding failed\n");
        return e_failure;
    }

    /* Decode Secret File Size */
    if (decode_secret_file_size(decInfo) == e_failure)
    {
        printf("ERROR: Secret file size decoding failed\n");
        return e_failure;
    }

    /* Decode Secret File Data */
    if (decode_secret_file_data(decInfo) == e_failure)
    {
        printf("ERROR: Secret file data decoding failed\n");
        return e_failure;
    }

    printf("INFO: Decoding completed successfully\n");

    return e_success;
}
