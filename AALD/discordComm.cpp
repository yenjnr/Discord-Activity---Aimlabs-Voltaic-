#include "discordComm.h"
#include <iostream>
#include <sstream>

DiscordComm::DiscordComm(const std::string& applicationId)  // constructor with app ID
	: appId(applicationId), connected(false), startTime(0) {    // init members
	pipe = INVALID_HANDLE_VALUE;    // no pipe connected yet
}

DiscordComm::~DiscordComm() {   // destructor to
	shutdown();                 // ensure clean up
}

std::string DiscordComm::createPayload(const std::string& state, const std::string& details) {  // create JSON payload
	std::stringstream ss;   // use stringstream for easy construction
    ss << "{"
		<< "\"cmd\":\"SET_ACTIVITY\","  // command to set activity
		<< "\"args\":{"                 // arguments
		<< "\"pid\":" << GetCurrentProcessId() << "," // current process ID
		<< "\"activity\":{"             // activity details
		<< "\"state\":\"" << state << "\"," // state string
		<< "\"details\":\"" << details << "\"," // details string
		<< "\"timestamps\":{\"start\":" << startTime << "}" // start time
        << "}" 
        << "},"
		<< "\"nonce\":\"" << time(0) << "\""    // unique nonce
        << "}";
    return ss.str();
}

bool DiscordComm::connectToPipe() { // attempt to connect to Discord IPC pipe
	for (int i = 0; i < 10; i++) {  // try pipe indices 0-9
		std::string pipeName = "\\\\.\\pipe\\discord-ipc-" + std::to_string(i);     // construct pipe name
		pipe = CreateFileA(     // attempt to open pipe
			pipeName.c_str(),   // pipe name
			GENERIC_READ | GENERIC_WRITE,   // read/write access
			0, NULL, OPEN_EXISTING, 0, NULL // default security and attributes
        );

		if (pipe != INVALID_HANDLE_VALUE) { // if successful output and return
            std::cout << "Connected to Discord IPC pipe: " << i << std::endl;
            return true;
        }
    }
	return false;   // return if failed to connect to any pipe
}

void DiscordComm::sendHandshake() { // send initial handshake to Discord
	std::string handshake = "{\"v\":1,\"client_id\":\"" + appId + "\"}";    // handshake JSON
	DWORD opcode = 0;							// setup opcode for handshake
	DWORD length = (DWORD)handshake.length();   // and length of handshake

    DWORD written;
	WriteFile(pipe, &opcode, sizeof(opcode), &written, NULL);   // write 
	WriteFile(pipe, &length, sizeof(length), &written, NULL);   // all
	WriteFile(pipe, handshake.c_str(), length, &written, NULL); // segments

	DWORD respOpcode, respLength;   // read response
	char buffer[16384];             // buffer for response data
	DWORD read;                     // bytes read
	ReadFile(pipe, &respOpcode, sizeof(respOpcode), &read, NULL); // read 
	ReadFile(pipe, &respLength, sizeof(respLength), &read, NULL); // all
	ReadFile(pipe, buffer, respLength, &read, NULL);              // segments

	std::cout << "Handshake successful!" << std::endl;  // debug output
}

bool DiscordComm::initialize() {    // initialize connection and handshake
	if (connectToPipe()) {          // check if pipe connection successful
		sendHandshake();            // send handshake
		connected = true;           // mark as connected
		startTime = time(0);		// record start time
		return true;				// return success
    }
	return false; // if connection failed
}

void DiscordComm::updatePresence(const std::string& state, const std::string& details) {
	if (!connected) return;	// ensure connection

	std::string payload = createPayload(state, details);	// use helper to create JSON payload
	DWORD opcode = 1;										// opcode for activity update
	DWORD length = (DWORD)payload.length();					// length of payload

	DWORD written; // bytes written
	WriteFile(pipe, &opcode, sizeof(opcode), &written, NULL);	// write
    WriteFile(pipe, &length, sizeof(length), &written, NULL);
    WriteFile(pipe, payload.c_str(), length, &written, NULL);
}

void DiscordComm::clearPresence() {	// clear activity presence when closing
	if (!connected) return; // ensure connection

    std::string payload = "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":"
        + std::to_string(GetCurrentProcessId()) + "},\"nonce\":\""
        + std::to_string(time(0)) + "\"}";

    DWORD opcode = 1;
    DWORD length = (DWORD)payload.length();

    DWORD written;
    WriteFile(pipe, &opcode, sizeof(opcode), &written, NULL);	// write
    WriteFile(pipe, &length, sizeof(length), &written, NULL);
    WriteFile(pipe, payload.c_str(), length, &written, NULL);
}

void DiscordComm::shutdown() {	// clean up connection
	if (pipe != INVALID_HANDLE_VALUE) { // if pipe is valid
		CloseHandle(pipe);				// close handle
		pipe = INVALID_HANDLE_VALUE;	// reset pipe
    }
	connected = false; // mark as disconnected
}