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

#include <memory>
#include <functional>

/**
 * @interface IApplicationController
 * @brief Abstract interface for application lifecycle and control
 *
 * Defines the core operations needed for application management, allowing
 * different implementations or decorators to be used.
 */
class IApplicationController
{
public:
    virtual ~IApplicationController() = default;

    /**
     * @brief Initialize the application controller
     * @return 0 on success, non-zero on failure
     */
    virtual int initialize() = 0;

    /**
     * @brief Establish connection to Thunder framework
     */
    virtual void connectToThunder() = 0;

    /**
     * @brief Register for Thunder events
     */
    virtual void registerForEvents() = 0;

    /**
     * @brief Unregister from Thunder events
     */
    virtual void unRegisterForEvents() = 0;

    /**
     * @brief Get current connection status
     * @return true if connected to Thunder, false otherwise
     */
    virtual bool getConnectStatus() const = 0;

    /**
     * @brief Shutdown the application controller
     */
    virtual void shutdown() = 0;

    /**
     * @brief Register a callback for connection status changes
     * @param callback Function to call when connection status changes
     */
    virtual void registerConnectStatusCallback(std::function<void(bool)> callback) = 0;

    // Prevent copying
    IApplicationController(const IApplicationController &) = delete;
    IApplicationController &operator=(const IApplicationController &) = delete;

protected:
    IApplicationController() = default;
};

using IApplicationControllerPtr = std::shared_ptr<IApplicationController>;
