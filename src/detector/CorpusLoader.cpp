#include "CorpusLoader.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

const char* labelName(Label label) {
    switch (label) {
        case Label::Original: return "original";
        case Label::Plagiarized: return "plagiarized";
        default: return "unknown";
    }
}

namespace {

std::string readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("could not open " + path.string());
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

Label readLabel(const fs::path& textPath) {
    fs::path xmlPath = textPath;
    xmlPath.replace_extension(".xml");
    if (!fs::exists(xmlPath)) return Label::Unknown;
    const std::string xml = readFile(xmlPath);
    return xml.find("name=\"plagiarism\"") != std::string::npos ? Label::Plagiarized : Label::Original;
}

}  // namespace

Document loadDocument(const std::string& path) {
    fs::path p(path);
    Document doc;
    doc.path = p.string();
    doc.name = p.filename().string();
    doc.text = readFile(p);
    doc.label = readLabel(p);
    return doc;
}

std::vector<Document> loadDocuments(const std::string& directory, std::size_t maxDocs) {
    if (!fs::is_directory(directory)) throw std::runtime_error(directory + " is not a directory");

    std::vector<fs::path> files;
    for (const auto& entry : fs::recursive_directory_iterator(directory)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());
    if (maxDocs > 0 && files.size() > maxDocs) files.resize(maxDocs);

    std::vector<Document> docs;
    docs.reserve(files.size());
    for (const auto& f : files) docs.push_back(loadDocument(f.string()));
    return docs;
}
