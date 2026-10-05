#include <algorithm>    // std::shuffle, std::min
#include <array>        // std::array
#include <cassert>      // assert
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <iostream>     // std::cout
#include <optional>     // std::optional
#include <random>       // std::mt19937
#include <string_view>  // std::string_view
#include <vector>       // std::vector

#ifdef _MSC_VER
#pragma warning(disable : 5045) // Informational unless /Qspectre is enabled
#endif

// Maximum number of rounds and war card count
constexpr int kMaxRounds = 23;
constexpr std::size_t kWarCardCount = 4; // Cards each side commits to a war; the last is face up
constexpr std::size_t kPlayerCount = 2;
constexpr std::size_t kTiedRoundPileSize = 2; // The number of cards in the pile that indicates a tied round
constexpr int kFirstRoundNumber = 1;

// Enumerations for suits, ranks, and winners (Explicitly typed to std::size_t to eliminate conversion and alignment diagnostics)
enum class Suit : std::size_t { Clubs, Diamonds, Hearts, Spades, Count };
enum class Rank : std::size_t { Two, Three, Four, Five, Six, Seven, Eight, Nine, Ten, Jack, Queen, King, Ace, Count };
enum class Winner : std::size_t { Player, Computer, Count };

// Names for ranks and the phrase announcing each winner
constexpr std::array<std::string_view, static_cast<std::size_t>(Rank::Count)> kRankNames = {{"2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"}};
constexpr std::array<std::string_view, static_cast<std::size_t>(Winner::Count)> kVictoryPhrases = {{"You win", "Computer wins"}};
constexpr std::size_t kDeckSize = static_cast<std::size_t>(Suit::Count) * static_cast<std::size_t>(Rank::Count);

// Represents a playing card with a rank and suit
struct Card
{
    Rank rank;
    Suit suit;
};

// A hand is a collection of cards, and an optional card represents a card that may or may not be present
using Hand = std::vector<Card>;
using OptionalCard = std::optional<Card>;

// Uses the overloaded output stream operator to print an optional card's rank
std::ostream& operator<<(std::ostream& output, const OptionalCard& card)
{
    if (!card)
    {
        return output << "no card";
    }
    return output << kRankNames[static_cast<std::size_t>(card->rank)]; // Print the rank of the card
}

// Returns the phrase announcing the winner, such as "You win"
std::string_view GetVictoryPhrase(Winner winner)
{
    return kVictoryPhrases[static_cast<std::size_t>(winner)];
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
        std::cout << "War cards played. You drew " << playerFaceUp << ". Computer drew " << computerFaceUp << ". ";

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
        std::cout << "Another tie, WAR again!\n";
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
    std::cout << "Round " << roundNumber << ": You drew " << OptionalCard(playerCard) << ". Computer drew "
              << OptionalCard(computerCard) << ". ";

    Winner roundWinner = playerCard.rank > computerCard.rank ? Winner::Player : Winner::Computer;
    if (playerCard.rank == computerCard.rank)
    {
        std::cout << "WAR!\n";
        roundWinner = ResolveWar(playerHand, computerHand, pile);
        std::cout << GetVictoryPhrase(roundWinner) << " the war!\n";
    }
    else
    {
        std::cout << GetVictoryPhrase(roundWinner) << " the round.\n";
    }

    // Won cards go to the bottom of the winner's hand (the front of the vector)
    Hand& winnerHand = roundWinner == Winner::Player ? playerHand : computerHand;
    winnerHand.insert(winnerHand.begin(), pile.begin(), pile.end());
}

// Displays each side's final card count and the overall winner
void DisplayResults(const Hand& playerHand, const Hand& computerHand)
{
    assert(playerHand.size() + computerHand.size() == kDeckSize && "No cards may be lost or created during play"); // Ensures every card is still in one of the two hands

    std::cout << "Game complete. Final results:\nYour cards: " << playerHand.size()
              << "\nComputer cards: " << computerHand.size() << '\n';

    if (playerHand.size() == computerHand.size())
    {
        std::cout << "It's a draw!\n";
        return;
    }
    const Winner overallWinner = playerHand.size() > computerHand.size() ? Winner::Player : Winner::Computer;
    std::cout << GetVictoryPhrase(overallWinner) << "!\n"; // Shows the final winner of the game
}

// Builds an ordered deck with one card for every rank and suit combination
std::vector<Card> BuildDeck()
{
    std::vector<Card> deck;
    for (std::size_t suit = 0; suit < static_cast<std::size_t>(Suit::Count); ++suit)
    {
        for (std::size_t rank = 0; rank < static_cast<std::size_t>(Rank::Count); ++rank)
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
    std::cout << "Deck shuffled. " << playerHand.size() << " cards dealt to each. Let's play!\n";

    int roundsPlayed = 0;
    while (!playerHand.empty() && !computerHand.empty() && roundsPlayed < kMaxRounds)
    {
        PlayRound(playerHand, computerHand, ++roundsPlayed);
    }

    DisplayResults(playerHand, computerHand);
    return 0;
}