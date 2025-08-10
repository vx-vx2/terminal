#include "util.h"

namespace util {
    void prefix_substring_native(char* str, const char* prefix, size_t buffer_size)
    {
        size_t prefixLen = strlen(prefix);
        size_t strLen = strlen(str);

        // Check if there is enough space in the buffer
        if (prefixLen + strLen >= buffer_size) {
            return;
        }

        memmove(str + prefixLen, str, strLen + 1); // +1 to move the null terminator

        memcpy(str, prefix, prefixLen);
    }

    void split_string_native(const char* str, char delimiter, const char*& before_delimiter, const char*& after_delimiter)
    {
        const char* pos = strchr(str, delimiter);
        if (pos != nullptr) {
            size_t before_len = pos - str;
            size_t after_len = strlen(pos + 1);

           char* before_c = new char[before_len + 1];
            char* after_c = new char[after_len + 1];

            strncpy(before_c, str, before_len + 1);
            before_c[before_len] = '\0';

            strncpy(after_c, pos + 1, after_len + 1);
            after_c[after_len] = '\0';

            before_delimiter = before_c;
            after_delimiter = after_c;
        }
        else {
            before_delimiter = strdup(str);
            after_delimiter = nullptr;
        }
    }

    void remove_substring_native(char* str, const char* sub)
    {
        char* pos = strstr(str, sub);
        if (pos != nullptr) {
            size_t len = strlen(sub);
            memmove(pos, pos + len, strlen(pos + len) + 1); // +1 to include the null terminator
        }
    }

    void remove_substring_std(std::string& str, const std::string& to_remove)
    {
        size_t pos = str.find(to_remove);
        if (pos != std::string::npos) {
            str.erase(pos, to_remove.length());
        }
    }

    bool split_string_std(const std::string& str, char delimiter, std::string& before, std::string& after)
    {
        size_t pos = str.find(delimiter);
        if (pos != std::string::npos) {
            before = str.substr(0, pos);
            after = str.substr(pos + 1);
            return true;
        }
        return false;
    }
}