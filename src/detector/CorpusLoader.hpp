#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Ground truth for a suspicious document, read from the PAN-PC-11 XML file that sits
// next to it (suspicious-document00001.txt + suspicious-document00001.xml).
enum class Label { Unknown, Original, Plagiarized };

struct Document {
    std::string path;  // full path on disk
    std::string name;  // file name without directory
    std::string text;  // raw file contents
    Label label = Label::Unknown;
};

const char* labelName(Label label);

// Load every .txt file under `directory` (recursively), sorted by path so runs are
// repeatable. maxDocs = 0 means no limit (PAN-PC-11 has ~26,000 documents per side).
//
// Labels follow the PAN-PC-11 convention: if the matching .xml contains a
// <feature name="plagiarism" ...> entry the document is Plagiarized; if the .xml
// exists without one it is Original; with no .xml it is Unknown.
//
// Time: O(F log F + B) for F files and B bytes read (std::sort on the paths + reading).
std::vector<Document> loadDocuments(const std::string& directory, std::size_t maxDocs = 0);

// Load one file as a Document (label read the same way). O(B).
Document loadDocument(const std::string& path);
