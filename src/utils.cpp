#include <cerrno>
#include "utils.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

std::string get_file_contents(const char* filename) {
    std::ifstream in(filename, std::ios::binary);
    if (in) {
        std::string contents;
        in.seekg(0, std::ios::end);
        contents.resize(in.tellg());
        in.seekg(0, std::ios::beg);
        in.read(&contents[0], contents.size());
        in.close();
        return contents;
    }
    throw(errno);
}

void print_message(std::string from, std::string message) {
    std::cout << "[" << from << "] " << message << std::endl;
}

void print_warning(std::string from, std::string message) {
    std::cout << "[" << from << "] " << "\033[33m" << message << "\033[0m" << std::endl;
}

void print_error(std::string from, std::string message) {
    std::cout << "[" << from << "] " << "\033[31m" << message << "\033[0m" << std::endl;
}

#include <charconv>
#include <stdexcept>
#include <string_view>

namespace {
std::string read_file_bytes(const std::string& path) {
    if (path.empty()) {
        throw std::runtime_error("Cannot load file: filepath is empty");
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Unable to open file for reading: " + path);
    }

    std::string data{
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    };
    if (input.bad()) {
        throw std::runtime_error("Unable to read file: " + path);
    }
    return data;
}

void write_file_bytes(const std::string& path, const std::string& data) {
    if (path.empty()) {
        throw std::runtime_error("Cannot save file: filepath is empty");
    }

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Unable to open file for writing: " + path);
    }

    output.write(data.data(), static_cast<std::streamsize>(data.size()));
    if (!output) {
        throw std::runtime_error("Unable to write file: " + path);
    }
}
}

File::File(std::string path)
    : path(std::move(path)) {}

void File::set_path(std::string path) {
    this->path = std::move(path);
}

const std::string& File::get_path() const {
    return path;
}

bool File::exists() const {
    if (path.empty()) {
        return false;
    }
    std::error_code ec;
    return std::filesystem::exists(path, ec);
}

void File::load() {
    contents = read_file_bytes(path);
}

void File::load(const std::string& new_path) {
    std::string loaded = read_file_bytes(new_path);
    path = new_path;
    contents = std::move(loaded);
}

void File::save() const {
    write_file_bytes(path, contents);
}

void File::save(const std::string& new_path) {
    write_file_bytes(new_path, contents);
    path = new_path;
}

void File::write(std::string_view text) {
    contents.append(text);
}

void File::write_line(std::string_view line) {
    contents.append(line);
    contents.push_back('\n');
}

void File::clear() {
    contents.clear();
}

const std::string& File::get_contents() const {
    return contents;
}

void File::set_contents(std::string contents) {
    this->contents = std::move(contents);
}

namespace {
std::string_view trim(std::string_view value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        return {};
    }

    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}
}

void IniParser::load(const std::string& filename) {
    std::ifstream input(filename);
    if (!input) {
        throw std::runtime_error("Unable to open INI file: " + filename);
    }

    std::map<std::string, Section> parsed_values;
    std::string section;
    std::string line;
    std::size_t line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        const auto content = trim(line);
        if (content.empty() || content.front() == ';' || content.front() == '#') {
            continue;
        }

        if (content.front() == '[') {
            if (content.size() < 3 || content.back() != ']') {
                throw std::runtime_error(
                    "Malformed section header in " + filename + ":" + std::to_string(line_number));
            }

            const auto name = trim(content.substr(1, content.size() - 2));
            if (name.empty()) {
                throw std::runtime_error(
                    "Empty section name in " + filename + ":" + std::to_string(line_number));
            }
            section = std::string(name);
            continue;
        }

        const auto separator = content.find('=');
        if (separator == std::string_view::npos) {
            throw std::runtime_error(
                "Expected key = value in " + filename + ":" + std::to_string(line_number));
        }

        const auto key = trim(content.substr(0, separator));
        if (key.empty()) {
            throw std::runtime_error(
                "Empty key in " + filename + ":" + std::to_string(line_number));
        }

        const auto value = trim(content.substr(separator + 1));
        parsed_values[section][std::string(key)] = std::string(value);
    }

    if (input.bad()) {
        throw std::runtime_error("Error reading INI file: " + filename);
    }

    values = std::move(parsed_values);
}

bool IniParser::contains(const std::string& key) const {
    return contains("", key);
}

bool IniParser::contains(const std::string& section, const std::string& key) const {
    const auto section_it = values.find(section);
    return section_it != values.end() && section_it->second.find(key) != section_it->second.end();
}

const std::string& IniParser::get_string(const std::string& key) const {
    return get_string("", key);
}

const std::string& IniParser::get_string(
    const std::string& section,
    const std::string& key
) const {
    const auto section_it = values.find(section);
    if (section_it == values.end()) {
        throw std::out_of_range("INI section not found: " + section);
    }

    const auto value_it = section_it->second.find(key);
    if (value_it == section_it->second.end()) {
        throw std::out_of_range("INI key not found: " + key);
    }
    return value_it->second;
}

int IniParser::get_int(const std::string& key) const {
    return get_int("", key);
}

int IniParser::get_int(const std::string& section, const std::string& key) const {
    const auto& value = get_string(section, key);
    int result = 0;
    const auto* begin = value.data();
    const auto* end = begin + value.size();
    const auto [parsed_end, error] = std::from_chars(begin, end, result);
    if (error != std::errc{} || parsed_end != end) {
        throw std::invalid_argument("INI value for '" + key + "' is not an integer: " + value);
    }
    return result;
}
