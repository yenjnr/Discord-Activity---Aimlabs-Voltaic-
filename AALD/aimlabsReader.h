#pragma once
#include <string>
#include <filesystem>
#include <map>
#include <vector>

namespace fs = std::filesystem;

struct TaskData {           // data structure for task info
    std::string taskName;
    double score;
    std::string filePath;
    fs::file_time_type lastModified;
    std::string rank;
};

struct RankThreshold {      // structure for rank thresholds
    std::string rankName;
    int minScore;
    int maxScore;
};

class AimlabsReader {
private:
    std::string replayFolder;
    std::map<std::string, std::vector<RankThreshold>> scenarioRankings;

    std::string extractJsonValue(const std::string& json, const std::string& key);  // extract values from JSON string
    void initializeRankings();  // setup thresholds for tasks
    std::string calculateRank(const std::string& taskName, double score); // use score and thresholds to get rank

public:
    AimlabsReader();    // constructor

    bool isRunning() const;         // check if Aimlabs is running
    TaskData getNewestTaskData();   // get the most recent task data
    std::string getReplayFolder() const { return replayFolder; }    // get replay folder path
};