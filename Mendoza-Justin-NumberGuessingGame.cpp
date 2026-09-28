#include <algorithm> // Required for std::min
#include <cctype>    // Required for std::tolower
#include <cstdlib>   // Required for std::exit
#include <iomanip>   // Required for std::setw and std::setprecision
#include <iostream>  // Required for standard input/output streams
#include <limits>    // Required for std::numeric_limits
#include <random>    // Required for modern random number generation tools

// Game configuration constants defining the valid number range and maximum attempts per round
constexpr int kMinimumNumber = 1;
constexpr int kMaximumNumber = 100;
constexpr int kMaxAttempts = 10;

// Classifies a guess relative to the target number
enum class GuessResult
{
    TooLow,
    TooHigh,
    Correct
};

// Structure to encapsulate and manage game session statistics
struct GameStats
{
    int totalGamesPlayed = 0;
    int totalWins = 0;
    int totalAttempts = 0;
    int bestGameAttempts = std::numeric_limits<int>::max(); // Initialized to the maximum possible integer value so any actual score will be lower and overwrite it
};

// Generates a random target number within the configured bounds
int GenerateTargetNumber()
{
    // Static objects ensure initialization happens exactly once, preserving the generator state across calls
    static std::random_device randomDevice; 
    static std::mt19937 generator(randomDevice()); 
    std::uniform_int_distribution<int> numberDistribution(kMinimumNumber, kMaximumNumber); // Distribution object to map generator output to the desired range
    
    return numberDistribution(generator); 
}

// Determines the result of a guess relative to the target number
GuessResult ClassifyGuess(int guess, int answer)
{
    if (guess < answer)
    {
        return GuessResult::TooLow;
    }
    if (guess > answer)
    {
        return GuessResult::TooHigh;
    }
    return GuessResult::Correct;
}

// This function repeatedly prompts the user for a guess until a valid integer within the allowed range is provided
int GetValidGuess()
{
    int guess = 0;
    
    // Continuous loop until the user provides a completely valid input
    while (true)
    {
        std::cout << "Enter your guess (" << kMinimumNumber << " to " << kMaximumNumber << "): ";
        
        // Attempt to read an integer from standard input
        if (!(std::cin >> guess))
        {
            // Clear the input stream and handle EOF condition
            if (std::cin.eof())
            {
                std::exit(0);
            }
            
            std::cout << "\nInvalid input. I need numbers to play the game!\n";
            std::cin.clear(); // Clear the error flags to allow further input attempts
            
            // Ignore the rest of the line to remove any leftover invalid input
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        // Validate that the guess falls within the allowed range
        if (guess < kMinimumNumber || guess > kMaximumNumber)
        {
            std::cout << "\nInvalid input. You're out of the range buddy! Try again by entering a number from " << kMinimumNumber << " to "
                      << kMaximumNumber << ".\n";
            continue;
        }
        
        return guess;
    }
}

// Decide whether the player wants to try another round
bool AskToPlayAgain()
{
    // Continuous loop until a valid 'y' or 'n' response is received
    while (true)
    {
        std::cout << "TRY ANOTHER?!? (y/n) ";
        char response = '\0';
        
        // Handle the case where input extraction fails (e.g., EOF or invalid input)
        if (!(std::cin >> response))
        {
            return false;
        }

        // Accept both uppercase and lowercase inputs by converting to lowercase
        response = static_cast<char>(std::tolower(static_cast<unsigned char>(response)));
        
        if (response == 'y')
        {
            std::cout << "\n\n";
            return true;
        }
        if (response == 'n')
        {
            return false;
        }
        
        std::cout << "\nInvalid input. Please enter 'y' for yes or 'n' for no.\n";
    }
}

// Prints the final statistics of the game session in a neatly formatted manner
void PrintFinalStats(const GameStats& stats)
{
    // Print the header for the final results section
    std::cout << "\nFinal results\n"
              << std::left << std::setw(12) << "Games played" << ": " << stats.totalGamesPlayed << '\n'
              << std::left << std::setw(12) << "Games won" << ": " << stats.totalWins << '\n'
              << std::left << std::setw(12) << "Best game" << ": ";

    // Display "N/A" for the best game if no games have been won
    if (stats.totalWins == 0)
    {
        std::cout << "N/A\n";
    }
    else
    {
        std::cout << stats.bestGameAttempts << " attempts\n";
    }

    // Calculate the average number of attempts per game, handling the case where no games have been played
    const double averageAttempts = stats.totalGamesPlayed == 0
        ? 0.0
        : static_cast<double>(stats.totalAttempts) / stats.totalGamesPlayed;

    // Print the average number of attempts per game with one decimal place
    std::cout << std::left << std::setw(12) << "Average" << ": "
              << std::fixed << std::setprecision(1) << averageAttempts << " attempts\n";
}

// Handles the gameplay loop for a single round, updating statistics accordingly
void PlaySingleGame(GameStats& stats)
{
    const int answer = GenerateTargetNumber();
    int attempts = 0;
    bool guessedCorrectly = false;

    std::cout << "I'm thinking of a number between " << kMinimumNumber << " and " << kMaximumNumber << ".\n"
              << "You have " << kMaxAttempts << " attempts to guess. Good luck!\n\n";

    // Main game loop that continues until the player guesses correctly or runs out of attempts
    while (attempts < kMaxAttempts && !guessedCorrectly)
    {
        int guess = GetValidGuess();
        ++attempts;
        ++stats.totalAttempts; // Track overall attempts across the entire lifetime session
        
        // Provide feedback based on the player's guess relative to the target number
        switch (ClassifyGuess(guess, answer))
        {
        case GuessResult::TooLow:
            std::cout << "Too low! (Attempt " << attempts << " of " << kMaxAttempts << ")\n";
            break;
        case GuessResult::TooHigh:
            std::cout << "Too high! (Attempt " << attempts << " of " << kMaxAttempts << ")\n";
            break;
        case GuessResult::Correct:
            guessedCorrectly = true;
            ++stats.totalWins;
            // Update the best game attempts if the current game is better
            stats.bestGameAttempts = std::min(stats.bestGameAttempts, attempts);
            std::cout << guess << " was correct! Well done! You took " << attempts << " attempts! ";
            break;
        }
    }

    ++stats.totalGamesPlayed;

    // If the player did not guess correctly, inform them of the correct answer
    if (!guessedCorrectly)
    {
        std::cout << "Out of attempts. The answer was " << answer << ". ";
    }
}

// Serves as the main entry point for the program
int main()
{
    GameStats stats{};
    
    // Main game loop that continues until the player chooses not to play again
    do
    {
        PlaySingleGame(stats);
    } while (AskToPlayAgain());

    // Print the final statistics and perform any necessary cleanup before exiting
    PrintFinalStats(stats);
    return 0;
}
