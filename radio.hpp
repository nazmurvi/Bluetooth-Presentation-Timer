#pragma once
#include <string>
bool initializeBluetooth();
void updateBluetooth();
bool messageAvailable();
std::string receiveMessage();
const char* radioStatus();
