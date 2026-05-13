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
#include <memory>


/**
 * @interface IEventHandler
 * @brief Abstract interface for handling controller state change events
 * 
 * Allows different event processing strategies to be plugged in without
 * modifying the main application logic.
 */
class IEventHandler
{
public:
    virtual ~IEventHandler() = default;

    /**
     * @brief Handle a controller state change event
     * @param event The event identifier
     * @param params JSON string containing event parameters
     * @return true if event was processed successfully, false otherwise
     */
    virtual bool handleEvent(const std::string &event, const std::string &params) = 0;

    /**
     * @brief Get a human-readable name for this handler
     * @return Handler name
     */
    virtual std::string getName() const = 0;

    // Prevent copying
    IEventHandler(const IEventHandler &) = delete;
    IEventHandler &operator=(const IEventHandler &) = delete;

protected:
    IEventHandler() = default;
};

using IEventHandlerPtr = std::shared_ptr<IEventHandler>;
