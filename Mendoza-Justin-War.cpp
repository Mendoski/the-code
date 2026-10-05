#include <algorithm>    // std::shuffle, std::min
#include <array>        // std::array
#include <cassert>      // assert
#include <iostream>     // std::cout
#include <optional>     // std::optional
#include <random>       // std::mt19937
#include <string_view>  // std::string_view
#include <vector>       // std::vector

// Maximum number of rounds and war card count
constexpr int kMaxRounds = 555;
constexpr std::size_t kWarCardCount = 4; // Cards each side commits to a war; the last is face up
constexpr std::size_t kPlayerCount = 2;
constexpr std::size_t kTiedRoundPileSize = 2; // The number of cards in the pile that indicates a tied round
constexpr int kFirstRoundNumber = 1;

// Enumerations for suits, ranks, and winners
enum class Suit { Clubs, Diamonds, Hearts, Spades, Count };
enum class Rank { Two, Three, Four, Five, Six, Seven, Eight, Nine, Ten, Jack, Queen, King, Ace, Count };
enum class Winner { Player, Computer, Count };

// Names for suits, ranks, and winners
constexpr std::array<std::string_view, static_cast<std::size_t>(Suit::Count)> kSuitNames = {{"Clubs", "Diamonds", "Hearts", "Spades"}};
constexpr std::array<std::string_view, static_cast<std::size_t>(Rank::Count)> kRankNames = {{"2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"}};
constexpr std::array<std::string_view, static_cast<std::size_t>(Winner::Count)> kWinnerNames = {{"Player", "Computer"}};

// Represents a playing card with a rank and suit
struct Card
{
    Rank rank;
    Suit suit;
};

// A hand is a collection of cards, and an optional card represents a card that may or may not be present
using Hand = std::vector<Card>;
using OptionalCard = std::optional<Card>;

// Overloads the output stream operator to print an optional card, showing "(no cards)" if it is empty
std::ostream& operator<<(std::ostream& output, const OptionalCard& card)
{
    if (!card)
    {
        return output << "(no cards)";
    }
    return output << kRankNames[static_cast<std::size_t>(card->rank)] << " of "
                  << kSuitNames[static_cast<std::size_t>(card->suit)];
}

// Returns the name of the winner as a string view
std::string_view GetWinnerName(Winner winner)
{
    return kWinnerNames[static_cast<std::size_t>(winner)];
}

// Returns a reference to the random number generator used throughout the game
std::mt19937& GetRandomGenerator()
{
    static std::mt19937 generator(std::random_device{}());
    return generator;
}

// Draws the top card from a hand, removing it from the hand and returning it
Card DrawTopCard(Hand& hand)
{
    assert(!hand.empty() && "Cannot draw from an empty hand"); // Ensures there is at least one card to draw from the hand
    const Card topCard = hand.back();
    hand.pop_back();
    return topCard;
}

// Moves up to kWarCardCount cards into the pile and returns the last one (the face up card)
// A short hand reveals what it has left; an empty hand reveals nothing
// The pile accumulates the cards played during the war
OptionalCard RevealWarCards(Hand& hand, Hand& pile)
{
    OptionalCard faceUpCard;
    for (std::size_t remaining = std::min(kWarCardCount, hand.size()); remaining > 0; --remaining)
    {
        faceUpCard = DrawTopCard(hand);
        pile.push_back(*faceUpCard);
    }
    return faceUpCard;
}

// Resolves a war by repeatedly revealing war cards until one side wins. A side that cannot reveal a card loses
Winner ResolveWar(Hand& playerHand, Hand& computerHand, Hand& pile)
{
    assert(pile.size() >= kTiedRoundPileSize && "A war follows a tied round, so the pile holds the tied cards"); // Ensures there are enough cards in the pile to start a war

    while (true)
    {
        const OptionalCard playerFaceUp = RevealWarCards(playerHand, pile);
        const OptionalCard computerFaceUp = RevealWarCards(computerHand, pile);
        std::cout << "  WAR! Face up: Player " << playerFaceUp << " vs Computer " << computerFaceUp << '\n';

        if (!playerFaceUp || !computerFaceUp)
        {
            // If either side cannot reveal a card, the other side wins by default (or randomly if both cannot)
            const bool playerWins = playerFaceUp || (!computerFaceUp && std::bernoulli_distribution()(GetRandomGenerator()));
            return playerWins ? Winner::Player : Winner::Computer;
        }
        if (playerFaceUp->rank != computerFaceUp->rank)
        {
            return playerFaceUp->rank > computerFaceUp->rank ? Winner::Player : Winner::Computer;
        }
    }
}

// Plays one round of the game, including handling wars if necessary. The winner takes all cards in the pile
void PlayRound(Hand& playerHand, Hand& computerHand, int roundNumber)
{
    assert(!playerHand.empty() && !computerHand.empty() && "Both sides need a card to play a round"); // Ensures both players have at least one card to play the round
    assert(roundNumber >= kFirstRoundNumber && "Round numbers start at the first round number"); // Ensures the round number is valid

    const Card playerCard = DrawTopCard(playerHand);
    const Card computerCard = DrawTopCard(computerHand);
    Hand pile = {playerCard, computerCard};
    std::cout << "Round " << roundNumber << ": Player " << OptionalCard(playerCard) << " vs Computer "
              << OptionalCard(computerCard) << '\n';

    Winner roundWinner = playerCard.rank > computerCard.rank ? Winner::Player : Winner::Computer;
    if (playerCard.rank == computerCard.rank)
    {
        roundWinner = ResolveWar(playerHand, computerHand, pile);
    }

    // Won cards go to the bottom of the winner's hand (the front of the vector)
    Hand& winnerHand = roundWinner == Winner::Player ? playerHand : computerHand;
    winnerHand.insert(winnerHand.begin(), pile.begin(), pile.end());
    std::cout << "  " << GetWinnerName(roundWinner) << " wins " << pile.size() << " cards. (Player "
              << playerHand.size() << ", Computer " << computerHand.size() << ")\n"; // Shows the result of the round
}

// Displays the final results of the game, including the number of rounds played and the winner
void DisplayResults(const Hand& playerHand, const Hand& computerHand, int roundsPlayed)
{
    assert(roundsPlayed >= 0 && roundsPlayed <= kMaxRounds && "Rounds played must be within the round limit"); // Ensures the number of rounds played is within the allowed limit

    std::cout << "\nFinal results\nRounds played : " << roundsPlayed
              << "\nPlayer cards  : " << playerHand.size()
              << "\nComputer cards: " << computerHand.size() << '\n';

    if (playerHand.size() == computerHand.size())
    {
        std::cout << "The game is a draw.\n";
        return;
    }
    const Winner overallWinner = playerHand.size() > computerHand.size() ? Winner::Player : Winner::Computer;
    std::cout << GetWinnerName(overallWinner) << " wins the game!\n"; // Shows the final winner of the game
}

// Builds an ordered deck with one card for every rank and suit combination
std::vector<Card> BuildDeck()
{
    std::vector<Card> deck;
    for (int suit = 0; suit < static_cast<int>(Suit::Count); ++suit)
    {
        for (int rank = 0; rank < static_cast<int>(Rank::Count); ++rank)
        {
            deck.push_back({static_cast<Rank>(rank), static_cast<Suit>(suit)});
        }
    }
    return deck;
}

// Entry point of the program, sets up the game and manages the main game loop
int main()
{
    std::vector<Card> deck = BuildDeck();
    std::shuffle(deck.begin(), deck.end(), GetRandomGenerator());

    // The deck is shuffled, so each side simply gets half of it
    const auto dealSplitPoint = deck.begin() + static_cast<std::ptrdiff_t>(deck.size() / kPlayerCount);
    Hand playerHand(deck.begin(), dealSplitPoint);
    Hand computerHand(dealSplitPoint, deck.end());

    int roundsPlayed = 0;
    while (!playerHand.empty() && !computerHand.empty() && roundsPlayed < kMaxRounds)
    {
        PlayRound(playerHand, computerHand, ++roundsPlayed);
    }

    DisplayResults(playerHand, computerHand, roundsPlayed);
    return 0;
}