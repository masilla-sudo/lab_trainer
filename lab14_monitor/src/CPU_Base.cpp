#include <sys/utsname.h>
#include <stdio.h>

int main() {
    struct utsname buffer;
    if (uname(&buffer) == 0) {
        printf("Архитектура: %s\n", buffer.machine);
    }
    return 0;
}