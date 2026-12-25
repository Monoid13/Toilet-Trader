#pragma once

#include "drillrunner.h"

#include "quantcore/mock.hpp"

#include <QTimer>

#include <vector>

// A mock assessment (see quantcore/mock.hpp): the whole paper, or one section on its own. It keeps the clocks,
// pauses before each section that has its own clock, and takes points off where wrong answers cost.
class MockExam : public DrillRunner {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString key READ key WRITE setKey NOTIFY keyChanged)
    // The exam's sections: [{ name, count, seconds, sharesClock, perQuestion, negative, soloSeconds, rounded, exact }].
    // soloSeconds is its time when practiced on its own; rounded and exact say whether it has typed answers graded
    // with a margin, and sums graded without one.
    Q_PROPERTY(QVariantList sections READ sections NOTIFY keyChanged)
    Q_PROPERTY(bool interview READ interview NOTIFY keyChanged)
    // The section being practiced on its own, or -1 for the whole exam.
    Q_PROPERTY(int part READ part NOTIFY progressChanged)
    // Between sections: the next one's clock has not started.
    Q_PROPERTY(bool waiting READ waiting NOTIFY progressChanged)
    // The current section, as an index into `sections`, and the question's place in it from 1.
    Q_PROPERTY(int sectionIndex READ sectionIndex NOTIFY progressChanged)
    Q_PROPERTY(int sectionPosition READ sectionPosition NOTIFY progressChanged)
    // The running clock: its length and what is left, in seconds; 0 and 0 when there is none.
    Q_PROPERTY(int clockTotal READ clockTotal NOTIFY clockChanged)
    Q_PROPERTY(int clockLeft READ clockLeft NOTIFY clockChanged)
    // Right answers less any points taken off.
    Q_PROPERTY(double net READ net NOTIFY progressChanged)
    // Questions the clock never let you see.
    Q_PROPERTY(int unreached READ unreached NOTIFY progressChanged)
    // [{ name, net, max, correct, close, wrong, skipped, seconds }], for the sections played
    Q_PROPERTY(QVariantList breakdown READ breakdown NOTIFY progressChanged)

public:
    explicit MockExam(QObject* parent = nullptr);

    QString key() const { return key_; }
    void setKey(const QString& key);
    QVariantList sections() const { return sections_; }
    bool interview() const { return exam_ && exam_->interview; }
    int part() const { return part_; }
    bool waiting() const { return waiting_; }
    int sectionIndex() const;
    int sectionPosition() const;
    int clockTotal() const { return clockTotal_; }
    int clockLeft() const { return clockLeft_; }
    double net() const;
    int unreached() const { return static_cast<int>(unreached_.size()); }
    QVariantList breakdown() const;

    // The whole exam (-1) or one of its sections.
    Q_INVOKABLE void start(int part = -1);
    // Starts the clock of the section that is waiting.
    Q_INVOKABLE void beginSection();
    // Leaves the rest of this section unanswered and goes on to the next one, or to the results.
    Q_INVOKABLE void endSection();
    // Stops the clock while an interview answer is being read.
    Q_INVOKABLE void setPaused(bool paused);
    // Brings the clock up to date, as when the app comes back from the background.
    Q_INVOKABLE void checkClock() { refreshClock(); }
    // Did this question (as in `review`) ever come up?
    Q_INVOKABLE bool wasReached(int index) const;

signals:
    void keyChanged();
    void clockChanged();

protected:
    bool mayAnswer() override;
    void onGraded(std::size_t i, qp::DrillGrade grade, const QString& given) override;
    void onGameOver() override;

private:
    struct Played {
        int section = 0; // index into the exam's sections
        int first = 0;   // its first question
        double seconds = 0.0;
    };
    // Index into played_ of the question on screen.
    int current() const;
    const qp::MockSection& sectionAt(int played) const;
    int lengthOf(int played) const;
    void describeSections();
    // The time a section of the exam gets when it is practiced on its own.
    int soloSeconds(std::size_t section) const;
    double netOf(int first, int count) const;
    // Leaves questions up to `index` as not reached.
    void leaveTo(int index);
    // The first question after the ones that share the running clock.
    int clockEnd() const;
    void startClock(int seconds);
    void stopClock();
    void clearClock();
    void refreshClock();
    void expire();
    // Called when the question on screen has changed: waits, starts a clock or lets it run on.
    void moved(int before);
    void addTime();

    const qp::MockExam* exam_ = nullptr;
    QString key_;
    QVariantList sections_;
    qp::Random rng_;
    std::vector<Played> played_;
    std::vector<int> unreached_;
    int part_ = -1;
    bool waiting_ = false;
    bool paused_ = false;
    int clockTotal_ = 0;
    int clockLeft_ = 0;
    // Wall-clock deadline, so time spent with the app in the background still counts.
    qint64 deadline_ = 0;
    qint64 pausedLeft_ = 0;
    // When the current question came up, for the time spent on each section.
    qint64 since_ = 0;
    QTimer timer_;
};
