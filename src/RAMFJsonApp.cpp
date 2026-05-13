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

#include "RAMFJsonApp.h"
#include "EventUtils.h"
#include "ControllerStateChangeHandler.h"
#include "thunder/ProtocolHandler.h"
#include <csignal>
#include <set>
#include <thread>
#include "json/json.h"

using namespace std;

using std::string;

RAMFJsonApp *RAMFJsonApp::_instance = nullptr;

RAMFJsonApp::RAMFJsonApp(ThunderInterface *thunderInterface, IEventHandlerPtr eventHandler)
    : m_isActive(false), isConnected(false), tiface(thunderInterface), m_eventHandler(eventHandler)
{
    LOGTRACE("Constructor.. ");
    if (!tiface)
    {
        LOGERR("ThunderInterface cannot be null");
    }
    if (!m_eventHandler)
    {
        LOGWARN("EventHandler is null, creating default handler");
        m_eventHandler = std::make_shared<ControllerStateChangeHandler>();
    }
}

RAMFJsonApp::~RAMFJsonApp()
{
    LOGTRACE("Destructor.. ");
    if (tiface)
    {
        tiface->shutdown();
        delete tiface;
        tiface = nullptr;
    }
}

RAMFJsonApp *RAMFJsonApp::getInstance()
{
    LOGTRACE("Getting instance.. ");
    if (nullptr == _instance)
    {
        // Create default instance with default dependencies
        ThunderInterface *ti = new ThunderInterface();
        IEventHandlerPtr handler = std::make_shared<ControllerStateChangeHandler>();
        _instance = new RAMFJsonApp(ti, handler);
    }
    return _instance;
}

int RAMFJsonApp::initialize()
{
    LOGTRACE("Initializing instance.. ");

    int status = false;

    {
        lock_guard<mutex> lkgd(m_lock);
        m_isActive = true;
    }

    if (!tiface)
    {
        LOGERR("ThunderInterface is not available");
        return false;
    }

    tiface->registerConnectStatusListener([&, this](bool connectionStatus)
                                          { isConnected = connectionStatus; });
    tiface->initialize();

    status = true;
    return status;
}

void RAMFJsonApp::handleTermSignal(int _signal)
{
    (void)_signal;

    LOGINFO("Exiting from app..");

    unique_lock<std::mutex> ulock(m_lock);
    m_isActive = false;
    unRegisterForEvents();
    m_act_cv.notify_one();
}

void RAMFJsonApp::connectToThunder()
{
    LOGTRACE("Connecting to thunder.. ");
    if (tiface)
    {
        tiface->connectToThunder();
    }
    else
    {
        LOGERR("ThunderInterface is not available");
    }
}

void RAMFJsonApp::registerForEvents()
{
    LOGTRACE("Registering for events.. ");

    if (!tiface)
    {
        LOGERR("ThunderInterface is not available");
        return;
    }

    tiface->addControllerStateChangeListener([&, this](const std::string &event, const std::string &params)
                                             { onControllerStateChangeEvent(event, params); });
}

void RAMFJsonApp::onControllerStateChangeEvent(const std::string &event, const std::string &params)
{
    if (!m_eventHandler)
    {
        LOGERR("Event handler is not available");
        return;
    }
    m_eventHandler->handleEvent(event, params);
}

void RAMFJsonApp::unRegisterForEvents()
{
    if (tiface)
    {
        tiface->removeControllerStateChangeListener();
    }
}

bool RAMFJsonApp::getConnectStatus() const
{
    LOGTRACE("Connect status is %s.. ", isConnected ? "true" : "false");
    return isConnected;
}

void RAMFJsonApp::shutdown()
{
    LOGTRACE("Shutting down.. ");
    unRegisterForEvents();
    if (tiface)
    {
        tiface->shutdown();
    }
}

void RAMFJsonApp::registerConnectStatusCallback(std::function<void(bool)> callback)
{
    if (tiface)
    {
        tiface->registerConnectStatusListener(callback);
    }
}
