#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
int main(int argc, char **argv) {
    if (argc != 2) return 2;
    struct stat expected, found;
    if (stat(argv[1], &expected)) return 3;
    const char *symbols[] = {"SDL_GL_GetProcAddress","SDL_GL_SwapWindow","SDL_GL_SetSwapInterval",NULL};
    for (int i=0; symbols[i]; i++) {
        Dl_info info;
        void *p = dlsym(RTLD_DEFAULT,symbols[i]);
        if (!p || !dladdr(p,&info) || stat(info.dli_fname,&found) ||
            expected.st_ino != found.st_ino || expected.st_dev != found.st_dev) return 4;
        printf("%s -> %s\n",symbols[i],info.dli_fname);
    }
    return 0;
}
