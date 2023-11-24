#include "config.h"

std::vector<std::string> split(std::string line, std::string delimiter) {
    std::vector<std::string> split_line;

    size_t pos = 0;
    std::string token;
    while ((pos = line.find(delimiter)) != std::string::npos) {
        token = line.substr(0, pos);
        split_line.push_back(token);
        line.erase(0, pos + delimiter.length());
    }
    split_line.push_back(line);

    return split_line;
}

void checkDirectoryExist(const std::string &dirPath) {
    std::stringstream msg;

    if (!std::filesystem::is_directory(std::filesystem::status(dirPath))) {
        msg << "Path '" << dirPath << "' is not accesible. Please make sure";
        msg << " that the directory path is accesible from the project root.";
        throw std::runtime_error(msg.str());
    }
}

void checkFileExist(const std::string &filePath) {
    std::stringstream msg;

    if (!std::filesystem::exists(filePath)) {
        msg << "File '" << filePath << "' do not exist. Please make sure";
        msg << " that file exists and is accessible from the project root.";
        throw std::runtime_error(msg.str());
    }
}

/**
 * @brief Throws a runtime error, if one of the file does not exist.
 * @param filePath file path to check
 */
void checkFilesExist(const std::vector<std::string> &filePaths) {
    for (const auto &filePath : filePaths) {
        checkFileExist(filePath);
    }
}