#include <stdio.h>
#include <string.h>

#include "ReadandEdit.h"

int main(int argc,char *argv[]){

    Mp3Info info;                          
    
    Status arg_status = validate_arg(argc, argv, &info);

    if (argc == 2 && strcmp(argv[1], "--help") == 0)
        return 0;                              

    if (arg_status == failure)
        return 1;

    if (validate_file(&info) == failure)
        return 1;

    if (read_tag(&info) == failure)
        return 1;
    
    if (info.edit_mode)
    {
    if (edit_tag(&info, info.target_id, info.new_value) == failure)
        return 1;
    printf("Updated successfully.\n");
    return 0;
    }

    if(info.verbose)
        display(&info);
    
    if(info.extract){
        if(extract_image(&info,info.target_id) == failure)
            return 1;
    printf("Image Extracted Successfully.\n");
    return 0;
    }
        
    
    // info->file = fopen(info->file_name, "rb");
    // unsigned char ch;
    // int i=1;
    // while (fread(&ch, 1, 1, info->file))
    // {
    //     if(i==300)
    //         break;
    // printf("%c ", ch);
    //     i++;
    // }





}