#include <iostream>
#include <iomanip>
#include <string>
#include <array>
#include <chrono>
#include <list>
#include <vector>
#include <map>
#include <set>
#include <flat_map>
#include <random>
#include <algorithm>

using namespace std::literals;

constexpr int kPlayerCount = 10;
constexpr std::array<std::string, kPlayerCount> kPlayerNames
{ {
  "Q"s, "Noob"s, "Alex"s, "Jasper"s, "Tony"s, "Romo"s, "Panda"s, "Kuma"s, "Bryan"s, "Voldo"s
} };

constexpr int kTimingRuns = 7;
constexpr std::array<size_t, kTimingRuns> kMaxLeaderboardSize = {{ 10, 50, 100, 500, 1000, 5000, 10000 }};

struct ScoreEntry
{
  int score;
  std::string name;
};

struct descending
{
  bool operator()(const ScoreEntry& lhs, const ScoreEntry& rhs) const
  {
    return lhs.score > rhs.score;
  }
};

using VecScoreEntries  = std::vector<ScoreEntry>;
using ListScoreEntries = std::list<ScoreEntry>;
using MapScoreEntries  = std::multimap<int, std::string, std::greater<int>>;
using FlatScoreEntries = std::flat_multimap<int, std::string, std::greater<int>>;
using SetScoreEntries  = std::multiset<ScoreEntry, descending>;
using HirezClock = std::chrono::high_resolution_clock;
using TimePoint = std::chrono::time_point<HirezClock>;

double GetElapsedMicroseconds(TimePoint start)
{
  TimePoint end = HirezClock::now();
  std::chrono::duration<double, std::micro> duration = end - start;
  return duration.count();
}

// Vector Strategy
void InsertScore(VecScoreEntries& scoreEntries, 
  const ScoreEntry& newScore, size_t maxLeaderboardSize)
{
  if (scoreEntries.size() == maxLeaderboardSize && newScore.score <= scoreEntries.back().score)
  {
    return;
  }
  auto highToLow = [](const ScoreEntry& lhs, const ScoreEntry& rhs)
  {
    return lhs.score > rhs.score;
  };
  auto insertPos = std::ranges::upper_bound(scoreEntries, newScore, highToLow);
  scoreEntries.insert(insertPos, newScore);
  if (scoreEntries.size() > maxLeaderboardSize)
    scoreEntries.pop_back();
}

// List Strategy
void InsertScore(ListScoreEntries& scoreEntries,
  const ScoreEntry& newScore, size_t maxLeaderboardSize)
{
  if (scoreEntries.size() == maxLeaderboardSize
    && newScore.score <= scoreEntries.back().score)
  {
    return;
  }
  auto insertPos = scoreEntries.begin();
  while (insertPos != scoreEntries.end() && insertPos->score >= newScore.score)
  {
    ++insertPos;
  }
  scoreEntries.insert(insertPos, newScore);
  if (scoreEntries.size() > maxLeaderboardSize)
    scoreEntries.pop_back();
}

// Multimap Strategy
void InsertScore(MapScoreEntries& scoreEntries, 
  const ScoreEntry& newScore, size_t maxLeaderboardSize)
{
  if (scoreEntries.size() == maxLeaderboardSize)
  {
    auto worstIt = std::prev(scoreEntries.end());
    if (newScore.score <= worstIt->first)
    {
      return;
    }
  }
  scoreEntries.emplace(newScore.score, newScore.name);
  if (scoreEntries.size() > maxLeaderboardSize)
  {
    auto it = std::prev(scoreEntries.end());
    scoreEntries.erase(it);
  }
}

// Flat Multimap Strategy
void InsertScore(FlatScoreEntries& scoreEntries, 
  const ScoreEntry& newScore, size_t maxLeaderboardSize)
{
  if (scoreEntries.size() == maxLeaderboardSize)
  {
    auto worstIt = std::prev(scoreEntries.end());
    if (newScore.score <= worstIt->first)
    {
      return;
    }
  }
  scoreEntries.emplace(newScore.score, newScore.name);
  if (scoreEntries.size() > maxLeaderboardSize)
  {
    auto it = std::prev(scoreEntries.end());
    scoreEntries.erase(it);
  }
}

// Multiset Strategy
void InsertScore(SetScoreEntries& scoreEntries, 
  const ScoreEntry& newScore, size_t maxLeaderboardSize)
{
  if (scoreEntries.size() == maxLeaderboardSize)
  {
    auto worstIt = std::prev(scoreEntries.end());
    if (newScore.score <= worstIt->score)
    {
      return;
    }
  }
  scoreEntries.insert(newScore);
  if (scoreEntries.size() > maxLeaderboardSize)
  {
    auto it = std::prev(scoreEntries.end());
    scoreEntries.erase(it);
  }
}

std::vector<ScoreEntry> generateData(size_t count)
{
  std::mt19937 rng(std::random_device{}());
  std::uniform_int_distribution<int> scoreDis(0, 999999);
  std::uniform_int_distribution<size_t> nameDis(0, kPlayerCount - 1);
  std::vector<ScoreEntry> data;
  data.reserve(count);
  for (size_t i = 0; i < count; ++i)
  { 
    data.push_back({ scoreDis(rng), kPlayerNames[nameDis(rng)] });
  }
  return data;
}

int main()
{
  std::cout << "Container Shootout Benchmark Results (times in microseconds)\n\n";
  std::cout << std::right
    << std::setw(6) << "Run"
    << std::setw(12) << "Max size"
    << std::setw(12) << "Vector"
    << std::setw(12) << "List"
    << std::setw(12) << "Map"
    << std::setw(12) << "Flat map"
    << std::setw(12) << "Multiset"
    << std::setw(12) << "Winner" << '\n';
  std::cout << std::string(89, '-') << '\n';

  for (size_t i = 0; i < kTimingRuns; ++i)
  {
    const size_t maxLeaderboardSize = kMaxLeaderboardSize[i];
    const size_t totalInsertions = maxLeaderboardSize * 10;
    const std::vector<ScoreEntry> masterInputData = generateData(totalInsertions);

    // Vec Strategy
    VecScoreEntries vectorleaderboard;
    TimePoint startVector = std::chrono::high_resolution_clock::now();
    for (const auto& entry : masterInputData)
    {
      InsertScore(vectorleaderboard, entry, maxLeaderboardSize);
    }
    double elapsedVector = GetElapsedMicroseconds(startVector);

    // List Strategy
    ListScoreEntries listleaderboard;
    TimePoint startList = std::chrono::high_resolution_clock::now();
    for (const auto& entry : masterInputData)
    {
      InsertScore(listleaderboard, entry, maxLeaderboardSize);
    }
    double elapsedList = GetElapsedMicroseconds(startList);

    // Map Strategy
    MapScoreEntries mapleaderboard;
    TimePoint startMap = std::chrono::high_resolution_clock::now();
    for (const auto& entry : masterInputData)
    {
      InsertScore(mapleaderboard, entry, maxLeaderboardSize);
    }
    double elapsedMap = GetElapsedMicroseconds(startMap);

    // Flat Multimap Strategy
    FlatScoreEntries flatleaderboard;
    TimePoint startFlat = std::chrono::high_resolution_clock::now();
    for (const auto& entry : masterInputData)
    {
      InsertScore(flatleaderboard, entry, maxLeaderboardSize);
    }
    double elapsedFlat = GetElapsedMicroseconds(startFlat);

    // Multiset Strategy
    SetScoreEntries multisetleaderboard;
    TimePoint startMultiset = std::chrono::high_resolution_clock::now();
    for (const auto& entry : masterInputData)
    {
      InsertScore(multisetleaderboard, entry, maxLeaderboardSize);
    }
    double elapsedMultiset = GetElapsedMicroseconds(startMultiset);
    const char* winner = "Vector";
    double fastestTime = elapsedVector;
    if (elapsedMap < fastestTime)
    {
      winner = "Map";
      fastestTime = elapsedMap;
    }
    if (elapsedList < fastestTime)
    {
      winner = "List";
      fastestTime = elapsedList;
    }
    if (elapsedFlat < fastestTime)
    {
      winner = "Flat map";
      fastestTime = elapsedFlat;
    }
    if (elapsedMultiset < fastestTime)
    {
      winner = "Multiset";
      fastestTime = elapsedMultiset;
    }

    std::cout << std::setw(6) << i + 1
              << std::setw(12) << maxLeaderboardSize
              << std::setw(12) << elapsedVector
              << std::setw(12) << elapsedList
              << std::setw(12) << elapsedMap
              << std::setw(12) << elapsedFlat
              << std::setw(12) << elapsedMultiset
              << std::setw(12) << winner << '\n';
  }
  
  return 0;
}
