#pragma once
#include <string>
#include <windows.h>

class DiscordComm {
private:
    HANDLE pipe;        // used to connect to Discords IPC
    std::string appId;  // given application ID
	bool connected;     // connection status
    time_t startTime;   // presence start time
    // functions
    std::string createPayload(const std::string& state, const std::string& details);    // create a JSON for discord 
    bool connectToPipe();   // find pipes to connect 
    void sendHandshake();   // send initial handshake with app ID

public:
    DiscordComm(const std::string& applicationId);  // constructor
	~DiscordComm(); // destructor

    bool initialize();  // init connection to pipe and handshake
    void updatePresence(const std::string& state, const std::string& details); // update presence/activity display
    void clearPresence();   // clear presence at close
    void shutdown();    // clean up
};