#include <stdio.h>
#include "encode.h"
#include "types.h"
#include<string.h>
#include "common.h"
#define MAX_FILE_SUFFIX 5

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}
/* Check operation type */
OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}

/* Read and validate encode arguments */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    /* Validate source image */
    if (strstr(argv[2], ".bmp") != NULL)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        printf("ERROR: Source image should be a BMP file\n");
        return e_failure;
    }

    /* Secret file */
    encInfo->secret_fname = argv[3];

    /* Store extension */
    char *extn = strrchr(encInfo->secret_fname, '.');

    if (extn == NULL)
    {
        printf("ERROR: Secret file has no extension\n");
        return e_failure;
    }

    strcpy(encInfo->extn_secret_file, extn);

    /* Output image */
    if (argv[4] != NULL)
    {
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    /* Get image capacity */
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    /* Get secret file size */
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    /* Check image capacity */
    if (encInfo->image_capacity >=
        (54 +
         (strlen(MAGIC_STRING) * 8) +
         (strlen(encInfo->extn_secret_file) * 8) +
         (sizeof(long) * 8) +
         (encInfo->size_secret_file * 8)))
    {
        return e_success;
    }
    else
    {
        printf("ERROR: Insufficient image capacity\n");
        return e_failure;
    }
}
uint get_file_size(FILE *fptr)
{
    
    fseek(fptr, 0, SEEK_END);
    uint size = ftell(fptr);
     rewind(fptr);
     return size;
}
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char header[54];
    rewind(fptr_src_image);
    fread(header, 1, 54, fptr_src_image);

    fwrite(header, 1, 54, fptr_dest_image);

    printf("INFO: BMP header copied successfully\n");

    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    if (encode_data_to_image(magic_string,
                             strlen(magic_string),
                             encInfo->fptr_src_image,
                             encInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Failed to encode magic string\n");
        return e_failure;
    }

    printf("INFO: Magic string encoded successfully\n");
    return e_success;
}
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    int i;

    for (i = 0; i < 8; i++)
    {
        image_buffer[i] &= 0xFE;
        image_buffer[i] |= ((data >> (7 - i)) & 0x01);
    }

    return e_success;
}
/* Encode secret file extenstion */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    if (encode_data_to_image((char *)file_extn,
                             strlen(file_extn),
                             encInfo->fptr_src_image,
                             encInfo->fptr_stego_image) == e_success)
    {
        printf("INFO: Secret file extension encoded successfully\n");
        return e_success;
    }
    else
    {
        printf("ERROR: Failed to encode secret file extension\n");
        return e_failure;
    }
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    if (encode_data_to_image((char *)&file_size,
                             sizeof(long),
                             encInfo->fptr_src_image,
                             encInfo->fptr_stego_image) == e_success)
    {
        printf("INFO: Secret file size encoded successfully\n");
        return e_success;
    }
    else
    {
        printf("ERROR: Failed to encode secret file size\n");
        return e_failure;
    }
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;

    /* Move to beginning of secret file */
    rewind(encInfo->fptr_secret);

    /* Read one character at a time and encode it */
    while (fread(&ch, 1, 1, encInfo->fptr_secret) == 1)
    {
        if (encode_data_to_image(&ch,
                                 1,
                                 encInfo->fptr_src_image,
                                 encInfo->fptr_stego_image) == e_failure)
        {
            printf("ERROR: Failed to encode secret file data\n");
            return e_failure;
        }
    }

    printf("INFO: Secret file data encoded successfully\n");
    return e_success;
}
Status encode_data_to_image(const char *data, int size,
                            FILE *fptr_src_image,
                            FILE *fptr_stego_image)
{
    char image_buffer[8];
    for (int i = 0; i < size; i++)
    {   
        if (fread(image_buffer, 1, 8, fptr_src_image) != 8)
        {
            return e_failure;
        }
        encode_byte_to_lsb(data[i], image_buffer);        
        if (fwrite(image_buffer, 1, 8, fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }
    return e_success;
}
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while (fread(&ch, 1, 1, fptr_src) == 1)
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    
    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }
 
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
    {
        return e_failure;
    }

     
    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_failure)
    {
        return e_failure;
    }

    
    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_failure)
    {
        return e_failure;
    }

    
    if (encode_secret_file_data(encInfo) == e_failure)
    {
        return e_failure;
    }

    
    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    return e_success;
}
