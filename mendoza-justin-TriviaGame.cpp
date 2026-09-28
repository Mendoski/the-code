#include <iostream>
#include <string>
#include <print>
#include <ostream>
#include <ostream>

int main() {
    int score = 0;
    int questionNumber = 1;
    std::string answer = "";

    std::print("Welcome to the VIDEO GAMEZ Trivia Game!\n");

    // QUESTION 1
    std::print("Question {}: What year was Yakuza 0 released?\n", questionNumber++);
    std::println("A. 2013\nB. 2015\nC. 2017");
    std::print("Your answer: ");
    std::cin >> answer;
    if (answer == "B" || answer == "b") {
        std::println("A fellow Yakuza fan indeed!");
        score++;
    } else {
        std::println("Incorrect. My obsession with the series started in B. 2015.");
    }

    // QUESTION 2
    std::print("\nQuestion {}: Who is NOT a Mortal Kombat ninja?\n", questionNumber++);
    std::println("A. Triborg\nB. Tremor\nC. Bo' Rai Cho\nD. Ermac\n");
    std::print("Your answer: ");
    std::cin >> answer;
    if (answer == "C" || answer == "c") {
        std::println("Burp! Yes, that's correct!\n");
        score++;
    } else {
        std::println("Incorrect. The correct answer is C. Bo' Rai Cho. He just throws up everywhere.\n");
    }

    // QUESTION 3
    std::print("\nQuestion {}: What is the spiritual successor to BLACK (2006)?\n", questionNumber++);
    std::println("A. Bodycount\nB. Syndicate\nC. Bulletstorm\nD. Killzone\n");
    std::print("Your answer: ");
    std::cin >> answer;
    if (answer == "A" || answer == "a") {
        std::println("How do you know that?\n");
        score++;
    } else {
        std::println("Incorrect. The correct answer is A. Bodycount. Easy to forget this one exists.\n");
    }

    // QUESTION 4
    std::print("\nQuestion {}: What console was Dino Crisis 3 released for?\n", questionNumber++);
    std::println("A. PlayStation 2\nB. Xbox\nC. GameCube\n");
    std::print("Your answer: ");
    std::cin >> answer;
    if (answer == "B" || answer == "b") {
        std::println("Yes! I liked the cover art at least.\n");
        score++;
    } else {
        std::println("Incorrect. It was Xbox. RIP Dino Crisis :( .\n");
    }

    // QUESTION 5
    std::print("\nQuestion {}: What cult found Las Plagas in Resident Evil?\n", questionNumber++);
    std::println("A. Los Iluminados\nB. TRICELL\nC. BSAA\nD. The Connections\n");
    std::print("Your answer: ");
    std::cin >> answer;
    if (answer == "A" || answer == "a") {
        std::println("Correct, the greatest cult of all time.\n");
        score++;
    } else {
        std::println("Incorrect. {} - Los Iluminados.\n", "¡Un forastero!");
    }

    // End Results
    std::println("\nWell your final score is: {} out of {}. Thanks for playing!\n", score, questionNumber - 1);
    return 0;
}

