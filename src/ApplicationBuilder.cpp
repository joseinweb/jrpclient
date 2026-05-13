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

#include "ApplicationBuilder.h"
#include "RAMFJsonApp.h"
#include "ControllerStateChangeHandler.h"
#include "thunder/ThunderInterface.h"



ApplicationBuilder &ApplicationBuilder::withThunderInterface(ThunderInterface *thunderInterface)
{
    m_thunderInterface = thunderInterface;
    return *this;
}

ApplicationBuilder &ApplicationBuilder::withEventHandler(IEventHandlerPtr handler)
{
    m_eventHandler = handler;
    return *this;
}

IApplicationControllerPtr ApplicationBuilder::build()
{
    // Create default ThunderInterface if not provided
    if (!m_thunderInterface) {
        m_thunderInterface = new ThunderInterface();
    }

    // Create default event handler if not provided
    if (!m_eventHandler) {
        m_eventHandler = std::make_shared<ControllerStateChangeHandler>();
    }

    // Create and return the application controller
    return std::make_shared<RAMFJsonApp>(m_thunderInterface, m_eventHandler);
}
