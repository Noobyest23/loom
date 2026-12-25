#ifndef LOOM_UTILS_H
#define LOOM_UTILS_H

#include <map>
#include <string>
#include <string_view>

std::string get_file_contents(const char* filename);

void print_message(std::string from, std::string msg);

void print_warning(std::string from, std::string msg);

void print_error(std::string from, std::string msg);

class File {
public:
    File() = default;
    explicit File(std::string path);

    void set_path(std::string path);
    const std::string& get_path() const;

    bool exists() const;

    void load();
    void load(const std::string& path);

    void save() const;
    void save(const std::string& path);

    // Appends to the in-memory buffer; call save() to flush to disk.
    void write(std::string_view text);
    void write_line(std::string_view line);
    void clear();

    const std::string& get_contents() const;
    void set_contents(std::string contents);

private:
    std::string path;
    std::string contents;
};

class IniParser {
public:
    void load(const std::string& filename);

    bool contains(const std::string& key) const;
    bool contains(const std::string& section, const std::string& key) const;

    const std::string& get_string(const std::string& key) const;
    const std::string& get_string(const std::string& section, const std::string& key) const;

    int get_int(const std::string& key) const;
    int get_int(const std::string& section, const std::string& key) const;

private:
    using Section = std::map<std::string, std::string>;
    std::map<std::string, Section> values;
};

#endif
