#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include "common.h"

int main(int argc, char *argv[])
{
    EncodeInfo encInfo;

    /* Check command line arguments */
    if (argc < 3)
    {
        printf("Usage:\n");
        printf("./a.out -e <source.bmp> <secret.txt> [output.bmp]\n");
        printf("./a.out -d <stego.bmp> [decoded.txt]\n");
        return e_failure;
    }

    /* Check operation type */
    OperationType op = check_operation_type(argv);

    if (op == e_encode)
    {
        printf("INFO: Encode operation selected\n");

        if (read_and_validate_encode_args(argv, &encInfo) == e_failure)
        {
            printf("ERROR: Read and Validate Failed\n");
            return e_failure;
        }

        printf("INFO: Read and Validate Success\n");
        printf("Source Image : %s\n", encInfo.src_image_fname);
        printf("Secret File  : %s\n", encInfo.secret_fname);
        printf("Stego Image  : %s\n", encInfo.stego_image_fname);

        if (open_files(&encInfo) == e_failure)
        {
            printf("ERROR: Failed to open files\n");
            return e_failure;
        }

        printf("INFO: Files opened successfully\n");

        if (check_capacity(&encInfo) == e_failure)
        {
            printf("ERROR: Image does not have enough capacity\n");
            return e_failure;
        }

        printf("INFO: Image has enough capacity\n");

        if (do_encoding(&encInfo) == e_success)
        {
            printf("INFO: Encoding completed successfully\n");
        }
        else
        {
            printf("ERROR: Encoding failed\n");
            return e_failure;
        }

        fclose(encInfo.fptr_src_image);
        fclose(encInfo.fptr_secret);
        fclose(encInfo.fptr_stego_image);
    }
    else if (op == e_decode)
    {
        DecodeInfo decInfo;

        printf("INFO: Decode operation selected\n");

        if (read_and_validate_decode_args(argv, &decInfo) == e_failure)
        {
            printf("ERROR: Read and Validate Failed\n");
            return e_failure;
        }

        printf("INFO: Read and Validate Success\n");
        printf("Stego Image : %s\n", decInfo.stego_image_fname);
        printf("Output File : %s\n", decInfo.output_fname);

        if (open_decode_files(&decInfo) == e_failure)
        {
            printf("ERROR: Failed to open files\n");
            return e_failure;
        }

        printf("INFO: Files opened successfully\n");

        if (do_decoding(&decInfo) == e_failure)
        {
            printf("ERROR: Decoding failed\n");
            return e_failure;
        }

        printf("INFO: Decoding completed successfully\n");

        fclose(decInfo.fptr_stego_image);
        fclose(decInfo.fptr_output);
    }
    else
    {
        printf("ERROR: Unsupported operation\n");
        return e_failure;
    }

    return e_success;
}
