#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <optional>
#include <random>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#ifdef _MSC_VER
#pragma warning(disable : 5045)
#endif

constexpr int kMaxRounds = 23;
constexpr std::size_t kWarCardCount = 4;
constexpr std::size_t kPlayerCount = 2;
constexpr std::size_t kTiedRoundPileSize = 2;
constexpr int kFirstRoundNumber = 1;

enum class Suit : std::size_t { Clubs, Diamonds, Hearts, Spades, Count };
enum class Rank : std::size_t { Two, Three, Four, Five, Six, Seven, Eight, Nine, Ten, Jack, Queen, King, Ace, Count };
enum class Winner : std::size_t { Player, Computer, Count };

constexpr std::array<std::string_view, static_cast<std::size_t>(Rank::Count)> kRankNames = {{"2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"}};
constexpr std::array<std::string_view, static_cast<std::size_t>(Winner::Count)> kVictoryPhrases = {{"You win", "Computer wins"}};
constexpr std::size_t kDeckSize = static_cast<std::size_t>(Suit::Count) * static_cast<std::size_t>(Rank::Count);

std::mt19937& GetRandomGenerator() {
    static std::mt19937 generator(std::random_device{}());
    return generator;
}

constexpr std::string_view GetVictoryPhrase(Winner winner) {
    return kVictoryPhrases[static_cast<std::size_t>(winner)];
}

class Card {
public:

    constexpr Card(Rank r, Suit s) : rank_(r), suit_(s) {}
    constexpr bool Outranks(const Card& other) const { return rank_ > other.rank_; }
    constexpr bool TiesWith(const Card& other) const { return rank_ == other.rank_; }

    void PrintRank(std::ostream& output) const {
        output << kRankNames[static_cast<std::size_t>(rank_)];
    }

private:
    Rank rank_;
    Suit suit_; 
};

using OptionalCard = std::optional<Card>;

std::ostream& operator<<(std::ostream& output, const OptionalCard& card) {
    if (!card) {
        return output << "no card";
    }
    card->PrintRank(output);
    return output;
}

class Hand {
public:
    Hand() = default;

    explicit Hand(std::vector<Card> cards) : cards_(std::move(cards)) {}

    bool IsEmpty() const { return cards_.empty(); }
    std::size_t Size() const { return cards_.size(); }

    Card DrawTopCard() {
        assert(!cards_.empty() && "Cannot draw from an empty hand");
        const Card topCard = cards_.back();
        cards_.pop_back();
        return topCard;
    }

    OptionalCard RevealWarCards(std::vector<Card>& pile) {
        OptionalCard faceUpCard;
        std::size_t remaining = std::min(kWarCardCount, cards_.size());
        for (; remaining > 0; --remaining) {
            faceUpCard = DrawTopCard();
            pile.push_back(*faceUpCard);
        }
        return faceUpCard;
    }

    void AddToBottom(const std::vector<Card>& pile) {
        cards_.insert(cards_.begin(), pile.begin(), pile.end());
    }

private:
    std::vector<Card> cards_;
};

class Deck {
public:
    Deck() {
        cards_.reserve(kDeckSize);
        for (std::size_t suit = 0; suit < static_cast<std::size_t>(Suit::Count); ++suit) {
            for (std::size_t rank = 0; rank < static_cast<std::size_t>(Rank::Count); ++rank) {
                cards_.emplace_back(static_cast<Rank>(rank), static_cast<Suit>(suit));
            }
        }
    }

    void Shuffle() {
        std::shuffle(cards_.begin(), cards_.end(), GetRandomGenerator());
    }

    std::pair<Hand, Hand> Deal() const {
        assert(cards_.size() == kDeckSize && "Deck must be full before dealing");
        
        auto splitPoint = cards_.begin() + static_cast<std::ptrdiff_t>(cards_.size() / kPlayerCount);
        
        Hand playerHand(std::vector<Card>(cards_.begin(), splitPoint));
        Hand computerHand(std::vector<Card>(splitPoint, cards_.end()));
        
        return {std::move(playerHand), std::move(computerHand)};
    }

private:
    std::vector<Card> cards_;
};

class WarGame {
public:
    WarGame() {
        Deck deck;
        deck.Shuffle();
        std::tie(playerHand_, computerHand_) = deck.Deal();
        std::cout << "Deck shuffled. " << playerHand_.Size() << " cards dealt to each. Let's play!\n";
    }

    void Play() {
        int roundsPlayed = 0;
        while (!playerHand_.IsEmpty() && !computerHand_.IsEmpty() && roundsPlayed < kMaxRounds) {
            PlayRound(++roundsPlayed);
        }
        DisplayResults();
    }

private:
    Hand playerHand_;
    Hand computerHand_;

    Winner ResolveWar(std::vector<Card>& pile) {
        assert(pile.size() >= kTiedRoundPileSize && "A war follows a tied round, so the pile holds the tied cards");
        
        while (true) {
            const OptionalCard playerFaceUp = playerHand_.RevealWarCards(pile);
            const OptionalCard computerFaceUp = computerHand_.RevealWarCards(pile);
            
            std::cout << "War cards played. You drew " << playerFaceUp << ". Computer drew " << computerFaceUp << ". ";

            if (!playerFaceUp || !computerFaceUp) {
                const bool playerWins = playerFaceUp || (!computerFaceUp && std::bernoulli_distribution()(GetRandomGenerator()));
                return playerWins ? Winner::Player : Winner::Computer;
            }

            if (!playerFaceUp->TiesWith(*computerFaceUp)) {
                return playerFaceUp->Outranks(*computerFaceUp) ? Winner::Player : Winner::Computer;
            }
            std::cout << "Another tie, WAR again!\n";
        }
    }

    void PlayRound(int roundNumber) {
        assert(!playerHand_.IsEmpty() && !computerHand_.IsEmpty() && "Both sides need a card to play a round");
        assert(roundNumber >= kFirstRoundNumber && "Round numbers start at the first round number");

        const Card playerCard = playerHand_.DrawTopCard();
        const Card computerCard = computerHand_.DrawTopCard();
        std::vector<Card> pile = {playerCard, computerCard};

        std::cout << "Round " << roundNumber << ": You drew " << OptionalCard(playerCard) << ". Computer drew " << OptionalCard(computerCard) << ". ";

        Winner roundWinner = playerCard.Outranks(computerCard) ? Winner::Player : Winner::Computer;

        if (playerCard.TiesWith(computerCard)) {
            std::cout << "WAR!\n";
            roundWinner = ResolveWar(pile);
            std::cout << GetVictoryPhrase(roundWinner) << " the war!\n";
        } else {
            std::cout << GetVictoryPhrase(roundWinner) << " the round.\n";
        }

        Hand& winnerHand = (roundWinner == Winner::Player) ? playerHand_ : computerHand_;
        winnerHand.AddToBottom(pile);
    }

    void DisplayResults() const {
        assert(playerHand_.Size() + computerHand_.Size() == kDeckSize && "No cards may be lost or created during play");
        
        std::cout << "Game complete. Final results:\nYour cards: " << playerHand_.Size() 
                  << "\nComputer cards: " << computerHand_.Size() << '\n';

        if (playerHand_.Size() == computerHand_.Size()) {
            std::cout << "It's a draw!\n";
            return;
        }

        const Winner overallWinner = playerHand_.Size() > computerHand_.Size() ? Winner::Player : Winner::Computer;
        std::cout << GetVictoryPhrase(overallWinner) << "!\n";
    }
};

int main() {
    WarGame game;
    game.Play();
    return 0;
}
