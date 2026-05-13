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

#include <iostream>
#include <chrono>
#include <random>
#include <memory>
#include <thread>
#include <string>

#include "IApplicationController.h"
#include "ApplicationBuilder.h"
#include "EventUtils.h"

// Global debug variables - check environment variable or command line flag
bool debug = (getenv("SMDEBUG") != NULL);
bool tdebug = (getenv("SMDEBUG") != NULL);
bool traceEnabled = (getenv("SMDEBUG") != NULL && std::string(getenv("SMDEBUG")) == "TRACE");

static const char *VERSION = "2.0.0";

#ifndef GIT_SHORT_SHA
#define GIT_SHORT_SHA "unknown"
#endif

int main(int argc, char *argv[])
{
    LOGINFO("JRpClient: %s (%s)", VERSION, GIT_SHORT_SHA);

    // Parse command-line arguments
    if (argc > 1)
    {
        for (int i = 1; i < argc; i++)
        {
            std::string arg = argv[i];
            if (arg == "--enable-debug")
            {
                debug = true;
                tdebug = true;
                LOGINFO("Debug mode enabled");
            }
            else if (arg == "--enable-trace")
            {
                traceEnabled = true;
                LOGINFO("Trace logging enabled");
            }
            else
            {
                LOGERR("Invalid argument %s. Usage: %s [--enable-debug] [--enable-trace]", arg.c_str(), argv[0]);
                return -1;
            }
        }
    }

    // Build application with default dependencies
    IApplicationControllerPtr app = ApplicationBuilder().build();

    if (!app)
    {
        LOGERR("Failed to create application controller");
        return -1;
    }

    // Initialize the application
    if (!app->initialize())
    {
        LOGERR("Failed to initialize application");
        return -1;
    }

    // Connect to Thunder and wait for connection
    do
    {
        app->connectToThunder();
        LOGINFO("Waiting for connection status");
        std::this_thread::sleep_for(std::chrono::milliseconds(5000));
    } while (!app->getConnectStatus());

    // Register for events and wait for termination
    app->registerForEvents();

    app->shutdown();

    LOGINFO("Application terminated");
    return 0;
}
