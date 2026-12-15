#pragma once

#include <cstddef>
#include <string>
#include <vector>

// The Learning Zone: a fixed course of notes for trading interviews and online assessments. Modules hold
// lessons; a lesson has key ideas, worked examples, common traps and links to the games that practise it.
// The text is plain UTF-8 (powers as superscripts, symbols the bundled DejaVu Sans font has).
namespace qp {

enum class LearnBlock {
    Heading,  // a short sub-heading inside the key ideas
    Para,     // a paragraph
    Bullets,  // a bullet list, one bullet per line ('\n' separates them)
    Formula,  // a formula, shown centred in its own box
    Tip       // a highlighted tip
};

struct LearnText {
    LearnBlock type = LearnBlock::Para;
    std::string text;
};

struct LearnExample {
    std::string id;        // "<lesson id>-e<n>"
    std::string title;
    std::string problem;
    std::string solution;  // the working, shown when the example is opened
    std::string answer;    // the result in a few words
};

struct Lesson {
    std::string id;
    std::string title;
    std::string summary;
    int minutes = 6;                     // reading time
    std::vector<LearnText> body;         // the key ideas
    std::vector<LearnExample> examples;  // worked examples
    std::vector<std::string> traps;      // common mistakes
    std::vector<std::string> practise;   // game keys (GameCatalog.qml) that practise the lesson
};

struct LearnModule {
    std::string id;
    std::string title;
    std::string glyph;
    std::string summary;
    std::vector<Lesson> lessons;
};

// Every module in course order.
const std::vector<LearnModule>& learnCurriculum();

// The lesson with this id, or nullptr.
const Lesson* findLesson(const std::string& id);
// The module that holds the lesson, or nullptr.
const LearnModule* findLessonModule(const std::string& lessonId);
// Every lesson id in course order.
std::vector<std::string> learnLessonIds();

// Every piece of text in a lesson (title, summary, key ideas, examples, traps), for search and checks.
std::vector<std::string> lessonTexts(const Lesson& lesson);

struct LearnHit {
    std::string lessonId;
    std::string snippet;  // a short extract around the first match outside the title, or the summary
};

// Lessons that contain every word of the query (case-insensitive for ASCII letters), lessons whose title
// matches first, then course order. An empty query finds nothing.
std::vector<LearnHit> learnSearch(const std::string& query, std::size_t limit = 50);

}  // namespace qp
