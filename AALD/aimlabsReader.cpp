#include "aimlabsReader.h"
#include <windows.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>

AimlabsReader::AimlabsReader() {    // constructor
    char* appdata = nullptr;    
    size_t len = 0; 
	_dupenv_s(&appdata, &len, "LOCALAPPDATA"); // get LOCALAPPDATA path
    if (appdata) {
        // first check for the Low folder path (most common)
        std::string lowPath = std::string(appdata) + "Low\\Statespace\\aimlab_tb\\Users";
        replayFolder = lowPath;
        free(appdata);

        try {   // find the user folder (80DCE3EC0C028EBC or similar)
            if (fs::exists(lowPath)) {
                for (const auto& entry : fs::directory_iterator(lowPath)) { // iterate through user folders
                    if (entry.is_directory()) { 
                        std::string replayPath = entry.path().string() + "\\Replay"; // check for Replay subfolder
                        if (fs::exists(replayPath)) {
                            replayFolder = replayPath;
                            break;
                        }
                    }
                }
            }
        }
        catch (...) {
            // if auto-detection fails, keep the base path
        }
    }
    initializeRankings();   // setup rankigns 
}

void AimlabsReader::initializeRankings() {
    scenarioRankings = {    // initialize all scenario rankings using a map for O(1) lookup
        {"VT Angleshot Intermediate S3", {  // name of task as keys
            {"Platinum", 625, 699}, {"Diamond", 700, 799},  // vector of rank thresholds as values
            {"Jade", 800, 899}, {"Master", 900, INT_MAX}
        }},
        {"VT Popshot Intermediate S3", {
            {"Platinum", 250, 324}, {"Diamond", 325, 399},
            {"Jade", 400, 449}, {"Master", 450, INT_MAX}
        }},
        {"VT Quadshot Intermediate S3", {
            {"Platinum", 1200, 1299}, {"Diamond", 1300, 1399},
            {"Jade", 1400, 1474}, {"Master", 1475, INT_MAX}
        }},
        {"VT Wideshot Intermediate S3", {
            {"Platinum", 1175, 1299}, {"Diamond", 1300, 1374},
            {"Jade", 1375, 1449}, {"Master", 1450, INT_MAX}
        }},
        {"VT Frogshot Intermediate S3", {
            {"Platinum", 475, 574}, {"Diamond", 575, 699},
            {"Jade", 700, 799}, {"Master", 800, INT_MAX}
        }},
        {"VT Floatshot Intermediate S3", {
            {"Platinum", 575, 674}, {"Diamond", 675, 774},
            {"Jade", 775, 849}, {"Master", 850, INT_MAX}
        }},
        {"VT Verttrack Intermediate S3", {
            {"Platinum", 2725, 2949}, {"Diamond", 2950, 3149},
            {"Jade", 3150, 3324}, {"Master", 3325, INT_MAX}
        }},
        {"VT Shifttrack Intermediate S3", {
            {"Platinum", 2575, 2899}, {"Diamond", 2900, 3199},
            {"Jade", 3200, 3374}, {"Master", 3375, INT_MAX}
        }},
        {"VT Jettrack Intermediate S3", {
            {"Platinum", 2700, 2999}, {"Diamond", 3000, 3274},
            {"Jade", 3275, 3474}, {"Master", 3475, INT_MAX}
        }},
        {"VT Quaketrack Intermediate S3", {
            {"Platinum", 2475, 2774}, {"Diamond", 2775, 3049},
            {"Jade", 3050, 3249}, {"Master", 3250, INT_MAX}
        }},
        {"VT Controltrack Intermediate S3", {
            {"Platinum", 2075, 2324}, {"Diamond", 2325, 2599},
            {"Jade", 2600, 2774}, {"Master", 2775, INT_MAX}
        }},
        {"VT Steadytrack Intermediate S3", {
            {"Platinum", 2375, 2649}, {"Diamond", 2650, 2949},
            {"Jade", 2950, 3149}, {"Master", 3150, INT_MAX}
        }},
        {"VT Pokeswitch Intermediate S3", {
            {"Platinum", 2575, 2774}, {"Diamond", 2775, 2974},
            {"Jade", 2975, 3149}, {"Master", 3150, INT_MAX}
        }},
        {"VT Temposwitch Intermediate S3", {
            {"Platinum", 2300, 2499}, {"Diamond", 2500, 2699},
            {"Jade", 2700, 2899}, {"Master", 2900, INT_MAX}
        }},
        {"VT Boltswitch Intermediate S3", {
            {"Platinum", 2575, 2724}, {"Diamond", 2725, 2899},
            {"Jade", 2900, 3049}, {"Master", 3050, INT_MAX}
        }},
        {"VT Dartswitch Intermediate S3", {
            {"Platinum", 2700, 2849}, {"Diamond", 2850, 2949},
            {"Jade", 2950, 3149}, {"Master", 3150, INT_MAX}
        }},
        {"VT Smoothswitch Intermediate S3", {
            {"Platinum", 2375, 2599}, {"Diamond", 2600, 2799},
            {"Jade", 2800, 2949}, {"Master", 2950, INT_MAX}
        }},
        {"VT Leapswitch Intermediate S3", {
            {"Platinum", 1650, 1899}, {"Diamond", 1900, 2174},
            {"Jade", 2175, 2374}, {"Master", 2375, INT_MAX}
        }}
    };
}

std::string AimlabsReader::calculateRank(const std::string& taskName, double score) {
    auto it = scenarioRankings.find(taskName);  // check if this scenario has rankings
    if (it == scenarioRankings.end()) {
        return "";  // no ranking data for this scenario
    }

    int scoreInt = static_cast<int>(score); // convert data to int

    for (const auto& threshold : it->second) {  // loop through to find the appropriate rank
        if (scoreInt >= threshold.minScore && scoreInt <= threshold.maxScore) {
            return threshold.rankName;
        }
    }

    if (scoreInt < it->second[0].minScore) {    // if score is below Platinum
        return "Below Platinum";
    }

    return "";  // default
}


bool AimlabsReader::isRunning() const {
    HWND hwnd = FindWindowA(NULL, "aimlab_tb"); // hwnd for Aimlabs window
    return hwnd != NULL;    // return if found
}

std::string AimlabsReader::extractJsonValue(const std::string& json, const std::string& key) {  // simple JSON value extractor
    std::string searchKey = "\"" + key + "\":"; // key to search for since Aimlabs structures the JSON simarly 
    size_t pos = json.find(searchKey); // find key position
    if (pos == std::string::npos) return ""; // key not founnd

    pos += searchKey.length();  // move to value position

    while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\t')) pos++;   // skip whitespaces

    if (json[pos] == '"') { // if string val then
        pos++;              // move after first quote
        size_t endPos = json.find('"', pos);    // find end quote
        if (endPos == std::string::npos) return ""; // incase none is found
        return json.substr(pos, endPos - pos);  // extract string val
    }
    else {  // else numeric val then
		size_t endPos = pos;    // find end of num
        while (endPos < json.length() && (isdigit(json[endPos]) || json[endPos] == '.' || json[endPos] == '-')) { // include symbols and digits
            endPos++;   // move to end of num
        }
        return json.substr(pos, endPos - pos);  // extract num val
    }
}

TaskData AimlabsReader::getNewestTaskData() {   // get most recent task data
	TaskData newest; // initialize empty struct
	newest.score = 0.0; // default score

	try {   // try-catch for file operations
		if (!fs::exists(replayFolder)) { // check if folder exists
			std::cout << "Folder not found: " << replayFolder << std::endl; // debug output if not found
			return newest; // return empty struct 
        }

		std::vector<fs::directory_entry> jsonFiles; // vector to hold JSON files

		for (const auto& entry : fs::directory_iterator(replayFolder)) {    // iterate through files
			if (entry.is_regular_file() && entry.path().extension() == ".json") { // check for JSON files in path
				jsonFiles.push_back(entry); // then add to vector
            }
        }

		if (jsonFiles.empty()) {    // if no JSON files found
			return newest;          // return empty struct
        }

		std::sort(jsonFiles.begin(), jsonFiles.end(),   // sort files by last modified time descending
			[](const fs::directory_entry& a, const fs::directory_entry& b) { // lambda for sorting
				return fs::last_write_time(a) > fs::last_write_time(b);      // compare last modified times of files
            });

		std::ifstream file(jsonFiles[0].path());    // open the most recent JSON file
		if (file.is_open()) {           // check if file opened successfully
			std::stringstream buffer;   // buffer to hold file content
			buffer << file.rdbuf();     // read file into buffer
			std::string content = buffer.str(); // convert buffer to string
			file.close(); // close file after reading

			newest.taskName = extractJsonValue(content, "taskName");    // extract with given as key
			std::string scoreStr = extractJsonValue(content, "score");  // content as values
			if (!scoreStr.empty()) {                // if score found
				newest.score = std::stod(scoreStr); // convert to double
			}                                                           // after extraction
			newest.filePath = jsonFiles[0].path().string();             // store file path
			newest.lastModified = fs::last_write_time(jsonFiles[0]);    // store last modified time
			newest.rank = calculateRank(newest.taskName, newest.score); // calculate rank

			if (!newest.rank.empty()) { // debug output if rank found
                std::cout << "Read task: " << newest.taskName << " | Score: " << newest.score
                    << " | Rank: " << newest.rank << std::endl;
            }
            else {  // when not found 
                std::cout << "Read task: " << newest.taskName << " | Score: " << newest.score << std::endl;
            }
        }

    }
	catch (const std::exception& e) {   // catch any exceptions
        std::cout << "Error reading task data: " << e.what() << std::endl;
    }

	return newest;  //  return the populated struct
}