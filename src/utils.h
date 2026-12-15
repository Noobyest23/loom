#include <string>

std::string get_file_contents(const char* filename);

void print_message(std::string from, std::string msg);

void print_warning(std::string from, std::string msg);

void print_error(std::string from, std::string msg);

#include <map>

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
