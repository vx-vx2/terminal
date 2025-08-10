#pragma once
#include <iostream>
#include <string.h>

namespace util {
	void prefix_substring_native(char* str, const char* prefix, size_t buffer_size);
	void split_string_native(const char* str, char delimiter, const char*& before_delimiter, const char*& after_delimiter);
	void remove_substring_native(char* str, const char* sub);
	void remove_substring_std(std::string& str, const std::string& to_remove);
	bool split_string_std(const std::string& str, char delimiter, std::string& before, std::string& after);
}