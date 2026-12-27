#ifndef DIRENT32_H
#define DIRENT32_H
#include <sys/types.h>
struct dirent {
    ino_t d_ino;
    unsigned char d_type;
    char d_name[260 * 3];
};
#define DT_UNKNOWN 0
#define DT_DIR 4
#define DT_REG 8
typedef struct DIR32 DIR;
DIR* opendir(const char* path);
struct dirent* readdir(DIR* d);
int closedir(DIR* d);
void rewinddir(DIR* d);
#endif
