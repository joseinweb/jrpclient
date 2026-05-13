/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2022 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <memory>
#include <sstream>
#include <fstream>
#include <iostream>
#include "json/json.h"

#include "ThunderInterface.h"
#include "ProtocolHandler.h"
#include "ResponseHandler.h"
#include "EventUtils.h"



void ThunderInterface::connected(bool connected)
{
    LOGTRACE("Connection update .. %s", connected ? "true" : "false");
    if (nullptr != m_connListener)
        m_connListener(connected);
}
void ThunderInterface::onMsgReceived(const string message)
{
    ResponseHandler *evtHandler = ResponseHandler::getInstance();
    LOGINFO(" %s", message.c_str());
    int msgId = 0;
    if (getMessageId(message, msgId))
    {
        evtHandler->addMessageToResponseQueue(msgId, message);
    }
    else
    {
        evtHandler->addMessageToEventQueue(message);
    }
}

void ThunderInterface::onEventReceived(const Json::Value& event)
{
    // Convert JSON event back to string for existing event processing
    Json::StreamWriterBuilder builder;
    builder["indentation"] = "";
    std::ostringstream os;
    std::unique_ptr<Json::StreamWriter> writer(builder.newStreamWriter());
    writer->write(event, &os);
    std::string eventStr = os.str();

    LOGINFO("Event received: %s", eventStr.c_str());

    // Forward to existing event processing system
    ResponseHandler *evtHandler = ResponseHandler::getInstance();
    evtHandler->addMessageToEventQueue(eventStr);
}

ThunderInterface::ThunderInterface() : m_isInitialized(false), m_connListener(nullptr), mp_thThread(nullptr)
{
    mp_handler = new TransportHandler();
}

int ThunderInterface::initialize()
{
    LOGTRACE("%s", __FUNCTION__);
    mp_handler->registerConnectionHandler([this](bool isConnected)
                                          { connected(isConnected); });
    mp_handler->registerMessageHandler([this](string message)
                                       { onMsgReceived(message); });

    // Register event handler for Thunder notifications (messages with "method" but no "id")
    mp_handler->registerEventHandler([this](const Json::Value& event) {
        onEventReceived(event);
    });

    ResponseHandler::getInstance()->registerEventListener(this);
    int status = mp_handler->initializeTransport();
    return status;
}

ThunderInterface::~ThunderInterface()
{
    LOGTRACE("%s", __FUNCTION__);

    if (mp_handler->isConnected())
    {
        mp_handler->disconnect();
        mp_thThread->join();
    }

    delete mp_handler;
    delete mp_thThread;
}
void ThunderInterface::setThunderConnectionURL(const std::string &wsurl)
{
    LOGTRACE("%s", __FUNCTION__);
    mp_handler->setConnectURL(wsurl);
}
void ThunderInterface::connectToThunder()
{
    LOGTRACE("%s", __FUNCTION__);
    if (mp_thThread != nullptr)
    {
        // Do we need to join and then delete ?
        delete mp_thThread;
    }
    auto &handler = mp_handler;
    mp_thThread = new std::thread([handler]
                                  { handler->connect(); });
}



bool ThunderInterface::sendMessage(const string jsonmsg, int msgId, int timeout)
{
    bool status = false;
    ResponseHandler *evtHandler = ResponseHandler::getInstance();
    LOGINFO(" Request : %s", jsonmsg.c_str());

    if (mp_handler->sendMessage(jsonmsg) == 1) // Success
    {
        string response = evtHandler->getRequestStatus(msgId, timeout);
        if (checkForThunderErrorResponse(response))
            return false;
        convertResultStringToBool(response, status);
    }
    return status;
}
bool ThunderInterface::sendSubscriptionMessage(const string jsonmsg, int msgId, int timeout)
{
    int status = false;
    ResponseHandler *evtHandler = ResponseHandler::getInstance();
    LOGINFO(" Request : %s", jsonmsg.c_str());

    if (mp_handler->sendMessage(jsonmsg) == 1) // Success
    {
        string response = evtHandler->getRequestStatus(msgId, timeout);
        if (checkForThunderErrorResponse(response))
            return false;
        convertEventSubResponseToInt(response, status);
    }
    return status == 0;
}

void ThunderInterface::shutdown()
{
    mp_handler->disconnect();
    ResponseHandler::getInstance()->shutdown();
    mp_thThread->join();
}

void ThunderInterface::registerEvent(const std::string &event, bool isbinding)
{
    int msgId = 0;
    bool status = false;
    std::string callsign = "org.rdk.Xcast.1.";

    std::string jsonmsg;
    if (isbinding)
        jsonmsg = getSubscribeRequest(callsign, event, msgId);
    else
        jsonmsg = getUnSubscribeRequest(callsign, event, msgId);
    status = sendMessage(jsonmsg, msgId);

    LOGINFO(" Event %s, response  %d ", event.c_str(), status);
}

void ThunderInterface::registerEvent(const std::string &callsignWithVersion, const std::string &event, bool isbinding)
{
	int msgId = 0;
	bool status = false;

	std::string jsonmsg;
	if (isbinding)
		jsonmsg = getSubscribeRequest(callsignWithVersion, event, msgId);
	else
		jsonmsg = getUnSubscribeRequest(callsignWithVersion, event, msgId);
	status = sendMessage(jsonmsg, msgId);

	LOGINFO(" Event %s, response  %d ", event.c_str(), status);
}

void ThunderInterface::onControllerStateChangeEvents(const std::string &event, const std::string &params)
{
	LOGTRACE(" Event : %s, Params : %s", event.c_str(), params.c_str());
	if (nullptr != m_controllerStateChangeListener)
		m_controllerStateChangeListener(event, params);
}

void ThunderInterface::addControllerStateChangeListener(std::function<void(const std::string &, const std::string &)> callback)
{
    m_controllerStateChangeListener = callback;
    registerEvent("Controller.1.", "statechange", true);
}

void ThunderInterface::removeControllerStateChangeListener()
{
    m_controllerStateChangeListener = nullptr;
	registerEvent("Controller.1.", "statechange", false);
}
