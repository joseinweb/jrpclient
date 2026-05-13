# RAMFJsonApp Architecture Design

## Overview

The RAMFJsonApp has been redesigned to improve **extendibility**, **testability**, and **maintainability**. The new architecture uses:

- **Interface-based design** (abstraction)
- **Dependency injection** (loose coupling)
- **Builder pattern** (flexible configuration)
- **Strategy pattern** (pluggable event handlers)

---

## Core Design Changes

### 1. **Interface-Based Architecture**

#### `IApplicationController` (include/IApplicationController.h)
Defines the contract for application lifecycle management:
- `initialize()` - Set up application
- `connectToThunder()` - Connect to Thunder framework
- `registerForEvents()` - Register event handlers
- `unRegisterForEvents()` - Unregister handlers
- `waitForTermSignal()` - Block until shutdown
- `shutdown()` - Clean up resources

**Benefit**: Multiple implementations can be created (e.g., MockApplicationController for testing, DecoratorApplicationController for logging, etc.)

#### `IEventHandler` (include/IEventHandler.h)
Defines the contract for event processing:
- `handleEvent(event, params)` - Process an event
- `getName()` - Get handler name

**Benefit**: New event handlers can be plugged in without modifying RAMFJsonApp

### 2. **Concrete Implementations**

#### `ControllerStateChangeHandler` (include/ControllerStateChangeHandler.h)
Handles DIAL controller state change events. Event processing logic is extracted from RAMFJsonApp into a focused, reusable class.

```cpp
// Easy to add new handlers:
class MyCustomHandler : public IEventHandler {
    bool handleEvent(const std::string &event, const std::string &params) override {
        // Custom event handling logic
    }
};
```

#### `RAMFJsonApp` (include/RAMFJsonApp.h)
Now implements `IApplicationController` and accepts dependencies via constructor:

```cpp
// Old design (tightly coupled):
class RAMFJsonApp {
    RAMFJsonApp();  // Creates ThunderInterface internally
    ThunderInterface *tiface;  // Hard dependency
};

// New design (loosely coupled):
class RAMFJsonApp : public IApplicationController {
    RAMFJsonApp(ThunderInterface *thunder, IEventHandlerPtr handler);
    // Dependencies injected
};
```

### 3. **Builder Pattern**

#### `ApplicationBuilder` (include/ApplicationBuilder.h)
Provides fluent API for creating configured instances:

```cpp
// Default configuration
auto app = ApplicationBuilder().build();

// Custom configuration
auto app = ApplicationBuilder()
    .withThunderInterface(customThunder)
    .withEventHandler(customHandler)
    .build();
```

**Benefits**:
- Flexible object construction
- Readable, fluent API
- Easy to add new configuration options
- Shields caller from complex initialization

---

## Extensibility Examples

### Example 1: Add New Event Handler

```cpp
// 1. Create a new handler
class PresenceChangeHandler : public IEventHandler {
public:
    bool handleEvent(const std::string &event, const std::string &params) override {
        // Handle presence events
        return true;
    }
    std::string getName() const override { return "PresenceChangeHandler"; }
};

// 2. Use it
auto handler = std::make_shared<PresenceChangeHandler>();
auto app = ApplicationBuilder()
    .withEventHandler(handler)
    .build();
```

### Example 2: Add Logging Decorator

```cpp
// Decorate any event handler to add logging
class LoggingEventHandlerDecorator : public IEventHandler {
private:
    IEventHandlerPtr m_inner;
public:
    LoggingEventHandlerDecorator(IEventHandlerPtr inner) : m_inner(inner) {}
    
    bool handleEvent(const std::string &event, const std::string &params) override {
        LOGINFO("Event: %s, Params: %s", event.c_str(), params.c_str());
        return m_inner->handleEvent(event, params);
    }
    
    std::string getName() const override { return m_inner->getName() + "-logged"; }
};
```

### Example 3: Mock for Testing

```cpp
class MockEventHandler : public IEventHandler {
public:
    std::vector<std::string> events_received;
    
    bool handleEvent(const std::string &event, const std::string &params) override {
        events_received.push_back(event);
        return true;
    }
    
    std::string getName() const override { return "MockHandler"; }
};

// In unit test:
auto mock_handler = std::make_shared<MockEventHandler>();
auto app = ApplicationBuilder()
    .withEventHandler(mock_handler)
    .build();
app->registerForEvents();
// ... trigger events ...
ASSERT_EQ(mock_handler->events_received.size(), 1);
```

---

## Migration Path

### Backward Compatibility
The singleton pattern is maintained for backward compatibility:

```cpp
// Old code still works:
RAMFJsonApp *app = RAMFJsonApp::getInstance();
app->initialize();
```

### Migration to New Design
```cpp
// New code uses interface and dependency injection:
IApplicationControllerPtr app = ApplicationBuilder().build();
app->initialize();
```

---

## Key Improvements

| Aspect | Before | After |
|--------|--------|-------|
| **Coupling** | Tight (creates own dependencies) | Loose (dependencies injected) |
| **Testability** | Difficult (singleton, hard dependencies) | Easy (mock dependencies) |
| **Extensibility** | Limited (modify RAMFJsonApp) | Open (implement interfaces) |
| **Event Handling** | Monolithic (in RAMFJsonApp) | Pluggable (separate handlers) |
| **Configuration** | Constructor parameters | Builder pattern |
| **Reusability** | Low (tightly coupled) | High (implements interfaces) |

---

## File Structure

```
include/
  ├── IApplicationController.h          (Core interface)
  ├── IEventHandler.h                   (Event handler interface)
  ├── ApplicationBuilder.h              (Builder pattern)
  ├── RAMFJsonApp.h                     (Main implementation)
  ├── ControllerStateChangeHandler.h    (Event handler implementation)
  └── ...

src/
  ├── ApplicationBuilder.cpp
  ├── RAMFJsonApp.cpp
  ├── ControllerStateChangeHandler.cpp
  ├── JRpClient.cpp                   (Updated to use builder)
  └── ...
```

---

## Future Enhancements

1. **Multi-handler Support**: Register multiple event handlers
2. **Event Filtering**: Add event filtering strategy
3. **Retry Strategy**: Pluggable retry logic for connection failures
4. **Configuration Management**: Separate configuration interface
5. **Async Event Processing**: Queue-based event processing
6. **Metrics/Monitoring**: Observer pattern for application metrics
