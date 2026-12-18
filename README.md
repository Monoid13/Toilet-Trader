# Toilet Trader

**Quant trader interview practice for your toilet breaks.**

Toilet Trader is a short-session practice app for quant trading interviews and online assessments. It has
56 games, from mental maths and probability to market making and pattern puzzles, plus a Learning Zone with
notes on the topics they test. It runs on Android and Windows.

<p align="center">
  <img src="docs/images/home.png" width="200" alt="Practice screen with the Daily Workout and the game launcher">
  <img src="docs/images/learn.png" width="200" alt="Learn tab listing the Learning Zone modules">
  <img src="docs/images/lesson.png" width="200" alt="A lesson with key ideas, formulas and worked examples">
  <img src="docs/images/stats.png" width="200" alt="Progress screen with personal bests and score history">
</p>

## Download

Get the latest build from the [Releases page](https://github.com/Monoid13/Toilet-Trader/releases).

- **Android:** download `ToiletTrader-<version>-android.apk` and open it on your phone to install. Needs Android 8
  or later.
- **Windows:** download `ToiletTrader-<version>-windows-x64.zip`, unzip it anywhere and run `Toilet Trader.exe`.
  Keep the unzipped folder together. No installer is needed. Windows may show a SmartScreen warning because the program is unsigned. Choose
  **More info > Run anyway**.

**To update,** install the new version over the old one (or unzip it over the old folder). Your data is kept.

From version 1.21.3 the released app is the Kotlin and Compose version. On Android it updates over the earlier app
and keeps your Hold'em Lab stats, history and course progress. Scores, the question bank, notes, photos and
highlights from versions before 1.21.3 are not carried over yet.

## Practice

Practice is the home screen. The Daily Workout sits at the top, with your streak and a Start button. Below it are
the games, grouped into sections. Touch and hold a game for its description and best score.

### Daily and review

- **Daily Workout:** 30 untimed questions that are the same for everyone on the same day.
- **Review Mistakes:** wrong answers come back on a schedule until you get them right.

<table align="center">
  <tr>
    <td align="center"><img src="docs/images/games/daily.png" width="180" alt="Daily Workout question screen"><br><b>Daily Workout</b></td>
    <td align="center"><img src="docs/images/games/review.png" width="180" alt="Review Mistakes screen with its settings"><br><b>Review Mistakes</b></td>
  </tr>
</table>

### Mental maths

- **Zetamac Arithmetic:** the classic 120-second drill of +, −, × and ÷.
- **80 in 8:** 80 multiple-choice questions in 8 minutes, with no calculator.
- **Number Sequences:** 20 next-term puzzles in 10 minutes.
- **Harder Sequences:** 15 tougher next-term puzzles in 10 minutes.
- **Quick Estimates:** rough answers in 3 minutes. Within 5% scores a point.
- **Chain Arithmetic:** keep a running total while the steps flash past.
- **Size Up:** 40 pairs in 2 minutes. Tap the bigger expression.
- **Whole Numbers:** 15 puzzles in 8 minutes with whole-number answers.

<table align="center">
  <tr>
    <td align="center"><img src="docs/images/games/zetamac.png" width="180" alt="Zetamac Arithmetic problem with the answer box"><br><b>Zetamac Arithmetic</b></td>
    <td align="center"><img src="docs/images/games/eighty.png" width="180" alt="80 in 8 multiple-choice question with five answers"><br><b>80 in 8</b></td>
    <td align="center"><img src="docs/images/games/sequences.png" width="180" alt="Number Sequences puzzle asking for the next term"><br><b>Number Sequences</b></td>
    <td align="center"><img src="docs/images/games/sequences-hard.png" width="180" alt="Harder Sequences puzzle asking for the next term"><br><b>Harder Sequences</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/games/estimates.png" width="180" alt="Quick Estimates question with an answer box"><br><b>Quick Estimates</b></td>
    <td align="center"><img src="docs/images/games/chain.png" width="180" alt="Chain Arithmetic showing a running total and the next step"><br><b>Chain Arithmetic</b></td>
    <td align="center"><img src="docs/images/games/sizeup.png" width="180" alt="Size Up with two expressions to compare"><br><b>Size Up</b></td>
    <td align="center"><img src="docs/images/games/wholenumbers.png" width="180" alt="Whole Numbers puzzle with a whole-number answer box"><br><b>Whole Numbers</b></td>
  </tr>
</table>

### Probability & risk

- **Probability & EV:** 12 questions in 8 minutes on probability and expected value.
- **Fair Price:** pick the fair price of 20 bets in 10 minutes.
- **Stats Sprint:** 20 statistics questions in 10 minutes.
- **Counting Sprint:** 15 counting problems in 8 minutes.
- **Likelihood List:** put five events in order from most to least likely.
- **Intervals:** give a lower and upper bound for 18 quantities.
- **Balloon Risk:** pump balloons for points and bank them before they pop.
- **Edge & Sizing:** 20 gambles with a $1,000 bankroll. Work out the odds and size the bets.

<table align="center">
  <tr>
    <td align="center"><img src="docs/images/games/probability.png" width="180" alt="Probability and EV question with an answer box"><br><b>Probability &amp; EV</b></td>
    <td align="center"><img src="docs/images/games/fairprice.png" width="180" alt="Fair Price bet with five prices to choose from"><br><b>Fair Price</b></td>
    <td align="center"><img src="docs/images/games/stats.png" width="180" alt="Stats Sprint statistics question with four choices"><br><b>Stats Sprint</b></td>
    <td align="center"><img src="docs/images/games/counting.png" width="180" alt="Counting Sprint problem with an exact-answer box"><br><b>Counting Sprint</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/games/likelihood.png" width="180" alt="Likelihood List with five events to rank"><br><b>Likelihood List</b></td>
    <td align="center"><img src="docs/images/games/intervals.png" width="180" alt="Intervals question with a lower and upper bound"><br><b>Intervals</b></td>
    <td align="center"><img src="docs/images/games/balloons.png" width="180" alt="Balloon Risk with balloons being pumped"><br><b>Balloon Risk</b></td>
    <td align="center"><img src="docs/images/games/betting.png" width="180" alt="Edge &amp; Sizing gamble with a stake choice"><br><b>Edge &amp; Sizing</b></td>
  </tr>
</table>

### Trading

- **Market Making:** quote a bid and an ask on a hidden total as it is revealed.
- **Position Tracker:** keep your position and P&L in your head as fills flash past.
- **Fermi Markets:** make an 80% range for ten unknown quantities.
- **Order Book:** 20 questions on reading a depth ladder and a trade tape.
- **ETF Arbitrage:** a two-minute live simulation of an ETF and its three stocks.
- **Options Basics:** 20 options questions in 10 minutes.
- **Hold'em Lab:** no-limit Texas Hold'em against bots, with a coach that grades each decision.

<table align="center">
  <tr>
    <td align="center"><img src="docs/images/games/market.png" width="180" alt="Market Making quote screen with bid and ask"><br><b>Market Making</b></td>
    <td align="center"><img src="docs/images/games/position.png" width="180" alt="Position Tracker fills tape with running position"><br><b>Position Tracker</b></td>
    <td align="center"><img src="docs/images/games/fermi.png" width="180" alt="Fermi Markets quote with a low and high bound"><br><b>Fermi Markets</b></td>
    <td align="center"><img src="docs/images/games/orderbook.png" width="180" alt="Order Book depth ladder with bids and asks"><br><b>Order Book</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/games/etf.png" width="180" alt="ETF Arbitrage live quotes for an ETF and its stocks"><br><b>ETF Arbitrage</b></td>
    <td align="center"><img src="docs/images/games/options.png" width="180" alt="Options Basics question with multiple-choice answers"><br><b>Options Basics</b></td>
    <td align="center"><img src="docs/images/games/poker.png" width="180" alt="Hold'em Lab menu: play, drills, lessons and opening ranges"><br><b>Hold'em Lab</b></td>
  </tr>
</table>

### Reasoning

Each three-minute drill starts with two warm-ups, then four core and four stretch questions. The results
show a score for each level. Levels reflect the steps needed to solve a question. Player success rates
have yet to be measured.

- **Route Count:** count paths through a checkpoint while avoiding another.
- **Sample Space:** estimate percentages, then calculate conditional probabilities without replacement.
- **Logic Line:** connect clues to order four to six runners.
- **Exact Maths:** start with short products and work backwards through percentage increases.
- **Number Pattern:** separate interleaved sequences and work out how their steps change.
- **Data Shift:** estimate weighted means, correct readings and recover missing values.
- **Code Trace:** follow conditional updates and use cycles to skip repeated steps.

<table align="center">
  <tr>
    <td align="center"><img src="docs/images/games/routes.png" width="180" alt="Route Count question screen"><br><b>Route Count</b></td>
    <td align="center"><img src="docs/images/games/samples.png" width="180" alt="Sample Space question screen"><br><b>Sample Space</b></td>
    <td align="center"><img src="docs/images/games/logic.png" width="180" alt="Logic Line question screen"><br><b>Logic Line</b></td>
    <td align="center"><img src="docs/images/games/maths.png" width="180" alt="Exact Maths question screen"><br><b>Exact Maths</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/games/pattern.png" width="180" alt="Number Pattern question screen"><br><b>Number Pattern</b></td>
    <td align="center"><img src="docs/images/games/shift.png" width="180" alt="Data Shift question screen"><br><b>Data Shift</b></td>
    <td align="center"><img src="docs/images/games/trace.png" width="180" alt="Code Trace question screen"><br><b>Code Trace</b></td>
    <td align="center"><img src="docs/images/games/levels.png" width="180" alt="Drill review showing scores at three levels"><br><b>Drill review</b></td>
  </tr>
</table>

### Mock assessments

These 15 unofficial sets use original questions. The firm links describe roles or hiring processes.
Where a format comes from a candidate account or prep guide, the table links that separately.
Invitations can vary by region, role and year. Counts, wording and scoring are practice choices unless
a source specifies them. Difficulty and pass marks have no employer calibration.

| Firm | Practice focus | Questions and time | Basis for this format |
| --- | --- | --- | --- |
| [IMC](https://www.imc.com/eu/careers/recruitment-process) | Logic and mental maths | 8 + 7 in 15 min | Our mix at a [reported aptitude screen pace](https://www.calibrd.com/interview-prep/imc-trading-interview) |
| [SIG](https://careers.sig.com/jobs/11194?lang=en-us) | Probability, inference and path counting | 10 + 7 in 60 min | [Reported problem-solving screen](https://www.tradermaths.com/trading-firms-prep/sig) |
| [DRW](https://www.drw.com/work-at-drw/graduates) | Logic and probability | 3 + 3 in 45 min | Firm specifies topics, [prep guide estimates length](https://joinprepper.com/tests/drw-trader-assessment) |
| [Optiver](https://www.optiver.com/join-us/careers-in-focus/getting-hired/optiver-europe-recruitment-faq) | Find the next term | 26 in 25 min | [Reported sequence stage](https://www.tradermaths.com/trading-firms-prep/optiver) only |
| [Jane Street](https://www.janestreet.com/trading-interviews/) | Explain probability and logic problems | 4 + 4, untimed | Trading interview topics |
| [Citadel Securities](https://www.citadelsecurities.com/careers/career-perspectives/quantitative-trading-interview-process/) | Probability and statistics | 5 + 5 in 45 min | First interview duration, our question count |
| [Hudson River Trading](https://www.hudsonrivertrading.com/student-opportunities/) | Algorithms and code tracing | 5 + 5, untimed | Written reasoning for a coding screen |
| [Jump Trading](https://www.jumptrading.com/ai-ml) | Inference and algorithms | 4 + 4, untimed | Research role skills |
| [Two Sigma](https://www.twosigma.com/interviewing-for-quantitative-research-modeling/) | Data analysis and algorithms | 5 + 5, untimed | Quantitative research interview topics |
| [Akuna Capital](https://akunacapital.com/careers/job/7773141/junior-trader/) | Sequences and probability | 30 + 30 in 28 min | [Reported September 2026 format](https://www.calibrd.com/interview-prep/akuna-capital-interview) |
| [Flow Traders](https://www.flowtraders.com/careers/graduates) | Mental arithmetic | 75 in 10 min | [Published maths test length](https://www.flowtraders.com/careers/job-description/8094581) |
| [Maven Securities](https://www.mavensecurities.com/emerging-talent/) | Arithmetic then probability | 50 in 5 min, then 20 in 10 min | Two stages from [US internship reports](https://www.tradinginterview.com/maven-securities-online-assessment/) |
| [XTX Markets](https://www.xtxmarkets.com/careers/) | Data analysis and inference | 5 + 5, untimed | Statistical modelling role skills |
| [Five Rings](https://fiverings.com/positions/) | Estimation and arithmetic | 5 + 5 in 5 min | Our pace based on [candidate accounts](https://www.glassdoor.com/Interview/Five-Rings-Interview-Questions-E375785.htm) |
| [D. E. Shaw](https://www.deshaw.com/careers/interviewing-guide) | Logic and statistical inference | 4 + 4, untimed | Trading interview topics |

For discussion sets, work out an answer aloud or on paper before revealing the four options. The app
checks the answer you select. It cannot grade your reasoning or run code. Each correct answer earns one
point. Review shows the raw score, including a section breakdown for two-part sets. History scales
the result to ten points so earlier scores keep their meaning. Maven starts a fresh clock after arithmetic.
All other timed sets use one clock.

<table align="center">
  <tr>
    <td align="center"><img src="docs/images/games/imc.png" width="180" alt="IMC question screen"><br><b>IMC</b></td>
    <td align="center"><img src="docs/images/games/sig.png" width="180" alt="SIG question screen"><br><b>SIG</b></td>
    <td align="center"><img src="docs/images/games/drw.png" width="180" alt="DRW question screen"><br><b>DRW</b></td>
    <td align="center"><img src="docs/images/games/optiver.png" width="180" alt="Optiver question screen"><br><b>Optiver</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/games/jane.png" width="180" alt="Jane Street question screen"><br><b>Jane Street</b></td>
    <td align="center"><img src="docs/images/games/citadel.png" width="180" alt="Citadel Securities question screen"><br><b>Citadel Securities</b></td>
    <td align="center"><img src="docs/images/games/hrt.png" width="180" alt="HRT question screen"><br><b>HRT</b></td>
    <td align="center"><img src="docs/images/games/jump.png" width="180" alt="Jump Trading question screen"><br><b>Jump Trading</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/games/twosigma.png" width="180" alt="Two Sigma question screen"><br><b>Two Sigma</b></td>
    <td align="center"><img src="docs/images/games/akuna.png" width="180" alt="Akuna Capital question screen"><br><b>Akuna Capital</b></td>
    <td align="center"><img src="docs/images/games/flow.png" width="180" alt="Flow Traders question screen"><br><b>Flow Traders</b></td>
    <td align="center"><img src="docs/images/games/maven.png" width="180" alt="Maven Securities question screen"><br><b>Maven Securities</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/games/xtx.png" width="180" alt="XTX Markets question screen"><br><b>XTX Markets</b></td>
    <td align="center"><img src="docs/images/games/fiverings.png" width="180" alt="Five Rings question screen"><br><b>Five Rings</b></td>
    <td align="center"><img src="docs/images/games/deshaw.png" width="180" alt="D. E. Shaw question screen"><br><b>D. E. Shaw</b></td>
    <td align="center"><img src="docs/images/games/result.png" width="180" alt="Round review showing scores and worked answers"><br><b>Round review</b></td>
  </tr>
</table>

### Games

- **Memory:** remember lit squares on a grid, or a run of digits.
- **Look Back:** tap when a letter matches the one N places back.
- **Split Focus:** check equations and keep gauges in their bands at the same time.
- **Pattern Matrix:** 15 picture puzzles in 10 minutes, over four levels.
- **Tower:** rebuild a target from three towers of floors in as few moves as you can.
- **Battery:** five short games back to back, each out of 100.
- **Arrow Game:** answer the way the centre arrow points, ignoring the rest.
- **Two Rules:** switch between odd/even, high/low and prime/not as the rule changes.
- **Reaction Time:** tap the moment the panel turns green.

<table align="center">
  <tr>
    <td align="center"><img src="docs/images/games/memory.png" width="180" alt="Memory grid with lit squares"><br><b>Memory</b></td>
    <td align="center"><img src="docs/images/games/lookback.png" width="180" alt="Look Back at the start of a 1-back block"><br><b>Look Back</b></td>
    <td align="center"><img src="docs/images/games/multitask.png" width="180" alt="Split Focus gauges and equations"><br><b>Split Focus</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/games/matrix.png" width="180" alt="Pattern Matrix 3 by 3 grid with a missing figure"><br><b>Pattern Matrix</b></td>
    <td align="center"><img src="docs/images/games/tower.png" width="180" alt="Tower puzzle with three towers of lettered floors"><br><b>Tower</b></td>
    <td align="center"><img src="docs/images/games/battery.png" width="180" alt="Battery opening its first game, Target"><br><b>Battery</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/games/arrows.png" width="180" alt="Arrow Game row of five arrows"><br><b>Arrow Game</b></td>
    <td align="center"><img src="docs/images/games/tworules.png" width="180" alt="Two Rules digit with the rule shown"><br><b>Two Rules</b></td>
    <td align="center"><img src="docs/images/games/reaction.png" width="180" alt="Reaction Time panel waiting for green"><br><b>Reaction Time</b></td>
  </tr>
</table>

## Learn

The **Learn** tab holds 11 modules, 48 short lessons and 184 worked examples. Topics include mental maths,
probability, correcting a mean, ordering from clues and tracing conditional loops. Each lesson covers key ideas
and common traps. Answers stay folded until you open them. **Practise this** buttons open the games that drill the topic.
Mark a lesson as read to track your progress. There are no quizzes: the games are the practice.

## Study

**Study** is your question bank. It starts empty. Add your own questions with answers, hints and worked
solutions, then search, filter, star and highlight them. You can add photos of your working to a question.
See [More detail](#more-detail) for how to import questions.

## Progress

**Progress** shows your personal bests, averages and score history, plus question-bank progress by category.

## Your data

- Everything is stored on the device. Your scores, questions and settings are kept when you update the app.
- **Settings › Data** lets you export a backup file and import it on a new phone or a reinstalled app. Importing
  replaces what is there, and a safety copy of your current data is kept first.
- Each data file has a backup copy, and a damaged file is kept aside and recovered from its backup. Settings › Data
  shows where the data folder is, when the app last saved, and a warning if a save failed.

## Build from source

### Kotlin desktop and Android app (released)

The standalone app in [kotlin](kotlin) uses Kotlin and Compose for its screens, navigation,
timers, question selection, grading and local storage. It runs independently of Qt and C++.
It has 56 practice entries including Daily and Review, 48 lessons with 185 worked examples,
a personal question bank, score history and the full Hold'em Lab (table, coach, five drills,
a 12-chapter course, opening ranges, stats and hand history). It is the app the Releases page ships. On
Windows, it uses %APPDATA%\QuantPrep\ToiletTraderKotlin, with poker
data in its `poker` folder.

From the repository root on Windows, use a full JDK 21 and run

~~~powershell
cd kotlin
.\gradlew.bat :desktop:test
.\gradlew.bat :desktop:run
.\gradlew.bat :desktop:createDistributable
~~~

The last command puts the executable and its bundled runtime under
[kotlin/desktop/build/compose/binaries/main/app](kotlin/desktop/build/compose/binaries/main/app).
Keep that folder together. On other platforms use ./gradlew in place of .\gradlew.bat.
The optional Android module uses SDK 36. The release workflow builds `:android:assembleRelease` and
signs it with the release key. The debug build command is
~~~
.\gradlew.bat -Pandroid :android:assembleDebug
~~~

**Matching the release**

Every question generator, game and the poker engine are ported from the C++ code. Given the same
seed they produce the same questions, answers, explanations, bot decisions and coach grades as the
native code; the tests in [kotlin/desktop/src/test](kotlin/desktop/src/test) check fingerprints of
each against the C++ output. The Kotlin app has its own study cards, notes and scores. Photos, text
highlights and existing backup imports are still exclusive to the earlier Qt app
(version 1.21.2 and before).

### Qt build (earlier releases)

The application uses Qt 6.8.3, CMake 3.21 or newer and JDK 17 or newer. Install Qt Quick,
Qt Quick Controls and Qt Qml. CMake downloads the checksum-pinned Kotlin 2.2.21 compiler on
the first build. For an offline build, set `KOTLIN_HOME` to an extracted compiler directory
containing `lib/kotlin-stdlib-js.klib`.

Kotlin/JS generates and scores all seven reasoning drills and 15 company mocks. Its seeded
random number generator, arithmetic templates and sequence rules run independently of Qt.
The same Kotlin module powers 80 in 8, Chain Arithmetic, Split Focus, Size Up, Tower and parts
of the attention and memory games. The app still uses Qt and C++ for screens, clocks, storage and other modes.
Java and Node.js are development tools only.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8/gcc_64
cmake --build build -j
ctest --test-dir build --output-on-failure
```

To build and test the Kotlin practice engine independently, install Node.js and run

```bash
cmake -S kotlin -B build-kotlin
cmake --build build-kotlin
ctest --test-dir build-kotlin --output-on-failure
```

The native core library and its tests build without Qt or Kotlin:

```bash
cmake -S . -B build -DQUANTPREP_BUILD_APP=OFF && cmake --build build -j && ctest --test-dir build
```

Contributors should read [AGENTS.md](AGENTS.md) before making changes.

<details>
<summary><b>More detail</b></summary>

### Adding questions

You can add questions in three ways:

1. **Bundled:** add them to `app/data/questions.json` before building.
2. **On the device:** tap **+ Add** in the Question Bank.
3. **Import:** paste JSON into **Import** in the Question Bank.

Only `question` is required. A minimal entry looks like this:

```json
{
  "version": 1,
  "questions": [
    {
      "question": "Two fair dice are rolled. What is the probability the sum is 7?",
      "answer": "1/6",
      "accept": ["one sixth"],
      "hint": "Count the ordered pairs.",
      "solution": "6 of the 36 equally likely outcomes sum to 7."
    }
  ]
}
```

Other fields are `id`, `category`, `difficulty` (`Easy`, `Medium` or `Hard`), `source`, `tags` and `value`. A bare
array of questions also works. Numeric answers match by value, so `1/6`, `0.167` and `16.7%` all count. Text answers
ignore case. Questions without an `answer` just show their solution.

### Deleting questions

Tap **Delete question**, or long-press a question in the list. Built-in questions you delete are hidden, and
**Restore deleted questions** brings them back.

### Data files

The files are `stats.json` (scores, including Daily Workout results), `review.json` (the mistake deck),
`questions.json` (your questions) and `progress.json` (progress, stars, notes and highlights). Poker data is in
`poker/`. Each file is saved as `<file>.bak`, and a file that cannot be read is kept as `<name>.unreadable-<date>.json`.
Backups leave out the `.bak` and `.unreadable-` copies.

### Screen sizes

- Phones use the whole screen. On desktop the window opens portrait-shaped and remembers its size and position.
- Desktop zoom runs from 80% to 150%. Auto follows the screen height. Use Ctrl + and Ctrl − to change it.
- Content stays clear of the status bar, gesture bar and notches.
- On tablets and wide windows, content is kept to a readable width and centred.

### Desktop keys

Type answers on the keyboard. Enter submits, Tab skips, Delete clears and Esc ends a round. Ctrl+1 to Ctrl+4
switch tabs and Ctrl+, opens Settings. Settings › Display › On-screen keypad brings back the number pads on a
touchscreen laptop.

### Background art

The night scene behind every page (golden temples on hills above water) is rendered offline by
`tools/render_scene.py` (needs numpy and Pillow) into small images in `app/images/`. The app only moves and fades
a few small images on top, so it stays smooth on slow phones. Settings › Reduce motion stills it.

### Android build

Install the Android SDK and NDK through Qt Creator or the Qt Maintenance Tool, then from the command line:

```bash
/path/to/Qt/6.8/android_arm64_v8a/bin/qt-cmake -S . -B build-android -DCMAKE_BUILD_TYPE=Release -DQT_HOST_PATH=/path/to/Qt/6.8/gcc_64 -DANDROID_SDK_ROOT=$ANDROID_SDK_ROOT -DANDROID_NDK_ROOT=$ANDROID_NDK_ROOT
cmake --build build-android --target apk
```

The APK is written under `build-android/app/android-build/`.

</details>
