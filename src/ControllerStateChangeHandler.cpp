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

#include "ControllerStateChangeHandler.h"
#include "EventUtils.h"
#include "thunder/ProtocolHandler.h"
#include "json/json.h"



bool ControllerStateChangeHandler::handleEvent(const std::string &event, const std::string &params)
{
    LOGINFO("Received Controller State Change Event: %s with params: %s", event.c_str(), params.c_str());
    return processStateChangeParams(params);
}

bool ControllerStateChangeHandler::processStateChangeParams(const std::string &params)
{
    std::string callsign, state;
    Json::Value jParams;

    if (!getParamObjectFromJsonString(params, jParams)) {
        LOGERR("Failed to parse params JSON: %s", params.c_str());
        return false;
    }

    callsign = jParams.get("callsign", "").asString();
    if (callsign.empty()) {
        LOGERR("Failed to extract callsign from params: %s", params.c_str());
        return false;
    }
    LOGTRACE("Extracted callsign: %s", callsign.c_str());

    state = jParams.get("state", "").asString();
    if (state.empty()) {
        LOGERR("Failed to extract state from params: %s", params.c_str());
        return false;
    }
    LOGTRACE("Extracted state: %s", state.c_str());

    return true;
}
