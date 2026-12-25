#pragma once

#include "quantcore/drill.hpp"
#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Mock assessments: one timed practice paper for each firm, made of sections whose questions come from the drills'
// own question banks. The shapes follow what firms publish or candidates report; the questions are all original.
struct MockSection {
    std::string name;
    int count = 0;
    // The section's clock. Zero: it carries on with the clock of the section before it.
    int seconds = 0;
    // The clock is split evenly and each question gets its own share, with no saving time for later.
    bool perQuestion = false;
    // A wrong answer takes a point off.
    bool negative = false;
};

struct MockExam {
    std::string key;
    std::vector<MockSection> sections;
    // An interview shows the worked answer after every question and stops the clock while you read it. A test shows
    // nothing until the end.
    bool interview = false;

    int count() const;
    int seconds() const;
};

// Every exam, in the order of the launcher. "quantmaths" is a drill on the same rails rather than a firm.
const std::vector<MockExam>& mockExams();
// nullptr for an unknown key.
const MockExam* findMockExam(const std::string& key);

// The questions of one section, or of the whole exam in section order, with no prompt repeated in a section.
std::vector<DrillItem> mockSectionPaper(Random& rng, const std::string& key, int section);
std::vector<DrillItem> mockPaper(Random& rng, const std::string& key);

} // namespace qp
