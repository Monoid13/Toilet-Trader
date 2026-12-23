#include "quantcore/learn.hpp"

#include "learn/modules.hpp"

#include <algorithm>

namespace qp {

const std::vector<LearnModule>& learnCurriculum()
{
    static const std::vector<LearnModule> course = {
        learnModuleStart(),   learnModuleMental(),  learnModuleCounting(), learnModuleProb(),
        learnModuleEv(),      learnModuleStats(),   learnModuleProcess(),  learnModuleBetting(),
        learnModuleMarkets(), learnModuleOptions(), learnModulePoker(),
        learnModulePuzzles(),
    };
    return course;
}

const Lesson* findLesson(const std::string& id)
{
    for (const auto& module : learnCurriculum())
        for (const auto& lesson : module.lessons)
            if (lesson.id == id)
                return &lesson;
    return nullptr;
}

const LearnModule* findLessonModule(const std::string& lessonId)
{
    for (const auto& module : learnCurriculum())
        for (const auto& lesson : module.lessons)
            if (lesson.id == lessonId)
                return &module;
    return nullptr;
}

std::vector<std::string> learnLessonIds()
{
    std::vector<std::string> ids;
    for (const auto& module : learnCurriculum())
        for (const auto& lesson : module.lessons)
            ids.push_back(lesson.id);
    return ids;
}

std::vector<std::string> lessonTexts(const Lesson& lesson)
{
    std::vector<std::string> texts = {lesson.title, lesson.summary};
    for (const auto& block : lesson.body)
        texts.push_back(block.text);
    for (const auto& example : lesson.examples) {
        texts.push_back(example.title);
        texts.push_back(example.problem);
        texts.push_back(example.solution);
        texts.push_back(example.answer);
    }
    for (const auto& trap : lesson.traps)
        texts.push_back(trap);
    return texts;
}

namespace {

// Lower-cases ASCII letters only, so byte offsets stay the same as in the original UTF-8 text.
std::string lowerAscii(std::string text)
{
    for (auto& c : text)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return text;
}

bool continuationByte(char c)
{
    return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
}

// About `width` bytes of `text` around byte `at`, cut at spaces where it can be, with "…" where it was cut.
std::string extract(const std::string& text, std::size_t at, std::size_t width)
{
    std::size_t begin = at > width / 3 ? at - width / 3 : 0;
    std::size_t end = std::min(text.size(), begin + width);
    if (begin > 0) {
        const std::size_t space = text.find(' ', begin);
        if (space != std::string::npos && space < at)
            begin = space + 1;
    }
    if (end < text.size()) {
        const std::size_t space = text.rfind(' ', end);
        if (space != std::string::npos && space > at)
            end = space;
    }
    while (begin > 0 && continuationByte(text[begin]))
        --begin;
    while (end < text.size() && continuationByte(text[end]))
        ++end;
    std::string out = text.substr(begin, end - begin);
    for (auto& c : out)
        if (c == '\n')
            c = ' ';
    return (begin > 0 ? "…" : "") + out + (end < text.size() ? "…" : "");
}

}  // namespace

std::vector<LearnHit> learnSearch(const std::string& query, std::size_t limit)
{
    std::vector<std::string> words;
    {
        const std::string lowered = lowerAscii(query);
        std::size_t i = 0;
        while (i < lowered.size()) {
            while (i < lowered.size() && (lowered[i] == ' ' || lowered[i] == '\t'))
                ++i;
            std::size_t j = i;
            while (j < lowered.size() && lowered[j] != ' ' && lowered[j] != '\t')
                ++j;
            if (j > i)
                words.push_back(lowered.substr(i, j - i));
            i = j;
        }
    }
    if (words.empty())
        return {};

    struct Ranked {
        int rank;
        std::size_t order;
        LearnHit hit;
    };
    std::vector<Ranked> found;
    std::size_t order = 0;
    for (const auto& module : learnCurriculum()) {
        for (const auto& lesson : module.lessons) {
            ++order;
            const std::vector<std::string> texts = lessonTexts(lesson);
            std::vector<std::string> lowered;
            for (const auto& text : texts)
                lowered.push_back(lowerAscii(text));
            const std::string moduleTitle = lowerAscii(module.title);

            bool all = true;
            int inTitle = 0;
            for (const auto& word : words) {
                bool hit = moduleTitle.find(word) != std::string::npos;
                for (const auto& text : lowered)
                    hit = hit || text.find(word) != std::string::npos;
                if (!hit) {
                    all = false;
                    break;
                }
                if (lowered[0].find(word) != std::string::npos)
                    ++inTitle;
            }
            if (!all)
                continue;

            // A title that holds every word speaks for itself: show the summary under it.
            LearnHit hit{lesson.id, extract(texts[1], 0, 140)};
            bool placed = inTitle == static_cast<int>(words.size());
            for (std::size_t t = 1; t < lowered.size() && !placed; ++t) {
                for (const auto& word : words) {
                    const std::size_t at = lowered[t].find(word);
                    if (at != std::string::npos) {
                        hit.snippet = extract(texts[t], at, 140);
                        placed = true;
                        break;
                    }
                }
            }
            const int rank = inTitle == static_cast<int>(words.size()) ? 0 : inTitle > 0 ? 1 : 2;
            found.push_back({rank, order, hit});
        }
    }
    std::stable_sort(found.begin(), found.end(), [](const Ranked& a, const Ranked& b) {
        return a.rank != b.rank ? a.rank < b.rank : a.order < b.order;
    });
    std::vector<LearnHit> hits;
    for (const auto& r : found) {
        if (hits.size() >= limit)
            break;
        hits.push_back(r.hit);
    }
    return hits;
}

}  // namespace qp
