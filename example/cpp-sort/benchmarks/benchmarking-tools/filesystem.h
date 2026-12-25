#include <algorithm>
#include <iterator>
#include <string>

auto safe_file_name(std::string filename)
    -> std::string
{
    char invalid_characters[] = {'/', '\\', ':', '*', '?', '"', '<', '>', '|'};

    for (char& character : filename) {
        auto found_it = std::find(std::begin(invalid_characters),
                                  std::end(invalid_characters),
                                  character);
        if (found_it != std::end(invalid_characters)) {
            character = '_';
        }
    }

    return filename;
}
