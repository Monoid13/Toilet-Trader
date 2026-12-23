#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModulePoker()
{
    LearnModule m;
    m.id = "poker";
    m.title = "Poker";
    m.glyph = "♠";
    m.summary = "Texas Hold'em from the first deal to bluffing, with the odds worked out at every step.";

    m.lessons.push_back(Lesson{
        "poker-hands", "Hand rankings and the deal",
        "What beats what, and how often you are dealt the good stuff.", 6,
        {
            para("Your hand is the best five cards out of seven: your two hole cards and the five on the board. "
                 "You may use both hole cards, one or none."),
            bullets("Straight flush: five in a row of one suit\n"
                    "Four of a kind\n"
                    "Full house: three of one rank and two of another\n"
                    "Flush: five of one suit\n"
                    "Straight: five in a row\n"
                    "Three of a kind\n"
                    "Two pair\n"
                    "One pair\n"
                    "High card"),
            para("When two players have the same kind of hand, the higher ranks win, then the side cards "
                 "(kickers). Suits never break a tie: equal hands split the pot."),
            formula("Starting hands = C(52, 2) = 1,326"),
            tip("Each pair can be dealt 6 ways, each suited hand 4 ways and each offsuit hand 12 ways. Most poker "
                "sums start from 6, 4 and 12."),
        },
        {
            {"poker-hands-e1", "Dealt a pair", "What is the chance your two cards are a pair?",
             "Whatever the first card is, 3 of the 51 left match it.\n3/51 = 1/17 ≈ 5.9%.", "1/17"},
            {"poker-hands-e2", "Pocket aces", "How often are you dealt two aces?",
             "6 of the 1,326 starting hands are A-A.\n6/1,326 = 1/221, or about once every 221 hands.", "1/221"},
            {"poker-hands-e3", "Two of a suit", "What is the chance your two cards share a suit?",
             "12 of the 51 cards left match the first card's suit.\n12/51 = 4/17 ≈ 23.5%.", "4/17"},
            {"poker-hands-e4", "Kickers",
             "The board is A♦ 9♣ 6♠ 4♥ 2♣. You hold A♠ K♥ and they hold A♣ Q♠. Who wins?",
             "Both have a pair of aces. The side cards decide: yours are K, 9, 6 and theirs Q, 9, 6.\nThe king "
             "beats the queen.",
             "You, with the king kicker"},
        },
        {
            "Counting your hole cards twice: the board may already hold your best five, and then everyone left "
            "splits.",
            "Thinking a flush must use both hole cards. One is enough when four of the suit are on the board.",
        },
        {"poker", "likelihood"},
    });

    m.lessons.push_back(Lesson{
        "poker-flow", "How a hand is played",
        "Blinds, the four betting rounds, raising and side pots.", 7,
        {
            bullets("Blinds: the two players left of the dealer button post the small and big blind.\n"
                    "Preflop: two cards each, then betting, starting left of the big blind.\n"
                    "Flop: three shared cards, and a second round of betting.\n"
                    "Turn: a fourth card and more betting.\n"
                    "River: the last card and the last bets, then the showdown."),
            para("On your turn you check or bet if nobody has bet, or fold, call or raise if somebody has. After "
                 "the flop the first player left of the button acts first, so the button acts last."),
            heading("No limit, two rules"),
            bullets("A raise must be at least as big as the last bet or raise.\n"
                    "You can never lose more than you have on the table: if you can't cover a bet you are all-in "
                    "for the part you match, and the rest goes to a side pot."),
            tip("With two players the button posts the small blind. It acts first before the flop and last on every "
                "round after it."),
        },
        {
            {"poker-flow-e1", "The smallest re-raise",
             "Blinds are 1 and 2. A player raises to 6. What is the least you can re-raise to?",
             "The raise was 6 − 2 = 4 more than the big blind.\nYours must add at least 4: 6 + 4 = 10.", "10"},
            {"poker-flow-e2", "A side pot",
             "Three players go all-in with 20, 50 and 50 chips. How big are the main pot and the side pot?",
             "Everyone matches 20: 3 × 20 = 60 in the main pot, which all three can win.\nThe other two add 30 "
             "each: 60 in a side pot only they can win.",
             "Main 60, side 60"},
            {"poker-flow-e3", "What the winner nets",
             "In that hand the 20-chip player wins, and the better of the other two hands takes the side pot. What "
             "is each player's result?",
             "The short stack collects 60 for 20: +40.\nThe side-pot winner collects 60 for 50: +10.\nThe third "
             "player loses all 50.\nCheck: 40 + 10 − 50 = 0.",
             "+40, +10 and −50"},
        },
        {
            "Saying \"I call... and raise\". In a real game the first word binds you: it is a call.",
            "Expecting to win everything when you were all-in for less. You can only win what you matched from "
            "each player.",
        },
        {"poker"},
    });

    m.lessons.push_back(Lesson{
        "poker-position", "Position and starting hands",
        "Why the button plays twice as many hands, and how to count what others can hold.", 7,
        {
            para("Acting last is worth money: you see what everyone does before you decide, you can take a free "
                 "card, and you control the size of the pot. So play few hands from the early seats and many from "
                 "the button."),
            bullets("Early seats: big pairs, A-K, A-Q and strong suited cards.\n"
                    "Middle seats: add smaller pairs and suited connectors.\n"
                    "Button: almost any pair, ace, or two good connected cards when everyone has folded."),
            para("When you are first in, raise rather than call. A raise can win the blinds at once and takes the "
                 "lead in the hand."),
            heading("Blockers"),
            para("Cards you can see are cards they can't have. Holding one ace leaves three, so A-A drops from "
                 "C(4, 2) = 6 ways to C(3, 2) = 3."),
        },
        {
            {"poker-position-e1", "Ace-king or a pair?",
             "A player shows only A-K or a pair of queens. Before you look at your cards, which is likelier?",
             "A-K can be dealt 4 × 4 = 16 ways, Q-Q only C(4, 2) = 6 ways.\n16 out of 22 ≈ 73%.", "A-K, 73%"},
            {"poker-position-e2", "With a blocker",
             "Now you hold A♠ 5♠. Of A-K and Q-Q, how likely is A-K?",
             "Three aces are left: 3 × 4 = 12 ways for A-K. Q-Q still has 6.\n12/18 = 2/3.", "2/3"},
            {"poker-position-e3", "Stealing the blinds",
             "Blinds are 1 and 2. You raise to 5 on the button. How often must both blinds fold for the raise to "
             "break even without a good hand?",
             "You risk 5 to win 3.\nBreak-even = 5/(5 + 3) = 62.5%.\nCards that sometimes win when called need "
             "fewer folds.",
             "62.5%"},
        },
        {
            "Playing any ace. A-7 against a raise is often beaten by a bigger ace, and you find out expensively.",
            "Calling because a hand is \"suited\". Being suited adds only about 3% to your chance of winning.",
        },
        {"poker"},
    });

    m.lessons.push_back(Lesson{
        "poker-odds", "Pot odds",
        "The price of a call, turned into the chance you need.", 6,
        {
            formula("Chance needed = call ÷ (pot after you call)"),
            para("The pot after you call holds what was there, their bet and your call. If you win more often than "
                 "that fraction, calling makes money, whatever happens this time."),
            bullets("Bet of a third of the pot: you need 20%\n"
                    "Half the pot: 25%\n"
                    "Two thirds: about 29%\n"
                    "The whole pot: 33%\n"
                    "Twice the pot: 40%"),
            tip("Chips you put in earlier are gone. Only the pot as it stands and the price now matter: the same "
                "sunk-cost rule as in trading."),
        },
        {
            {"poker-odds-e1", "Half pot", "The pot is 40 and they bet 20. How often must you win to call?",
             "After your call the pot is 40 + 20 + 20 = 80.\n20/80 = 25%.", "25%"},
            {"poker-odds-e2", "Pot-sized", "The pot is 60 and they bet 60. What chance do you need?",
             "60/(60 + 60 + 60) = 1/3.", "1/3"},
            {"poker-odds-e3", "The value of a call",
             "The pot is 40, they bet 20, and you win 35% of the time. What is calling worth?",
             "Win 35% of the 80-chip pot: 28. Pay 20.\n28 − 20 = +8 chips.", "+8 chips"},
            {"poker-odds-e4", "Another caller",
             "The pot is 40, one player bets 20 and another calls. What chance do you need now?",
             "The pot after your call is 40 + 20 + 20 + 20 = 100.\n20/100 = 20%. The price is better, but you "
             "must now beat two hands.",
             "20%"},
        },
        {
            "Leaving your own call out of the total: 20 into 60 is 25%, not 33%.",
            "Using river odds on the flop: with cards to come you may face another bet before you see them all.",
        },
        {"poker", "probability"},
    });

    m.lessons.push_back(Lesson{
        "poker-outs", "Counting outs",
        "From the cards that help you to the chance you get there.", 7,
        {
            para("An out is an unseen card that gives you the winning hand. On the flop 47 cards are unseen, on the "
                 "turn 46."),
            bullets("Flush draw: 9 outs\n"
                    "Open-ended straight draw: 8 outs\n"
                    "Flush draw and open-ended: 15 outs\n"
                    "Two overcards: 6 outs\n"
                    "Gutshot (one rank fills it): 4 outs\n"
                    "A pair to three of a kind: 2 outs"),
            formula("One card to come: outs ÷ 47 (or 46)"),
            formula("Two to come: 1 − (47 − outs)(46 − outs) ÷ (47 × 46)"),
            tip("Rule of 2 and 4: about 2% an out for the next card, or 4% an out for the turn and river together. "
                "It runs a little high above eight outs."),
        },
        {
            {"poker-outs-e1", "A flush draw",
             "You have four hearts after the flop. What is the chance of a fifth by the river?",
             "Miss both: 38/47 × 37/46 = 65.0%.\nHit at least once: 35.0%. The rule of 4 says 9 × 4 = 36%.", "35.0%"},
            {"poker-outs-e2", "An open-ended straight",
             "You hold 9-8 on a flop of 10-7-2 with no flush draw. How often do you make a straight by the river?",
             "Four jacks and four sixes: 8 outs.\nMiss both: 39/47 × 38/46 = 68.5%, so you hit 31.5% of the time.",
             "31.5%"},
            {"poker-outs-e3", "Don't count twice",
             "You hold 9♥ 8♥ on 10♥ 7♥ 2♣. How many cards give you a straight or a flush?",
             "9 hearts, plus 8 cards for the straight, but J♥ and 6♥ are in both lists.\n9 + 8 − 2 = 15.",
             "15 outs"},
            {"poker-outs-e4", "Flopping a set",
             "You hold a pair. What is the chance the flop brings at least one more of your rank?",
             "No help: C(48, 3)/C(50, 3) = 48 × 47 × 46/(50 × 49 × 48) = 88.2%.\nSo 11.8%, about 1 in 8.5.",
             "11.8%"},
        },
        {
            "Counting cards that also help them: your straight card is no use if it puts a fourth heart out.",
            "Using the rule of 4 to call one bet when another is coming on the turn. Use 2% an out instead.",
        },
        {"poker", "counting"},
    });

    m.lessons.push_back(Lesson{
        "poker-equity", "Equity: who is ahead, and by how much",
        "Your share of the pot if all the cards were turned over now.", 6,
        {
            para("Equity is your chance of winning plus half your chance of a tie. Before the flop, the shape of the "
                 "match-up tells you most of it:"),
            bullets("Bigger pair against smaller pair: about 80 to 20\n"
                    "Pair against two higher cards: about 55 to 45\n"
                    "Pair against one higher card: about 70 to 30\n"
                    "Same high card, better kicker: about 70 to 30\n"
                    "Two higher cards against two lower: about 63 to 37"),
            para("On the flop, equities swing. A big draw is often the favourite over a made pair, which is why "
                 "strong draws can raise."),
            formula("Expected share = equity × pot"),
        },
        {
            {"poker-equity-e1", "Pair against a flush draw",
             "The board is Q♠ 7♠ 2♦. You have Q♥ J♥ and they turn over A♠ 5♠. What is your equity?",
             "They have 9 spades and 3 aces to catch you, though you can improve too and beat an ace.\nOver all 990 "
             "turn and river pairs your share is 54.1%.",
             "54.1%"},
            {"poker-equity-e2", "The draw that is ahead",
             "The board is 10♥ 7♥ 2♣. You hold 9♥ 8♥ against A♠ 10♠. Who is the favourite?",
             "You have 15 outs twice. Over all 990 turn and river pairs your share is 56.8%, with only nine-high now.",
             "You, 56.8%"},
            {"poker-equity-e3", "All-in for less",
             "You have 40% equity in a 200-chip pot that cost you 70 to call. What did the call earn on average?",
             "Your share is 0.4 × 200 = 80. It cost 70.\n80 − 70 = +10.", "+10 chips"},
        },
        {
            "Judging a call by the result. You can play a 60% shot perfectly and lose it four times in ten.",
            "Comparing with one hand they might hold. Average over everything they would play this way.",
        },
        {"poker", "intervals"},
    });

    m.lessons.push_back(Lesson{
        "poker-bluff", "Bluffing and fold equity",
        "How often a bluff must work, and how often to call one.", 8,
        {
            formula("A bluff of B into a pot of P breaks even at B ÷ (P + B) folds"),
            bullets("Half the pot: 33% of the time\n"
                    "The whole pot: 50%\n"
                    "Twice the pot: 67%"),
            formula("Defend at least P ÷ (P + B) of your hands"),
            para("If you fold more often than that, any two cards can bluff you at a profit."),
            heading("Balance on the river"),
            para("A caller of a bet B into P needs B ÷ (P + 2B). If that is exactly the share of your bets that are "
                 "bluffs, they can't gain by calling or by folding. For a pot-sized bet it is one third: two value "
                 "hands for each bluff."),
            tip("Balance protects you from good players. Against someone who never folds, don't bluff at all: bet "
                "your good hands bigger."),
        },
        {
            {"poker-bluff-e1", "Will it work often enough?",
             "The pot is 90. You bluff 60 with no chance of winning if called. How often must they fold?",
             "60/(90 + 60) = 40%.", "40%"},
            {"poker-bluff-e2", "A semi-bluff",
             "The pot is 100. You bet 60 with a draw. They fold 40% of the time; if called you win 30% and there is "
             "no more betting. What is the bet worth?",
             "They fold: 0.4 × 100 = 40.\nThey call: 0.6 × (0.3 × 220 − 60) = 0.6 × 6 = 3.6.\nTotal 43.6 chips.",
             "+43.6 chips"},
            {"poker-bluff-e3", "Picking your bluffs",
             "You bet the pot on the river with 12 combinations of strong hands. How many bluffs make a caller "
             "indifferent?",
             "Bluffs should be 1/3 of all your bets, so half as many as the strong hands.\n12 ÷ 2 = 6, and "
             "6/18 = 1/3.",
             "6 combinations"},
            {"poker-bluff-e4", "How much to defend",
             "They bet 50 into 100. What share of your hands must you keep to stop any bluff from profiting?",
             "100/(100 + 50) = 2/3.", "2/3"},
        },
        {
            "Bluffing because you missed. Bluff because the story you have told fits a strong hand they can fold to.",
            "Mixing up the two fractions: the bluffer needs B/(P + B), the caller B/(P + 2B).",
        },
        {"poker", "betting"},
    });

    m.lessons.push_back(Lesson{
        "poker-ranges", "Reading hands with Bayes",
        "Put opponents on a range, and narrow it with every bet.", 8,
        {
            para("You rarely know what someone has. You can list the hands they would play this way, count the "
                 "combinations of each, and update as they act. That is Bayes' rule with cards."),
            formula("New weight = combinations × chance they would act like this with it"),
            bullets("Start wide: which hands would they enter with from that seat?\n"
                    "On each street, weigh each group by how often it would take the action you saw.\n"
                    "Remove combinations that use cards you can see.\n"
                    "Compare the share you beat with the price you are offered."),
            tip("A small bet from a player who always bets big with good hands tells you more than your cards do."),
        },
        {
            {"poker-ranges-e1", "Value or bluff?",
             "On the river they bet the pot. You think it is 12 combinations of hands that beat you or 9 missed "
             "draws. Call?",
             "You win 9 times in 21 = 42.9%.\nA pot-sized bet needs 33.3%.", "Yes: 42.9% beats 33.3%"},
            {"poker-ranges-e2", "Loose or tight?",
             "Half the players here raise 30% of hands, the other half 10%. A stranger raises the first hand. How "
             "likely are they a loose player?",
             "Weights: 0.5 × 30% against 0.5 × 10%, so 3 to 1.\n3/4 = 75%.", "75%"},
            {"poker-ranges-e3", "How often they bet it",
             "They have either a set (3 combinations, which always bets) or a missed draw (12 combinations, which "
             "bets one time in four). They bet. What is the chance of the set?",
             "Set: 3 × 1 = 3. Draw: 12 × 1/4 = 3.\n3/6 = 50%.", "50%"},
            {"poker-ranges-e4", "Your card changes theirs",
             "The board is K♠ 8♦ 3♣. How many ways can they hold a set if you have K♥ 9♥?",
             "K-K: the two kings left make 1 way.\n8-8: C(3, 2) = 3 ways. 3-3: 3 ways.\nTotal 7, down from 9.",
             "7 ways"},
        },
        {
            "Putting them on one hand. \"I knew you had ace-king\" is luck: act on the whole range.",
            "Forgetting that weak hands are far more common than strong ones. A bluff from many combinations can "
            "outweigh a sure bet from a few.",
        },
        {"poker", "probability"},
    });

    m.lessons.push_back(Lesson{
        "poker-variance", "Stacks, implied odds and luck",
        "Bets still to come, and how long luck can hide a good player.", 8,
        {
            para("Implied odds count what you expect to win later as well as the pot now. They make cheap calls with "
                 "small pairs and hidden straights right when stacks are deep, and wrong when they are short."),
            formula("Stack-to-pot ratio = smaller stack ÷ pot on the flop"),
            bullets("Below 3: top pair is happy to go all-in.\n"
                    "Above 10: you want two pair or better for your whole stack."),
            heading("Luck"),
            para("Results after n hands spread out like √n, while your edge grows like n. With a normal win rate it "
                 "takes tens of thousands of hands for skill to show, so judge your decisions, not your last "
                 "session."),
            formula("Over N lots of 100 hands: mean = N × rate, SD = √N × SD per 100"),
        },
        {
            {"poker-variance-e1", "Is the gutshot a call?",
             "On the flop you have 4 outs and face a bet of 10 into 20. Only the turn matters. How much more must you "
             "win later, on average, when you hit?",
             "You hit 4 times in 47 and miss 43. Break even: 4 × (30 + X) = 43 × 10.\nX = 430/4 − 30 = 77.5.",
             "77.5 chips"},
            {"poker-variance-e2", "A winner's losing run",
             "You win 5 big blinds per 100 hands with a standard deviation of 90 per 100. What is the chance you are "
             "behind after 10,000 hands?",
             "100 lots: mean 500, SD √100 × 90 = 900.\nz = −500/900 = −0.56, so about 29%.", "About 29%"},
            {"poker-variance-e3", "How long to be sure?",
             "How many hands until that player's average result is two standard deviations above zero?",
             "Need 5N = 2 × 90 × √N, so √N = 36 and N = 1,296 lots of 100.\nThat is about 130,000 hands.",
             "About 130,000 hands"},
        },
        {
            "Paying for implied odds against a stack too short to pay you.",
            "Playing above your bankroll. Even a good player should have 20 or more buy-ins for the stakes.",
        },
        {"poker", "betting"},
    });

    return m;
}

}  // namespace qp
