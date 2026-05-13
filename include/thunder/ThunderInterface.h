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

#pragma once
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <thread>
#include "json/json.h"

#include "EventUtils.h"
#include "TransportHandler.h"
#include "EventListener.h"
#include "ProtocolHandler.h" // Include for AppConfig definition

class ThunderInterface : public EventListener
{
public:
    ThunderInterface();
    virtual ~ThunderInterface();
    int initialize();

    void setThunderConnectionURL(const std::string &wsurl);
    void connectToThunder();

    void shutdown();

    // no copying allowed
    ThunderInterface(const ThunderInterface &) = delete;
    ThunderInterface &operator=(const ThunderInterface &) = delete;

    // Inherited from EventListener class
    void addControllerStateChangeListener(std::function<void(const std::string &, const std::string &)> callback) override;
    void onControllerStateChangeEvents(const std::string &event, const std::string &params) override;
    void registerConnectStatusListener(std::function<void(bool)> callback)
    {
        m_connListener = callback;
    };
    void removeControllerStateChangeListener() override;

private:
    TransportHandler *mp_handler;
    bool m_isInitialized;

    std::function<void(bool)> m_connListener;

    std::thread *mp_thThread;

    void connected(bool connected);
    void onMsgReceived(const std::string message);
    void onEventReceived(const Json::Value &event);
    void registerEvent(const std::string &event, bool isBinding);
    void registerEvent(const std::string &callsignWithVersion, const std::string &event, bool isBinding);
    bool sendMessage(const std::string jsonmsg, int msgId, int timeout = REQUEST_TIMEOUT_IN_MS);
    bool sendSubscriptionMessage(const std::string jsonmsg, int msgId, int timeout = REQUEST_TIMEOUT_IN_MS);
};
