#include "mp3Reader.h"

Status validate_arg(int argc ,char *argv[],Mp3Info *info);

Status validate_file(Mp3Info *info);

Status read_tag(Mp3Info *info);

void display(Mp3Info *info);

Status edit_tag(Mp3Info *info, char *target_id, char *new_content);

Status extract_image(Mp3Info *info, char *target_id);