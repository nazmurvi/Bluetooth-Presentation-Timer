// Adapted from the supplied CET 2411 Week 13 direct BLE starter.
#include "radio.hpp"
#include <iostream>
#include <string>
#include "pico/stdlib.h"

using namespace std;

#define COMMANDER_DEVICE_NAME "PicoTimer_Mohammed"

bool initializeBluetooth();
void updateBluetooth();
bool messageAvailable();
string receiveMessage();
bool sendMessage(const string& text);

#include "pico/cyw43_arch.h"
#include "btstack.h"
#include "microblue_profile.h"

const string deviceName = COMMANDER_DEVICE_NAME;

const unsigned int maxMessageLength = 20;

const unsigned short nameHandle =
    ATT_CHARACTERISTIC_GAP_DEVICE_NAME_01_VALUE_HANDLE;
const unsigned short rxHandle =
    ATT_CHARACTERISTIC_19B10001_E8F2_537E_4F6C_D104768A1214_01_VALUE_HANDLE;
const unsigned short txHandle =
    ATT_CHARACTERISTIC_19B10002_E8F2_537E_4F6C_D104768A1214_01_VALUE_HANDLE;
const unsigned short subscriptionHandle =
    ATT_CHARACTERISTIC_19B10002_E8F2_537E_4F6C_D104768A1214_01_CLIENT_CONFIGURATION_HANDLE;

unsigned short connectionHandle = HCI_CON_HANDLE_INVALID;

bool subscribed = false;

string receivedText = "";
bool newMessage = false;

string outgoingText = "";

bool notificationPending = false;

btstack_packet_callback_registration_t eventRegistration = {};
btstack_context_callback_registration_t notificationRegistration = {};

unsigned char advertisingData[] = {
    2, 0x01, 0x06,
    17, 0x07,
    0x14, 0x12, 0x8A, 0x76, 0x04, 0xD1, 0x6C, 0x4F,
    0x7E, 0x53, 0xF2, 0xE8, 0x00, 0x00, 0xB1, 0x19
};

unsigned char scanResponse[31] = {};

static bool advertisingRequested=false;
void startAdvertising()
{
    unsigned int nameLength = deviceName.length();
    scanResponse[0] = nameLength + 1;
    scanResponse[1] = 0x09;

    for (unsigned int i = 0; i < nameLength; i++)
    {
        scanResponse[i + 2] = (unsigned char)deviceName[i];
    }

    unsigned short minimumInterval = 48;
    unsigned short maximumInterval = 96;
    unsigned char advertisingType = 0;
    unsigned char addressType = 0;
    unsigned char peerAddress[6] = {};
    unsigned char channels = 7;
    unsigned char filterPolicy = 0;

    gap_advertisements_set_params(minimumInterval, maximumInterval,
        advertisingType, addressType, peerAddress, channels, filterPolicy);
    gap_advertisements_set_data(sizeof(advertisingData), advertisingData);
    gap_scan_response_set_data(nameLength + 2, scanResponse);
    gap_advertisements_enable(1);
    advertisingRequested=true;

    cout << "Advertising: " << deviceName << endl;
}

void eventCallback(unsigned char packetType, unsigned short channel,
                   unsigned char* packet, unsigned short size)
{
    if (packetType != HCI_EVENT_PACKET)
        return;

    unsigned char eventType = hci_event_packet_get_type(packet);

    if (eventType == BTSTACK_EVENT_STATE)
    {
        if (btstack_event_state_get_state(packet) == HCI_STATE_WORKING)
            startAdvertising();
    }
    else if (eventType == ATT_EVENT_CONNECTED)
    {
        connectionHandle = att_event_connected_get_handle(packet);
        cout << "Client connected" << endl;
    }
    else if (eventType == ATT_EVENT_DISCONNECTED)
    {
        connectionHandle = HCI_CON_HANDLE_INVALID;
        subscribed = false;
        notificationPending = false;
        receivedText = "";
        newMessage = false;
        outgoingText = "";

        cout << "Client disconnected" << endl;
        startAdvertising();
    }
}

unsigned short readCallback(unsigned short handle, unsigned short attribute,
                            unsigned short offset, unsigned char* buffer,
                            unsigned short size)
{

    if (attribute == nameHandle)
    {
        return att_read_callback_handle_blob(
            (const unsigned char*)deviceName.c_str(),
            deviceName.length(), offset, buffer, size);
    }

    if (handle != connectionHandle)
        return 0;

    if (attribute == subscriptionHandle)
    {
        unsigned short configuration = 0;
        if (subscribed)
            configuration = 1;

        return att_read_callback_handle_little_endian_16(
            configuration, offset, buffer, size);
    }

    if (attribute == txHandle)
    {
        return att_read_callback_handle_blob(
            (const unsigned char*)outgoingText.c_str(),
            outgoingText.length(), offset, buffer, size);
    }

    return 0;
}

void sendNotification(void* context)
{
    notificationPending = false;

    if (!subscribed || connectionHandle == HCI_CON_HANDLE_INVALID)
        return;

    const unsigned char* data = (const unsigned char*)outgoingText.c_str();
    unsigned short length = outgoingText.length();

    int result = att_server_notify(connectionHandle, txHandle, data, length);

    if (result == ERROR_CODE_SUCCESS)
        cout << "Sent: " << outgoingText << endl;
    else
        cout << "Notification failed: " << result << endl;
}

int writeCallback(unsigned short handle, unsigned short attribute,
                  unsigned short transaction, unsigned short offset,
                  unsigned char* buffer, unsigned short size)
{

    if (handle != connectionHandle)
        return ATT_ERROR_WRITE_NOT_PERMITTED;
    if (transaction != ATT_TRANSACTION_MODE_NONE)
        return ATT_ERROR_REQUEST_NOT_SUPPORTED;
    if (offset != 0)
        return ATT_ERROR_INVALID_OFFSET;

    if (attribute == subscriptionHandle)
    {
        if (size != 2)
            return ATT_ERROR_INVALID_ATTRIBUTE_VALUE_LENGTH;

        unsigned short configuration = little_endian_read_16(buffer, 0);
        if (configuration > 1)
            return ATT_ERROR_VALUE_NOT_ALLOWED;

        if (configuration == 1)
            subscribed = true;
        else
            subscribed = false;
        return 0;
    }

    if (attribute != rxHandle)
        return ATT_ERROR_WRITE_NOT_PERMITTED;
    if (size == 0 || size > maxMessageLength)
        return ATT_ERROR_INVALID_ATTRIBUTE_VALUE_LENGTH;

    if (newMessage)
        return ATT_ERROR_INSUFFICIENT_RESOURCES;

    receivedText = "";
    for (unsigned int i = 0; i < size; i++)
    {
        receivedText += (char)buffer[i];
    }
    newMessage = true;

    return 0;
}

bool initializeBluetooth()
{

    if (deviceName.empty() || deviceName.length() > 29)
        return false;

    if (cyw43_arch_init() != 0)
        return false;

    l2cap_init();

    sm_init();

    att_server_init(profile_data, readCallback, writeCallback);

    eventRegistration.callback = eventCallback;
    hci_add_event_handler(&eventRegistration);
    att_server_register_packet_handler(eventCallback);

    notificationRegistration.callback = sendNotification;

    if (hci_power_control(HCI_POWER_ON) != 0)
    {
        cyw43_arch_deinit();
        return false;
    }
    return true;
}

void updateBluetooth()
{
    cyw43_arch_poll();
}

bool messageAvailable()
{
    return newMessage;
}

string receiveMessage()
{
    newMessage = false;
    return receivedText;
}

bool sendMessage(const string& text)
{
    if (connectionHandle == HCI_CON_HANDLE_INVALID || !subscribed)
        return false;
    if (notificationPending)
        return false;
    if (text.empty() || text.length() > maxMessageLength)
        return false;

    outgoingText = text;
    notificationPending = true;
    int result = att_server_request_to_send_notification(
        &notificationRegistration, connectionHandle);

    if (result != ERROR_CODE_SUCCESS)
    {
        notificationPending = false;
        return false;
    }
    return true;
}

const char* radioStatus() {
    if (connectionHandle!=HCI_CON_HANDLE_INVALID) return "connected";
    return advertisingRequested ? "advertising requested" : "initializing";
}
