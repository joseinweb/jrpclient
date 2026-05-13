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

#include <iostream>
#include <cstring>
#include <mutex>
#include <map>
#include <condition_variable>
#include <memory>
#include "json/json.h"
#include "IApplicationController.h"
#include "IEventHandler.h"
#include "thunder/ThunderInterface.h"



using std::string;

typedef enum { YOUTUBE, NETFLIX, AMAZON, APPLIMIT } DialApps;

typedef struct appDialState_t
{
	DialApps app;
	string appName;
	string dialState;
	string pluginState;
} appDialState_t;

/**
 * @class RAMFJsonApp
 * @brief Main application controller implementing the IApplicationController interface
 * 
 * Manages application lifecycle, Thunder framework connection, and event handling.
 * Uses dependency injection for better testability and extensibility.
 */
class RAMFJsonApp : public IApplicationController
{
public:
    /**
     * @brief Constructor with dependency injection
     * @param thunderInterface Pointer to ThunderInterface (takes ownership)
     * @param eventHandler Event handler for processing events
     */
    RAMFJsonApp(ThunderInterface *thunderInterface, IEventHandlerPtr eventHandler);
    
    virtual ~RAMFJsonApp();

    // IApplicationController implementation
    int initialize() override;
    void connectToThunder() override;
    void registerForEvents() override;
    void unRegisterForEvents() override;
    bool getConnectStatus() const override;

    void shutdown() override;
    void registerConnectStatusCallback(std::function<void(bool)> callback) override;

    // Static factory method for backward compatibility
    static RAMFJsonApp *getInstance();

  private:
    // Variables for exiting on TERM signal.
    std::condition_variable m_act_cv;
    volatile bool m_isActive;
    volatile bool isConnected;
    std::mutex m_lock;

    static RAMFJsonApp *_instance;
    static const char *resCallsign;
    
    // Dependencies (injected)
    ThunderInterface *tiface;
    IEventHandlerPtr m_eventHandler;

    void handleTermSignal(int _sig);
    
    // Event callback wrapper
    void onControllerStateChangeEvent(const std::string &event, const std::string &params);

    // no copying allowed
    RAMFJsonApp(const RAMFJsonApp &) = delete;
    RAMFJsonApp &operator=(const RAMFJsonApp &) = delete;
};

