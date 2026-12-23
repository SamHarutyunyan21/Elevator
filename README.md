# Simple Qt Elevator

Simple Qt Elevator is a C++17 desktop simulator built with Qt 6 Widgets. It models a single elevator serving floors 0–10. The Armenian-language interface shows the animated elevator shaft, current floor, pending stops, passenger count, total weight, door state, and idle countdown.

## How the elevator works

1. **Register a request.** The window sends each hall call or cabin selection to `ElevatorLogic::addRequest()`. The controller tracks the two request types separately and queues each floor at most once. A request for the current floor is served immediately when the queue is empty.
2. **Choose a stop and move.** The controller normally picks the nearest queued floor. If two stops are equally close, the earlier entry in the queue wins. `stepOneFloor()` advances the cabin by one floor when the doors are closed, the emergency stop is inactive, the cabin is within its weight limit, and a stop is pending. It also checks for a request at the current floor before moving.
3. **Serve the stop.** On arrival, the controller opens the doors, processes passengers leaving on a cabin request, then simulates boarding on a hall call. Passenger counts and weights are simulated, and boarding stops before the total would exceed **500 kg**. When less than **40 kg** of capacity remains, the controller clears hall calls and keeps cabin requests. It gives priority to the nearest cabin request below the current floor, then checks for other cabin requests.
4. **Close the doors and continue.** The door timer starts at **1.5 seconds** on arrival. The hold-open button resets it to **2.5 seconds**. A separate button closes the doors early if the cabin is within its weight limit.

The **STOP** button clears pending requests and blocks movement. The next accepted floor request clears the emergency flag. After **15 minutes of inactivity** above floor 0, the controller can queue a return to floor 0 when the emergency stop is inactive and the cabin is within its weight limit. The normal movement timer then handles the return.

## How the files connect

| File | Role |
|---|---|
| [`main.cpp`](main.cpp) | Creates the Qt application, opens the `SimpleQtElevator` window, and starts the event loop. |
| [`SimpleQtElevator.h`](SimpleQtElevator.h) | Defines the main window and the `ElevatorShaftWidget` drawing widget. The window owns an `ElevatorLogic` instance, connects buttons and timers to handlers, and sends the updated model state to the labels and shaft drawing. |
| [`ElevatorLogic.h`](ElevatorLogic.h) | Contains the Qt-independent simulation model. It stores the cabin state, validates requests, schedules stops, handles movement and arrivals, simulates passenger loads, and manages door, idle, and emergency rules. |
| [`ElevatorStyles.h`](ElevatorStyles.h) | Provides Qt stylesheet strings for the labels, door controls, load indicators, and STOP button. The window applies them as the interface refreshes. |
| [`CMakeLists.txt`](CMakeLists.txt) | Sets up the C++17 build, enables Qt's automatic code generation, and links the `SimpleQtElevator` executable to `Qt6::Widgets`. |

A floor button triggers `onFloorRequested()`, which sends the request to `ElevatorLogic`. The window's movement timer calls `onMoveStep()` every **750 ms** to update the door timer or attempt a movement step. After a state change, `refreshUI()` reads the model and calls `ElevatorShaftWidget::syncState()`. A **16 ms** animation timer smooths the drawing between model updates, and a **1 second** idle timer tracks inactivity.

## Build and run

Install CMake **3.16 or later**, a **C++17** compiler, and **Qt 6 Widgets**. Keep the five project files together in the repository root. If your uploaded logic header is named `ElevatorLogic(4).h`, name the repository copy `ElevatorLogic.h` to match the include and CMake configuration.

From the repository root, configure and build the application.

```sh
cmake -S . -B build
cmake --build build
```

If CMake cannot find Qt, configure with `-DCMAKE_PREFIX_PATH=/path/to/qt-installation`, using the Qt installation for your compiler and platform.

For a single-configuration build on macOS or Linux, run `./build/SimpleQtElevator`. On Windows, run `build\SimpleQtElevator.exe` or, for a multi-configuration build, `build\Debug\SimpleQtElevator.exe` using the directory for the configuration you built.

## Try it

Call the elevator from floor 3. When it arrives and passengers board, select floor 0 from inside the cabin. Watch the pending stop, door state, and passenger count change as the elevator completes the trip.
