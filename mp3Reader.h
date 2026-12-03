
#define FRAME_COUNT 8

typedef enum{
    success = 0,
    failure = -1
} Status;

typedef struct{

    char frame_id[5]; // 5 is ID length + 1 ex: TIT2
    char *label;    // ex: artist name
    char *content;  // Ex: sunny sunny
    unsigned char *data;
}TagInfo;

typedef struct{

    int   extract;
    int   edit_mode;
    char  target_id[5];
    char *new_value;
    char *file_name;
    FILE *file;
    TagInfo tag[FRAME_COUNT]; // 6 is the tag count
    int verbose;
}Mp3Info;

