#define _CRT_SECURE_NO_WARNINGS
#include "discordComm.h"
#include "aimlabsReader.h"
#include <iostream>
#include <thread>
#include <chrono>

int main() {
	const std::string APP_ID = "1444698558447095811";   // my generated application ID

	if (APP_ID == "YOUR_APPLICATION_ID_HERE") { // check if user set their own ID
        std::cout << "ERROR: Please set your Discord Application ID!" << std::endl;
        std::cout << std::endl;
        system("pause");
        return 1;
    }

	DiscordComm discord(APP_ID);    // create Discord communication object

	if (!discord.initialize()) {    // attempt to initialize connection
        std::cout << "Failed to connect to Discord!" << std::endl;
        std::cout << "Make sure Discord is running." << std::endl;
        std::cout << std::endl;
        system("pause");
        return 1;
    }

    std::cout << "Successfully connected to Discord!" << std::endl;

	AimlabsReader monitor;  // create Aimlabs monitor object
	std::cout << "Monitoring folder: " << monitor.getReplayFolder() << std::endl;   // output monitored folder
    std::cout << std::endl;

	bool wasRunning = false;    // track if Aimlabs was running
	TaskData lastTask;          // last task data to compare
	auto lastCheckTime = std::chrono::steady_clock::now();  // last time we checked for updates
	bool firstCheck = true;     // flag for first check so interval is ignored at start

	while (true) {  // main loop
		bool isRunning = monitor.isRunning();                   // check if Aimlabs is running
		auto currentTime = std::chrono::steady_clock::now();    // setup current time for interval checks
		auto timeSinceCheck = std::chrono::duration_cast<std::chrono::seconds>(currentTime - lastCheckTime).count();    // seconds since last check

		if (isRunning && !wasRunning) { // when Aimlabs starts set flag
            std::cout << "Aimlabs detected! Updating presence..." << std::endl;
            wasRunning = true;
        }
		else if (!isRunning && wasRunning) {    // when Aimlabs closes clean up
            std::cout << "Aimlabs closed. Clearing presence..." << std::endl;
            discord.clearPresence();
            wasRunning = false;
            lastTask = TaskData();
        }

		if (isRunning && (firstCheck || timeSinceCheck >= 30)) {    // check for new tasks every 30 seconds
			TaskData currentTask = monitor.getNewestTaskData();     // get latest task data

			if (!currentTask.taskName.empty() &&    // if we have a valid task and it has changed
				(currentTask.filePath != lastTask.filePath ||               // compare file path and times
					currentTask.lastModified != lastTask.lastModified)) {   // so dont need to update every time

				std::string details = currentTask.taskName; // details is current task name
				std::string state = "Score: " + std::to_string((int)currentTask.score); // state is score

				if (!currentTask.rank.empty()) { // append rank if available
					state += " (" + currentTask.rank + ")";
                }

				discord.updatePresence(state, details); // update Discord presence with new info
				lastTask = currentTask; // store last task data

                std::cout << "Updated presence with new task!" << std::endl;
            }
			else if (currentTask.taskName.empty() && lastTask.taskName.empty()) {   // no tasks found
				discord.updatePresence("Testing", "Buh");   // default presence
            }

			lastCheckTime = currentTime;    // update last check time
			firstCheck = false;             // clear first check flag
        }

		std::this_thread::sleep_for(std::chrono::seconds(2));	// sleep to reduce CPU usage
    }

	discord.shutdown();	// clean up on exit
    return 0;
}