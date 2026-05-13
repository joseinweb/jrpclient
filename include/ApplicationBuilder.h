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
#include "IApplicationController.h"
#include "IEventHandler.h"


class ThunderInterface;


/**
 * @class ApplicationBuilder
 * @brief Builder class for creating configured IApplicationController instances
 * 
 * Provides a fluent interface for constructing application instances with
 * custom dependencies and configuration.
 * 
 * Usage:
 *   auto app = ApplicationBuilder()
 *       .withThunderInterface(customThunder)
 *       .withEventHandler(customHandler)
 *       .build();
 */
class ApplicationBuilder
{
public:
    ApplicationBuilder() = default;
    ~ApplicationBuilder() = default;

    /**
     * @brief Set custom ThunderInterface
     * @param thunderInterface Pointer to ThunderInterface (builder takes ownership)
     * @return Reference to this builder for chaining
     */
    ApplicationBuilder &withThunderInterface(ThunderInterface *thunderInterface);

    /**
     * @brief Set custom event handler
     * @param handler Event handler instance
     * @return Reference to this builder for chaining
     */
    ApplicationBuilder &withEventHandler(IEventHandlerPtr handler);

    /**
     * @brief Build the application controller with configured dependencies
     * @return Shared pointer to configured IApplicationController
     */
    IApplicationControllerPtr build();

private:
    ThunderInterface *m_thunderInterface = nullptr;
    IEventHandlerPtr m_eventHandler = nullptr;

    // Prevent copying
    ApplicationBuilder(const ApplicationBuilder &) = delete;
    ApplicationBuilder &operator=(const ApplicationBuilder &) = delete;
};
