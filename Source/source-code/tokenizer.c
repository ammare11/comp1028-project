#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "tokenizer.h"

//Common Chinese punctuation 
static size_t separator_width(const char *text) {

    unsigned char c = (unsigned char)text[0];

    if (c < 128) {
        return isalnum(c) ? 0 : 1;
    }

    static const char *separators[] = {
        "，", "。", "、", "！", "？",
        "；", "：", "（", "）",
        "「", "」", "『", "』",
        "《", "》", "【", "】",
        "“", "”", "‘", "’",
        "—", "…", "　"
    };

    for (size_t i = 0;
         i < sizeof(separators) / sizeof(separators[0]);
         i++) {

        size_t width = strlen(separators[i]);

        if (strncmp(text, separators[i], width) == 0) {
            return width;
        }
    }

    return 0;
}

//support uppercase Pinyin vowels to lowercase
static size_t lowercase_pinyin_at(char *text) {

    static const struct {
        const char *upper;
        const char *lower;
    } pairs[] = {
        {"Ā", "ā"}, {"Á", "á"}, {"Ǎ", "ǎ"}, {"À", "à"},
        {"Ē", "ē"}, {"É", "é"}, {"Ě", "ě"}, {"È", "è"},
        {"Ī", "ī"}, {"Í", "í"}, {"Ǐ", "ǐ"}, {"Ì", "ì"},
        {"Ō", "ō"}, {"Ó", "ó"}, {"Ǒ", "ǒ"}, {"Ò", "ò"},
        {"Ū", "ū"}, {"Ú", "ú"}, {"Ǔ", "ǔ"}, {"Ù", "ù"},
        {"Ǖ", "ǖ"}, {"Ǘ", "ǘ"}, {"Ǚ", "ǚ"}, {"Ǜ", "ǜ"},
        {"Ü", "ü"}
    };

    for (size_t i = 0;
         i < sizeof(pairs) / sizeof(pairs[0]);
         i++) {

        size_t width = strlen(pairs[i].upper);

        if (strncmp(text, pairs[i].upper, width) == 0) {
            memcpy(text, pairs[i].lower, width);
            return width;
        }
    }

    return 0;
}

//normalize text
void normalize_text(char *text) {

    if (text == NULL) {
        return;
    }

    size_t i = 0;

    while (text[i] != '\0') {

        size_t width = separator_width(text + i);

        if (width != 0) {

            for (size_t j = 0; j < width; j++) {
                text[i + j] = ' ';
            }

            i += width;

        } else {

            unsigned char c = (unsigned char)text[i];

            if (c < 128) {
                text[i] = (char)tolower(c);
                i++;

            } else {

                size_t converted = lowercase_pinyin_at(text + i);

                if (converted != 0) {
                    i += converted;
                } else {
                    i++;
                }
            }
        }
    }
}

//Normalize and split text into tokens.
size_t tokenize(char *text, char *tokens[], size_t max_tokens) {

    if (text == NULL || tokens == NULL || max_tokens == 0) {
        return 0;
    }

    normalize_text(text);

    size_t count = 0;
    char *p = text;

    while (*p != '\0') {

        // Skip spaces before the next word
        while (*p == ' ') {
            p++;
        }

        if (*p == '\0' || count >= max_tokens) {
            break;
        }

        // Store the start of the word
        tokens[count] = p;
        count++;

        // Move to the end of the word
        while (*p != '\0' && *p != ' ') {
            p++;
        }

        // Terminate the current token
        if (*p == ' ') {
            *p = '\0';
            p++;
        }
    }

    return count;
}

//Count total tokens 
size_t count_tokens(const char *text) {

    if (text == NULL) {
        return 0;
    }

    size_t count = 0;
    int inside_word = 0;
    const char *p = text;

    while (*p != '\0') {

        size_t width = separator_width(p);

        if (width != 0) {

            inside_word = 0;
            p += width;

        } else {

            if (!inside_word) {
                count++;
                inside_word = 1;
            }

            p++;
        }
    }

    return count;
}

//Find how many bytes are used by one UTF-8 character
static size_t utf8_width(const char *p) {

    unsigned char c = (unsigned char)*p;
    size_t width = 1;

    if (c < 128) return 1;
    if ((c & 0xE0) == 0xC0) width = 2;
    else if ((c & 0xF0) == 0xE0) width = 3;
    else if ((c & 0xF8) == 0xF0) width = 4;

    for (size_t i = 1; i < width; i++) {
        if (p[i] == '\0' ||
            (((unsigned char)p[i] & 0xC0) != 0x80)) {
            return 1;
        }
    }

    return width;
}

//Check whether the character is a basic Chinese character
static int is_chinese_character(const char *p) {

    if (utf8_width(p) != 3) return 0;

    unsigned char a = (unsigned char)p[0];
    unsigned char b = (unsigned char)p[1];
    unsigned char c = (unsigned char)p[2];

    unsigned int codepoint =
        ((unsigned int)(a & 0x0F) << 12) |
        ((unsigned int)(b & 0x3F) << 6) |
        (unsigned int)(c & 0x3F);

    return codepoint >= 0x4E00 && codepoint <= 0x9FFF;
}

//Find the longest Chinese word matching the dictionary
static size_t chinese_match_width(const char *p) {

    static const char *dictionary[] = {
        "我", "你", "我们", "喜欢", "编程",
        "学习", "你好", "世界", "中文",
        "中国", "搜索", "引擎", "数据",
        "测试", "算法", "语言", "处理"
    };

    size_t longest = 0;

    for (size_t i = 0;
         i < sizeof(dictionary) / sizeof(dictionary[0]);
         i++) {

        size_t length = strlen(dictionary[i]);

        if (length > longest &&
            strncmp(p, dictionary[i], length) == 0) {
            longest = length;
        }
    }

    if (longest == 0) return utf8_width(p);
    return longest;
}

//Free the memory used by multilingual tokens
void free_tokens(char **tokens, size_t count) {

    if (tokens == NULL) return;

    for (size_t i = 0; i < count; i++) {
        free(tokens[i]);
    }

    free(tokens);
}

//Add a word to the token array
static int append_token(
    char ***tokens,
    size_t *count,
    size_t *capacity,
    const char *start,
    size_t length
) {

    if (*count == *capacity) {
        size_t next = (*capacity == 0) ? 16 : *capacity * 2;

        if (*capacity > SIZE_MAX / 2 ||
            next > SIZE_MAX / sizeof(**tokens)) {
            return 0;
        }

        char **grown = realloc(*tokens, next * sizeof(**tokens));
        if (grown == NULL) return 0;

        *tokens = grown;
        *capacity = next;
    }

    if (length == SIZE_MAX) return 0;

    char *word = malloc(length + 1);
    if (word == NULL) return 0;

    memcpy(word, start, length);
    word[length] = '\0';

    (*tokens)[*count] = word;
    (*count)++;

    return 1;
}

//Split English, Pinyin and Chinese into tokens using FMM
int tokenize_multilingual(
    const char *text,
    char ***out_tokens,
    size_t *out_count
) {

    if (out_tokens == NULL || out_count == NULL) return 0;

    *out_tokens = NULL;
    *out_count = 0;

    if (text == NULL) return 0;

    size_t bytes = strlen(text);
    if (bytes == SIZE_MAX) return 0;

    char *copy = malloc(bytes + 1);
    if (copy == NULL) return 0;

    memcpy(copy, text, bytes + 1);
    normalize_text(copy);

    char **tokens = NULL;
    size_t count = 0;
    size_t capacity = 0;
    const char *p = copy;

    while (*p != '\0') {

        if (*p == ' ') {
            p++;
            continue;
        }

        const char *start = p;
        size_t length;

        if (is_chinese_character(p)) {
            length = chinese_match_width(p);
            p += length;
        } else {
            do {
                p += utf8_width(p);
            } while (*p != '\0' && *p != ' ' &&
                     !is_chinese_character(p));

            length = (size_t)(p - start);
        }

        if (!append_token(&tokens, &count, &capacity, start, length)) {
            free(copy);
            free_tokens(tokens, count);
            return 0;
        }
    }

    free(copy);
    *out_tokens = tokens;
    *out_count = count;
    return 1;
}
