
#include <stdio.h>
#include <string.h>

// find length of one UTF-8 character
static size_t utf8_width(unsigned char c) {
    if (c < 128) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

// split Chinese using longest dictionary matches
void segment_chinese(const char *text) {

    const char *dictionary[] = {
        "我", "喜欢", "编程",
        "学习", "你好", "世界"
    };

    size_t dict_count =
        sizeof(dictionary) / sizeof(dictionary[0]);

    const char *p = text;

    while (*p != '\0') {

        size_t longest = 0;

        // find longest matching word
        for (size_t i = 0; i < dict_count; i++) {

            size_t length = strlen(dictionary[i]);

            if (length > longest &&
                strncmp(p, dictionary[i], length) == 0) {
                longest = length;
            }
        }

        // one character if no word matches
        if (longest == 0) {
            longest = utf8_width((unsigned char)*p);

            if (longest > strlen(p)) {
                longest = 1;
            }
        }

        printf("[%.*s] ", (int)longest, p);

        p += longest;
    }

    printf("\n");
}

int main(void) {

    segment_chinese("我喜欢编程");
    segment_chinese("你好世界");
    segment_chinese("我喜欢学习");

    return 0;
}
