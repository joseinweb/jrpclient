# Usage Guide: Extended Examples

## Quick Start

### Default Usage (New Design)
```cpp
#include "ApplicationBuilder.h"

int main() {
    // Create application with default dependencies
    auto app = ApplicationBuilder().build();
    
    // Use the application
    app->initialize();
    app->connectToThunder();
    
    do {
        std::this_thread::sleep_for(std::chrono::milliseconds(5000));
    } while (!app->getConnectStatus());
    
    app->registerForEvents();
    app->waitForTermSignal();
    app->shutdown();
    
    return 0;
}
```

### Backward Compatible (Old API)
```cpp
#include "RAMFJsonApp.h"

int main() {
    // Old singleton pattern still works
    RAMFJsonApp *app = RAMFJsonApp::getInstance();
    app->initialize();
    app->connectToThunder();
    // ... rest of code
    return 0;
}
```

---

## Creating Custom Event Handlers

### Simple Event Handler
```cpp
#include "IEventHandler.h"
#include "EventUtils.h"

class MyCustomEventHandler : public IEventHandler {
public:
    bool handleEvent(const std::string &event, 
                    const std::string &params) override {
        LOGINFO("Custom handler processing: %s", event.c_str());
        
        // Parse and process the event
        Json::Value jParams;
        if (!getParamObjectFromJsonString(params, jParams)) {
            LOGERR("Failed to parse event parameters");
            return false;
        }
        
        // Your custom logic here
        std::string customField = jParams.get("customField", "").asString();
        LOGINFO("Custom field value: %s", customField.c_str());
        
        return true;
    }
    
    std::string getName() const override { 
        return "MyCustomEventHandler"; 
    }
};

// Usage
auto handler = std::make_shared<MyCustomEventHandler>();
auto app = ApplicationBuilder()
    .withEventHandler(handler)
    .build();
```

### Multi-Event Handler
```cpp
class CompositeEventHandler : public IEventHandler {
private:
    std::vector<IEventHandlerPtr> handlers;
    
public:
    void addHandler(IEventHandlerPtr handler) {
        handlers.push_back(handler);
    }
    
    bool handleEvent(const std::string &event, 
                    const std::string &params) override {
        bool allSuccess = true;
        
        for (auto &handler : handlers) {
            if (!handler->handleEvent(event, params)) {
                LOGWARN("Handler %s failed", handler->getName().c_str());
                allSuccess = false;
            }
        }
        
        return allSuccess;
    }
    
    std::string getName() const override { return "CompositeHandler"; }
};

// Usage
auto composite = std::make_shared<CompositeEventHandler>();
composite->addHandler(std::make_shared<ControllerStateChangeHandler>());
composite->addHandler(std::make_shared<MyCustomEventHandler>());

auto app = ApplicationBuilder()
    .withEventHandler(composite)
    .build();
```

---

## Decorator Pattern Examples

### Logging Decorator
```cpp
class LoggingEventHandlerDecorator : public IEventHandler {
private:
    IEventHandlerPtr m_inner;
    
public:
    LoggingEventHandlerDecorator(IEventHandlerPtr handler) 
        : m_inner(handler) {}
    
    bool handleEvent(const std::string &event, 
                    const std::string &params) override {
        LOGINFO("[%s] Event: %s", m_inner->getName().c_str(), event.c_str());
        LOGTRACE("[%s] Params: %s", m_inner->getName().c_str(), params.c_str());
        
        bool result = m_inner->handleEvent(event, params);
        
        LOGINFO("[%s] Result: %s", 
                m_inner->getName().c_str(),
                result ? "SUCCESS" : "FAILED");
        
        return result;
    }
    
    std::string getName() const override { 
        return m_inner->getName() + "-logged"; 
    }
};

// Usage
auto handler = std::make_shared<ControllerStateChangeHandler>();
auto logged = std::make_shared<LoggingEventHandlerDecorator>(handler);
auto app = ApplicationBuilder()
    .withEventHandler(logged)
    .build();
```

### Timing Decorator
```cpp
class TimingEventHandlerDecorator : public IEventHandler {
private:
    IEventHandlerPtr m_inner;
    
public:
    TimingEventHandlerDecorator(IEventHandlerPtr handler) 
        : m_inner(handler) {}
    
    bool handleEvent(const std::string &event, 
                    const std::string &params) override {
        auto start = std::chrono::high_resolution_clock::now();
        
        bool result = m_inner->handleEvent(event, params);
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        LOGINFO("[%s] Processing took %ld ms", 
                m_inner->getName().c_str(),
                duration.count());
        
        return result;
    }
    
    std::string getName() const override { 
        return m_inner->getName() + "-timed"; 
    }
};

// Stack decorators
auto handler = std::make_shared<ControllerStateChangeHandler>();
auto timed = std::make_shared<TimingEventHandlerDecorator>(handler);
auto logged = std::make_shared<LoggingEventHandlerDecorator>(timed);
auto app = ApplicationBuilder()
    .withEventHandler(logged)
    .build();
```

### Retry Decorator
```cpp
class RetryEventHandlerDecorator : public IEventHandler {
private:
    IEventHandlerPtr m_inner;
    int m_maxRetries;
    
public:
    RetryEventHandlerDecorator(IEventHandlerPtr handler, int maxRetries = 3) 
        : m_inner(handler), m_maxRetries(maxRetries) {}
    
    bool handleEvent(const std::string &event, 
                    const std::string &params) override {
        for (int attempt = 1; attempt <= m_maxRetries; ++attempt) {
            try {
                if (m_inner->handleEvent(event, params)) {
                    return true;
                }
                LOGWARN("[%s] Attempt %d failed, retrying...", 
                        m_inner->getName().c_str(), attempt);
            } catch (const std::exception &e) {
                LOGERR("[%s] Exception on attempt %d: %s", 
                       m_inner->getName().c_str(), attempt, e.what());
            }
        }
        
        LOGERR("[%s] Failed after %d attempts", 
               m_inner->getName().c_str(), m_maxRetries);
        return false;
    }
    
    std::string getName() const override { 
        return m_inner->getName() + "-retry"; 
    }
};
```

---

## Testing with Mocks

### Unit Test Example
```cpp
#include <gtest/gtest.h>
#include "ApplicationBuilder.h"

class MockEventHandler : public IEventHandler {
public:
    struct EventCapture {
        std::string event;
        std::string params;
    };
    
    std::vector<EventCapture> captured_events;
    int handle_call_count = 0;
    
    bool handleEvent(const std::string &event, 
                    const std::string &params) override {
        handle_call_count++;
        captured_events.push_back({event, params});
        return true;
    }
    
    std::string getName() const override { return "MockHandler"; }
};

class RAMFJsonAppTest : public ::testing::Test {
protected:
    MockEventHandler *mock_handler;
    std::shared_ptr<MockEventHandler> mock_ptr;
    
    void SetUp() override {
        mock_handler = new MockEventHandler();
        mock_ptr.reset(mock_handler);
    }
};

TEST_F(RAMFJsonAppTest, EventHandlerCalledCorrectly) {
    auto app = ApplicationBuilder()
        .withEventHandler(mock_ptr)
        .build();
    
    app->initialize();
    
    // Simulate event (this would normally come from Thunder)
    // ... trigger event processing ...
    
    EXPECT_GT(mock_handler->handle_call_count, 0);
    EXPECT_GT(mock_handler->captured_events.size(), 0);
}

TEST_F(RAMFJsonAppTest, EventParametersExtracted) {
    auto app = ApplicationBuilder()
        .withEventHandler(mock_ptr)
        .build();
    
    app->initialize();
    
    // Simulate event with specific parameters
    // ... trigger event ...
    
    ASSERT_GT(mock_handler->captured_events.size(), 0);
    auto &captured = mock_handler->captured_events[0];
    EXPECT_EQ(captured.event, "expectedEventName");
}
```

---

## Advanced Patterns

### Chain of Responsibility
```cpp
class ChainEventHandler : public IEventHandler {
private:
    std::vector<IEventHandlerPtr> handlers;
    
public:
    void addHandler(IEventHandlerPtr handler) {
        handlers.push_back(handler);
    }
    
    bool handleEvent(const std::string &event, 
                    const std::string &params) override {
        // First handler that can handle it wins
        for (auto &handler : handlers) {
            if (handler->handleEvent(event, params)) {
                LOGINFO("Event handled by: %s", handler->getName().c_str());
                return true;  // Stop processing
            }
        }
        
        LOGWARN("No handler could process event: %s", event.c_str());
        return false;
    }
    
    std::string getName() const override { return "ChainHandler"; }
};
```

### Event Filter
```cpp
class FilteredEventHandler : public IEventHandler {
private:
    IEventHandlerPtr m_inner;
    std::set<std::string> m_acceptedEvents;
    
public:
    FilteredEventHandler(IEventHandlerPtr handler) : m_inner(handler) {}
    
    void addAcceptedEvent(const std::string &event) {
        m_acceptedEvents.insert(event);
    }
    
    bool handleEvent(const std::string &event, 
                    const std::string &params) override {
        if (m_acceptedEvents.find(event) == m_acceptedEvents.end()) {
            LOGTRACE("Event filtered out: %s", event.c_str());
            return true;  // Silently ignore
        }
        
        return m_inner->handleEvent(event, params);
    }
    
    std::string getName() const override { 
        return m_inner->getName() + "-filtered"; 
    }
};

// Usage
auto filtered = std::make_shared<FilteredEventHandler>(
    std::make_shared<ControllerStateChangeHandler>()
);
filtered->addAcceptedEvent("1030.statechange");

auto app = ApplicationBuilder()
    .withEventHandler(filtered)
    .build();
```

---

## Configuration Examples

### Production Configuration
```cpp
auto productionApp = ApplicationBuilder()
    .withEventHandler(std::make_shared<ControllerStateChangeHandler>())
    .build();
productionApp->initialize();
```

### Debug Configuration
```cpp
auto debugHandler = std::make_shared<ControllerStateChangeHandler>();
auto loggingDecorator = std::make_shared<LoggingEventHandlerDecorator>(debugHandler);
auto timingDecorator = std::make_shared<TimingEventHandlerDecorator>(loggingDecorator);

auto debugApp = ApplicationBuilder()
    .withEventHandler(timingDecorator)
    .build();
debugApp->initialize();
```

### Testing Configuration
```cpp
auto mockHandler = std::make_shared<MockEventHandler>();
auto testApp = ApplicationBuilder()
    .withEventHandler(mockHandler)
    .build();
testApp->initialize();
```

---

## Best Practices

1. **Always use interfaces** - Code against IApplicationController and IEventHandler
2. **Inject dependencies** - Don't create objects inside classes
3. **Use builders** - For complex configurations
4. **Decorate for cross-cutting concerns** - Logging, timing, retries
5. **Keep handlers focused** - Single responsibility principle
6. **Test with mocks** - Use MockEventHandler for unit tests
7. **Document your handlers** - Explain what events they handle

---

## Common Mistakes to Avoid

```cpp
// ❌ WRONG: Creating dependencies inside
class MyHandler : public IEventHandler {
    MyHandler() {
        logger = new Logger();  // Hard dependency
    }
};

// ✅ RIGHT: Injecting dependencies
class MyHandler : public IEventHandler {
    MyHandler(LoggerPtr logger) : m_logger(logger) {}
};

// ❌ WRONG: Casting away const
auto app = const_cast<RAMFJsonApp*>(getApp());

// ✅ RIGHT: Using interfaces
IApplicationControllerPtr app = getApp();

// ❌ WRONG: Tight coupling in main
RAMFJsonApp::getInstance()->initialize();

// ✅ RIGHT: Using builder pattern
auto app = ApplicationBuilder().build();
app->initialize();
```
