#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "ReadandEdit.h"
//#include "mp3Reader.h"
char *frame_ids[FRAME_COUNT] = { "TIT2","TPE1", "TALB","TYER","TCON","COMM","TPE2","APIC"};
char *labels[FRAME_COUNT]    = { "Title","Artist","Album","Year","Content","Comment","Genre","Image" };
char *options[FRAME_COUNT]   = { "-t", "-a", "-A", "-y", "-m", "-c","-g","-i" };

unsigned int read_header_size(FILE *file)
{
    unsigned char b[4];
    fread(b, 1, 4, file);
    //only 7 bits of each byte are used (top bit is always 0)
    return ((b[0] & 0x7F) << 21) | ((b[1] & 0x7F) << 14) |
           ((b[2] & 0x7F) << 7)  |  (b[3] & 0x7F);
}

unsigned int reverse_size(unsigned int n){
    return ((n & 0x000000FF) << 24) | ((n & 0x0000FF00) <<  8) | ((n & 0x00FF0000) >>  8) | ((n & 0xFF000000) >> 24);
}

Status validate_arg(int argc,char *argv[],Mp3Info *info){

    // for passing correct number of arguments while executing
    info->verbose = 0;
    info->extract = 0;
    info->edit_mode = 0;

    info->file_name = NULL;
    info->new_value = NULL;

    info->target_id[0] = '\0';

    if (argc == 2 && strcmp(argv[1], "--help") == 0)
    {
        printf("\n----------------------- Help Menu -----------------------\n\n");
        
        printf("    View MP3 tags\n");
        printf("./a.out -v <file.mp3>\n\n");
        
        printf("    For Edit Title\n");
        printf("./a.out -t <fileName.mp3> <new title>\n\n");
        
        printf("    Edit Artist\n");
        printf("./a.out -a <fileName.mp3> <new artist>\n\n");
        
        printf("    Edit Album\n");
        printf("./a.out -A <fileName.mp3> <new album>\n\n");
        
        printf("    Edit Year\n");
        printf("./a.out -y <fileName.mp3> <new year>\n\n");
        
        printf("    Edit Content\n");
        printf("./a.out -m <fileName.mp3> <new content>\n\n");
        
        printf("    Edit Comment\n");
        printf("./a.out -c <fileName.mp3> <new comment>\n\n");

        printf("    Edit Genre\n");
        printf("./a.out -g <fileName.mp3> <new content>\n\n");

        printf("    Extract Image\n");
        printf("./a.out -i <fileName.mp3>\n\n");

        printf("----------------------------------------------------------\n");

        return failure;
    }
    else if (argc == 3 && strcmp(argv[1], "-v") == 0)
    {
        info->verbose = 1;
        info->file_name = argv[2];
    }else if(argc ==3 && strcmp(argv[1], "-i") == 0)
    {
        info->extract = 1;
        info->file_name = argv[2];
    }
    else if (argc == 4)
    {
        int index = -1;
        for (int i = 0; i < FRAME_COUNT; i++)
        {
            if (strcmp(argv[1], options[i]) == 0)
            {
                index = i;
                break;
            }
        }
        if (index == -1)
        {
            fprintf(stderr, "Error: Invalid edit option\n");
            return failure;
        }
        info->edit_mode = 1;
        info->file_name = argv[2];
        info->new_value = argv[3];
        strcpy(info->target_id, frame_ids[index]);
    }
    else
    {
        fprintf(stderr,
                "\nError: INVALID ARGUMENTS\n\n"

                "Usage:\n"
                "   for view\n"
                "  ./a.out -v <file.mp3>\n"
                "   for edit\n"
                "  ./a.out -t <file.mp3> <title>\n"
                "  ./a.out -a <file.mp3> <artist>\n"
                "  ./a.out -A <file.mp3> <album>\n"
                "  ./a.out -y <file.mp3> <year>\n"
                "  ./a.out -m <file.mp3> <content>\n"
                "  ./a.out -c <file.mp3> <comment>\n"
                "  ./a.out --help\n\n");
        return failure;
    }

    // checking type of the file
    char *ext = strrchr(info->file_name,'.');
    if(ext == NULL || strcmp(ext,".mp3") != 0){
        fprintf(stderr,"\n Error: %s file is not .mp3 file\n",info->file_name);
        return failure;
    }

    //info -> file_name = argv[1];

    return success;
}

Status validate_file(Mp3Info *info){

    info->file = fopen(info->file_name,"rb");

    if(info->file == NULL){
        perror("fopen");
        fprintf(stderr,"\nError: %s Unable to open the file, check the file is present or not\n",info->file_name);
        return failure;
    }

    // file should not be empty
    fseek(info->file,0,SEEK_END);
    if(ftell(info->file) <= 0)
    {
        fprintf(stderr,"\nError: %s is empty file\n",info->file_name);
        return failure;
    }

    rewind(info->file);
    
    // checking ID3 tag 
    char buffer[3];
    //printf("%ld\n",fread(buffer,1,3,info->file));
    //printf("%s\n",buffer); //gives output ID3;
    if(fread(buffer,1,3,info->file) !=3 || memcmp(buffer,"ID3",3) != 0)
    {
        fprintf(stderr,"Error: no ID3 tag found or file is not starting with ID3\n");
        return failure;
    }

    //printf("%ld\n",ftell(info->file)); giving 3 // this tell the where the file pointer is pointing 
    //fread(buffer,1,2,info->file);
    //printf("%x\n",buffer[0]);
    if(fread(buffer,1,2,info->file)!=2 || buffer[0] != 0x03 || buffer[1] != 0x00){
        fprintf(stderr,"Error: unsupported ID3 version (only ID3v2.3 is supported)\n");
        return failure;
    }
    //fclose(info->file);
    return success;
}

Status read_tag(Mp3Info *info){
   // info->file = fopen(info->file_name,"rb");

    
    // reading the size of header 
    fseek(info->file,1,SEEK_CUR);
    unsigned int header_size = read_header_size(info->file);
    //printf("%d\n",header_size); //264601
    if (header_size == 0)
    {
        fprintf(stderr, "Error: Invalid ID3 header size\n");
        return failure;
    }
    long header_end = ftell(info->file) + header_size;
    int found=0;

    for (int i = 0; i < FRAME_COUNT; i++)
    {
        info->tag[i].content = NULL;
        info->tag[i].data = NULL;

        strcpy(info->tag[i].frame_id, frame_ids[i]);

        info->tag[i].label = labels[i];
    }

    while(found<FRAME_COUNT && ftell(info->file) < header_end)    
    {
        unsigned int size= 0;
        char frame_id[5];
        unsigned char *data;
        //printf("%ld\n",ftell(info->file));
        fread(frame_id,1 ,4 ,info->file);
        frame_id[4] = '\0';
        //printf("%s\n",tag->frame_id);
        if(frame_id[0] == '\0')
            break;
       
        // Reading the size of tag 
        fread(&size,sizeof(size),1,info->file);
        size = reverse_size(size);
        //printf("%x\n",size);
        
        //skipping 2 bytes 
        fseek(info->file,2,SEEK_CUR);
        //unsigned char ch;
        //printf("%ld\n",ftell(info->file));
        //fread(&ch, 1, 1, info->file);
        //printf("%c ", ch);
        
        int match =-1;
        for(int j=0;j<FRAME_COUNT;j++){
            //checking the frameids from one of us
            if(strcmp(frame_id,frame_ids[j]) == 0 ){
                match = j;
                break;         
            }
        }
        
        if(match ==-1){                        
            //if above frameid didnot match then skip the content;
            fseek(info->file,size,SEEK_CUR);  
            continue;
        }


        //reading size bytes of tag content
        data = malloc(size+1);
        if (data == NULL){
            fprintf(stderr, "Error: Memory allocation failed\n");
            return failure;
        }
        if (fread(data, 1, size, info->file) != size)
        {
            free(data);
            fprintf(stderr, "Error: Unable to read frame %s\n", frame_id);
            return failure;
        }
        data[size] = '\0';
        //copying id and content into the structure
        TagInfo *tag = &info->tag[match];
        tag->data = data;

        strcpy(tag->frame_id,frame_id);
        tag->label = (char *)labels[match];

        //printf("%s\n",data+1);
        // if(strcmp(tag->frame_id,"COMM")==0){
        //     tag->content = data + 5;
        // }else{
        //     tag->content = data+1;
        // }
        if (strcmp(frame_id, "COMM") != 0)
        {
            if (size > 1)
                tag->content = (char *)(data + 1);
            else
                tag->content = (char *)"";
        }
        else
        {
            if (size > 4)
            {
                unsigned char *ptr = data + 4;
                while ((ptr < data + size) && *ptr != '\0')
                    ptr++;

                if (ptr < data + size)
                    ptr++;

                tag->content = (char *)ptr;
            }
            else
            {
                tag->content = (char *)"";
            }
        }
        found++;
    }
    
    fclose(info->file);
    return success;

}

void display(Mp3Info *info){
    printf("-------------------------------------------------------------\n");
    printf("  MP3 Tag Reader (ID3v2.3) : %s\n", info->file_name);
    printf("-------------------------------------------------------------\n");
    for(int i=0;i<FRAME_COUNT;i++){
        printf("  %-8s : %s\n",info->tag[i].label,info->tag[i].content);
    }
    printf("-------------------------------------------------------------\n");
}

Status edit_tag(Mp3Info *info, char *target_id, char *new_content)
{
    FILE *sample;
    FILE *temp;

    unsigned char header[10];

    sample = fopen(info->file_name, "rb");

    if (sample == NULL)
    {
        perror("fopen");
        return failure;
    }

    temp = fopen("temp.mp3", "wb");

    if (temp == NULL)
    {
        perror("fopen");
        fclose(sample);
        return failure;
    }

   
    //Copy first 10 bytes from sample.mp3 to temp.mp3


    if (fread(header, 1, 10, sample) != 10)
    {
        printf("Error: Unable to read MP3 header\n");

        fclose(sample);
        fclose(temp);
        remove("temp.mp3");

        return failure;
    }

    fwrite(header, 1, 10, temp); //copying to temp.mp3

    unsigned int old_tag_size =                           // 7f because msb of each byte is zero 
        ((header[6] & 0x7F) << 21) |
        ((header[7] & 0x7F) << 14) |
        ((header[8] & 0x7F) << 7)  |
        (header[9] & 0x7F);
    long tag_end = ftell(sample) + old_tag_size;        //ftell=10 + tag size gives whole size

    int found = 0;

  
    //Read each frame until selected frame

    while (ftell(sample) < tag_end)
    {
        char frame_id[5]; 
        unsigned char size_bytes[4];
        unsigned char flag[2];
        unsigned int size;

        //     Copy 4 bytes tag name
        if (fread(frame_id, 1, 4, sample) != 4)
            break;
        frame_id[4] = '\0';

        if (frame_id[0] == '\0')  //if frame id reached padding
            break;

        //writing to the temp file
        fwrite(frame_id, 1, 4, temp);

        // reading size
        if (fread(size_bytes, 1, 4, sample) != 4)
            break;

        size = ((unsigned int)size_bytes[0] << 24) |
            ((unsigned int)size_bytes[1] << 16) |
            ((unsigned int)size_bytes[2] << 8)  |
            ((unsigned int)size_bytes[3]);

        /*
        Check if this is the selected frame
        True when selected frame and present frameid are not equal
        if not equal copy to the temp.mp3
        */
        if (strcmp(frame_id, target_id) != 0)      
        {
            /*
              so it is Not selected frame.
               Copy original size bytes to temp.mp3.
            */
            fwrite(size_bytes, 1, 4, temp);

            if (fread(flag, 1, 2, sample) != 2)
                break;
            fwrite(flag, 1, 2, temp);

            /*
            read and Copy size bytes of tag content to the temp.mp3
            */  

            unsigned char *buffer = malloc(size);
            if (buffer == NULL && size != 0)
            {
                printf("Memory allocation failed\n");
                fclose(sample);
                fclose(temp);
                remove("temp.mp3");
                return failure;
            }
            if (size > 0)
            {
                if (fread(buffer, 1, size, sample) != size)
                {
                    free(buffer);
                    fclose(sample);
                    fclose(temp);
                    remove("temp.mp3");
                    return failure;
                }
                fwrite(buffer, 1, size, temp);
            }
            free(buffer);
        }
        /* 
         selected fram which user wanted to edit particular frame
        */
        else
        {
            found = 1;
            // 4 bytes tag already copied above

            /*
               Storing NEW size into temp.mp3
               For normal text frame: 1 byte encoding + new string
            */
            unsigned int new_size;
            if (strcmp(target_id, "COMM") == 0)
            {
                /*
                   COMM:
                   Encoding = 1
                   Language = 3
                   Description = 1
                   Comment = new content
                   Total = 5 + new_content length
                */
                new_size = strlen(new_content) + 5;
            }
            else
            {
                /*
                   Encoding = 1
                   Text = new content
                */
                new_size = strlen(new_content) + 1;
            }

            unsigned char new_size_bytes[4];
            new_size_bytes[0] = (new_size >> 24) & 0xFF;
            new_size_bytes[1] = (new_size >> 16) & 0xFF;
            new_size_bytes[2] = (new_size >> 8) & 0xFF;
            new_size_bytes[3] = new_size & 0xFF;

            fwrite(new_size_bytes, 1, 4, temp);
            /* 
               reading Copying 2 bytes flag to temp.mp3 
            */
            if (fread(flag, 1, 2, sample) != 2)
            {
                fclose(sample);
                fclose(temp);
                remove("temp.mp3");
                return failure;
            }
            fwrite(flag, 1, 2, temp);
            /* 
               Writing new content to selected frame
            */
            if (strcmp(target_id, "COMM") == 0)
            {
                /*
                   COMM structure
                    new_size_bytes was copied to the frame in above code and 2 bytes flag
                   1 byte encoding
                   3 bytes language
                   1 byte empty description
                   comment
                */
                unsigned char encoding = 0;       
                fwrite(&encoding, 1, 1, temp);  // 1 byte
                fwrite("eng", 1, 3, temp);    // 3 byes
                unsigned char description_end = '\0';
                fwrite(&description_end, 1, 1, temp);  // 1 byte
                fwrite(new_content, 1, strlen(new_content), temp); // copied our new_content into the temp.mp3
            }
            else
            {
                /*
                   Encoding byte
                */
                unsigned char encoding = 0;

                fwrite(&encoding, 1, 1, temp); // unlike for COMM other IDs have only 1 byte 

                fwrite(new_content, 1, strlen(new_content), temp);
            }
            /* 
               Skip OLD tag content in sample.mp3
            */
            if (fseek(sample, size, SEEK_CUR) != 0)
            {
                fclose(sample);
                fclose(temp);
                remove("temp.mp3");
                return failure;
            }
            /*
               We found the requested tag.

               Now copy the remaining frames/data.
            */

            break;
        }
    }
    /* 
       Check requested frame was found
    */
    if (!found)
    {
        printf("Error: Tag %s not found\n", target_id);

        fclose(sample);
        fclose(temp);

        remove("temp.mp3");

        return failure;
    }
    /* 
       Copy remaining data from sample.mp3 to temp.mp3
    */

    unsigned char buffer[4096];
    size_t bytes;
    while ((bytes = fread(buffer,1,sizeof(buffer),sample)) > 0)
    {
        fwrite(buffer, 1, bytes, temp);
    }
    /*
       Close files
    */
    fclose(sample);
    fclose(temp);
    /* 
       remove + rename
    */
    if (remove(info->file_name) != 0)
    {
        perror("remove");
        remove("temp.mp3");
        return failure;
    }
    if (rename("temp.mp3", info->file_name) != 0)
    {
        perror("rename");
        return failure;
    }
    return success;
}

Status extract_image(Mp3Info *info, char *target_id){
    unsigned char size[4];
    FILE *sample = fopen(info->file_name,"rb");
    FILE *image = fopen("album_cover.jpg", "wb");

    fseek(sample,6,SEEK_CUR);
    fread(size,1,4,sample);
    
    unsigned int h_size = ((size[0] & 0x7F) << 21) | 
                            ((size[1] & 0x7F) << 14) |
                            ((size[2] & 0x7F) << 7) |
                            (size[3] & 0x7F);
    
    long int h_end = ftell(sample) + h_size;

    
    unsigned int frame_size;
    while(ftell(sample) < h_size){
            
        unsigned char size[4];
        unsigned char frame_id[5];
        
        fread(frame_id,1,4,sample);
        frame_id[4]= '\0';

        if(frame_id[0] == '\0') 
            break;
        
        fread(size,1,4,sample);

        frame_size = ((unsigned int)size[0] << 24) |
            ((unsigned int)size[1] << 16) |
            ((unsigned int)size[2] << 8)  |
            ((unsigned int)size[3]);

        fseek(sample,2,SEEK_CUR);
        if(strcmp(frame_id,"APIC") == 0){
            break;
        }
        fseek(sample,frame_size,SEEK_CUR);
        
    }

    int f1=ftell(sample);
    fseek(sample,1,SEEK_CUR);
    while(ftell(sample)<h_end){
        unsigned char flag;
        fread(&flag,1,1,sample);
        if(flag=='\0')
            break;
    }
    fseek(sample,1,SEEK_CUR);
    while(ftell(sample)<h_end){
        unsigned char flag;
        fread(&flag,1,1,sample);
        if(flag=='\0')
            break;
    }
    int f2=ftell(sample);
    unsigned int Size_Jpg = frame_size - (f2-f1);
    unsigned char *jpg=malloc(Size_Jpg);
    fread(jpg,1,Size_Jpg,sample);
    
    fwrite(jpg,1,Size_Jpg,image);

    free(jpg);
    fclose(sample);
    fclose(image);

}