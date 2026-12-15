#include "learnzone.h"

#include "quantcore/learn.hpp"

namespace {

QString qs(const std::string& text)
{
    return QString::fromStdString(text);
}

QString blockType(qp::LearnBlock type)
{
    switch (type) {
    case qp::LearnBlock::Heading:
        return QStringLiteral("heading");
    case qp::LearnBlock::Bullets:
        return QStringLiteral("bullets");
    case qp::LearnBlock::Formula:
        return QStringLiteral("formula");
    case qp::LearnBlock::Tip:
        return QStringLiteral("tip");
    case qp::LearnBlock::Para:
        break;
    }
    return QStringLiteral("para");
}

QVariantMap moduleMap(const qp::LearnModule& module)
{
    QVariantList lessons;
    int number = 0;
    for (const auto& lesson : module.lessons) {
        lessons.append(QVariantMap{{QStringLiteral("id"), qs(lesson.id)},
                                   {QStringLiteral("title"), qs(lesson.title)},
                                   {QStringLiteral("summary"), qs(lesson.summary)},
                                   {QStringLiteral("minutes"), lesson.minutes},
                                   {QStringLiteral("number"), ++number}});
    }
    return {{QStringLiteral("id"), qs(module.id)},
            {QStringLiteral("title"), qs(module.title)},
            {QStringLiteral("glyph"), qs(module.glyph)},
            {QStringLiteral("summary"), qs(module.summary)},
            {QStringLiteral("lessons"), lessons}};
}

}  // namespace

LearnZone::LearnZone(QObject* parent) : QObject(parent) {}

int LearnZone::lessonCount() const
{
    return static_cast<int>(qp::learnLessonIds().size());
}

QVariantList LearnZone::modules() const
{
    QVariantList list;
    for (const auto& module : qp::learnCurriculum())
        list.append(moduleMap(module));
    return list;
}

QVariantMap LearnZone::module(const QString& id) const
{
    for (const auto& module : qp::learnCurriculum())
        if (qs(module.id) == id)
            return moduleMap(module);
    return {};
}

QVariantMap LearnZone::lesson(const QString& id) const
{
    const std::string key = id.toStdString();
    const qp::Lesson* lesson = qp::findLesson(key);
    const qp::LearnModule* module = qp::findLessonModule(key);
    if (!lesson || !module)
        return {};

    QVariantList body;
    for (const auto& block : lesson->body)
        body.append(QVariantMap{{QStringLiteral("type"), blockType(block.type)},
                                {QStringLiteral("text"), qs(block.text)}});
    QVariantList examples;
    for (const auto& e : lesson->examples)
        examples.append(QVariantMap{{QStringLiteral("id"), qs(e.id)},
                                    {QStringLiteral("title"), qs(e.title)},
                                    {QStringLiteral("problem"), qs(e.problem)},
                                    {QStringLiteral("solution"), qs(e.solution)},
                                    {QStringLiteral("answer"), qs(e.answer)}});
    QStringList traps, practise;
    for (const auto& trap : lesson->traps)
        traps.append(qs(trap));
    for (const auto& game : lesson->practise)
        practise.append(qs(game));

    int number = 0;
    for (std::size_t i = 0; i < module->lessons.size(); ++i)
        if (&module->lessons[i] == lesson)
            number = static_cast<int>(i) + 1;

    const std::vector<std::string> order = qp::learnLessonIds();
    int position = 0;
    for (std::size_t i = 0; i < order.size(); ++i)
        if (order[i] == key)
            position = static_cast<int>(i);
    const qp::Lesson* prev = position > 0 ? qp::findLesson(order[position - 1]) : nullptr;
    const qp::Lesson* next = position + 1 < static_cast<int>(order.size()) ? qp::findLesson(order[position + 1])
                                                                           : nullptr;

    return {{QStringLiteral("id"), id},
            {QStringLiteral("title"), qs(lesson->title)},
            {QStringLiteral("summary"), qs(lesson->summary)},
            {QStringLiteral("minutes"), lesson->minutes},
            {QStringLiteral("module"), qs(module->id)},
            {QStringLiteral("moduleTitle"), qs(module->title)},
            {QStringLiteral("moduleGlyph"), qs(module->glyph)},
            {QStringLiteral("number"), number},
            {QStringLiteral("count"), static_cast<int>(module->lessons.size())},
            {QStringLiteral("position"), position + 1},
            {QStringLiteral("total"), static_cast<int>(order.size())},
            {QStringLiteral("prevId"), prev ? qs(prev->id) : QString()},
            {QStringLiteral("prevTitle"), prev ? qs(prev->title) : QString()},
            {QStringLiteral("nextId"), next ? qs(next->id) : QString()},
            {QStringLiteral("nextTitle"), next ? qs(next->title) : QString()},
            {QStringLiteral("body"), body},
            {QStringLiteral("examples"), examples},
            {QStringLiteral("traps"), traps},
            {QStringLiteral("practise"), practise}};
}

QStringList LearnZone::lessonIds() const
{
    QStringList ids;
    for (const auto& id : qp::learnLessonIds())
        ids.append(qs(id));
    return ids;
}

QVariantList LearnZone::search(const QString& query) const
{
    QVariantList list;
    for (const auto& hit : qp::learnSearch(query.toStdString())) {
        const qp::Lesson* lesson = qp::findLesson(hit.lessonId);
        const qp::LearnModule* module = qp::findLessonModule(hit.lessonId);
        if (!lesson || !module)
            continue;
        list.append(QVariantMap{{QStringLiteral("id"), qs(lesson->id)},
                                {QStringLiteral("title"), qs(lesson->title)},
                                {QStringLiteral("moduleTitle"), qs(module->title)},
                                {QStringLiteral("snippet"), qs(hit.snippet)}});
    }
    return list;
}
