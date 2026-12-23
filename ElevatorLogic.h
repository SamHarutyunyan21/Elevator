#ifndef ELEVATORLOGIC_H
#define ELEVATORLOGIC_H

#include <vector>
#include <algorithm>
#include <cstdlib>
#include <random>

class ElevatorLogic {
public:
    static constexpr int MIN_FLOOR = 0;
    static constexpr int MAX_FLOOR = 10;
    static constexpr int MAX_WEIGHT = 500;
    static constexpr int FULL_WEIGHT_THRESHOLD = 500;
    static constexpr int MIN_PERSON_WEIGHT = 40;
    static constexpr int IDLE_TIMEOUT_MS = 15 * 60 * 1000;

private:
    int currentFloor;
    int targetFloor;
    int currentWeight;
    int passengerCount;
    bool isDoorOpen;
    bool isEmergencyStop;
    int idleElapsedMs;
    int doorHoldTimerMs;

    std::vector<int> floorQueue;
    std::vector<int> passengerWeights;
    bool outsideCallPending[MAX_FLOOR + 1];
    bool insideCallPending[MAX_FLOOR + 1];

    mutable std::mt19937 rng;

    int generateRandomPersonWeight() const {
        std::uniform_int_distribution<int> dist(MIN_PERSON_WEIGHT, 120);
        return dist(rng);
    }

    int generateRandomWaitingPeople() const {
        std::uniform_int_distribution<int> dist(1, 5);
        return dist(rng);
    }

    void recalculateWeightAndCount() {
        int sum = 0;
        for (int w : passengerWeights) {
            sum += w;
        }
        currentWeight = std::max(0, sum);
        passengerCount = static_cast<int>(passengerWeights.size());
    }

    void clearAllPassengers() {
        passengerWeights.clear();
        currentWeight = 0;
        passengerCount = 0;
    }

    void removePassengers(int count) {
        int actual = std::min<int>(count, static_cast<int>(passengerWeights.size()));
        for (int i = 0; i < actual; ++i) {
            passengerWeights.pop_back();
        }
        recalculateWeightAndCount();
    }

    int getNextInsideFloorWhenFull() const {
        for (int f = currentFloor - 1; f >= MIN_FLOOR; --f) {
            if (insideCallPending[f]) {
                return f;
            }
        }

        int bestFloor = -1;
        int bestDist = MAX_FLOOR - MIN_FLOOR + 1;
        for (int f = MIN_FLOOR; f <= MAX_FLOOR; ++f) {
            if (insideCallPending[f]) {
                int dist = std::abs(f - currentFloor);
                if (dist < bestDist) {
                    bestDist = dist;
                    bestFloor = f;
                }
            }
        }
        return bestFloor;
    }

    bool hasCallAtCurrentFloor() const {
        return outsideCallPending[currentFloor] ||
               insideCallPending[currentFloor] ||
               isFloorInQueue(currentFloor);
    }

    void pruneOutsideOnlyFloorsWhenNoRoom() {
        if (hasRoomForAnotherPassenger()) {
            return;
        }

        for (int f = MIN_FLOOR; f <= MAX_FLOOR; ++f) {
            outsideCallPending[f] = false;
        }

        floorQueue.erase(
            std::remove_if(floorQueue.begin(), floorQueue.end(),
                           [this](int f) { return !insideCallPending[f]; }),
            floorQueue.end()
        );
    }

public:
    ElevatorLogic()
        : currentFloor(0),
          targetFloor(0),
          currentWeight(0),
          passengerCount(0),
          isDoorOpen(false),
          isEmergencyStop(false),
          idleElapsedMs(0),
          doorHoldTimerMs(0),
          rng(std::random_device{}()) {
        for (int i = MIN_FLOOR; i <= MAX_FLOOR; ++i) {
            outsideCallPending[i] = false;
            insideCallPending[i] = false;
        }
    }

    bool isValidFloor(int floor) const {
        return floor >= MIN_FLOOR && floor <= MAX_FLOOR;
    }

    bool isOverloaded() const {
        return currentWeight > MAX_WEIGHT;
    }

    bool hasRoomForAnotherPassenger() const {
        return currentWeight + MIN_PERSON_WEIGHT <= MAX_WEIGHT;
    }

    bool isFull() const {
        return currentWeight >= FULL_WEIGHT_THRESHOLD || !hasRoomForAnotherPassenger();
    }

    bool canAcceptOutsideCall() const {
        return !isFull() && !isOverloaded() && hasRoomForAnotherPassenger();
    }

    bool hasPassengers() const {
        return passengerCount > 0;
    }

    bool canPressInsideButtons() const {
        return hasPassengers() && !isOverloaded();
    }

    bool isFloorInQueue(int floor) const {
        return std::find(floorQueue.begin(), floorQueue.end(), floor) != floorQueue.end();
    }

    bool canMove() const {
        return !isDoorOpen && !isEmergencyStop && !isOverloaded() && !floorQueue.empty();
    }

    void resetIdleTimer() {
        idleElapsedMs = 0;
    }

    void advanceIdleTime(int deltaMs) {
        if (currentFloor == MIN_FLOOR) {
            idleElapsedMs = 0;
            return;
        }
        if (deltaMs > 0) {
            idleElapsedMs += deltaMs;
        }
    }

    bool isIdleTimeoutReached() const {
        return currentFloor != MIN_FLOOR && idleElapsedMs >= IDLE_TIMEOUT_MS;
    }

    bool returnToGroundIfIdle() {
        resetIdleTimer();
        isDoorOpen = false;
        doorHoldTimerMs = 0;

        if (isEmergencyStop || isOverloaded()) {
            return false;
        }

        if (currentFloor != MIN_FLOOR && !isFloorInQueue(MIN_FLOOR)) {
            floorQueue.push_back(MIN_FLOOR);
            targetFloor = MIN_FLOOR;
            return true;
        }
        return false;
    }

    bool addRequest(int floor, bool isOutsideCall) {
        if (!isValidFloor(floor) || isOverloaded()) {
            return false;
        }
        if (isOutsideCall && !canAcceptOutsideCall()) {
            return false;
        }
        if (!isOutsideCall && !hasPassengers()) {
            return false;
        }

        resetIdleTimer();
        if (isEmergencyStop) {
            isEmergencyStop = false;
        }

        if (isOutsideCall) {
            outsideCallPending[floor] = true;
        } else {
            insideCallPending[floor] = true;
        }

        if (floor == currentFloor && floorQueue.empty()) {
            handleArrivalAtCurrentFloor();
            return true;
        }

        if (!isFloorInQueue(floor)) {
            floorQueue.push_back(floor);
            return true;
        }
        return true;
    }

    void handleArrivalAtCurrentFloor() {
        isDoorOpen = true;
        doorHoldTimerMs = 1500;

        if (insideCallPending[currentFloor]) {
            insideCallPending[currentFloor] = false;

            if (!passengerWeights.empty()) {
                if (currentFloor == 0) {
                    clearAllPassengers();
                } else if (currentFloor == 1) {
                    if (insideCallPending[0]) {
                        int total = static_cast<int>(passengerWeights.size());
                        if (total > 1) {
                            int exitingAtOne = std::min<int>(total - 1, generateRandomWaitingPeople());
                            removePassengers(exitingAtOne);
                        } else {
                            removePassengers(1);
                        }
                    } else {
                        clearAllPassengers();
                    }
                } else {
                    int exiting = std::min<int>(static_cast<int>(passengerWeights.size()),
                                               generateRandomWaitingPeople());
                    removePassengers(exiting);
                }
            }
        }

        if (outsideCallPending[currentFloor]) {
            outsideCallPending[currentFloor] = false;
            if (hasRoomForAnotherPassenger()) {
                int entering = generateRandomWaitingPeople();
                for (int i = 0; i < entering; ++i) {
                    if (!hasRoomForAnotherPassenger()) {
                        break;
                    }
                    int w = generateRandomPersonWeight();
                    if (currentWeight + w <= MAX_WEIGHT) {
                        passengerWeights.push_back(w);
                        recalculateWeightAndCount();
                    } else {
                        break;
                    }
                }
            }
        }

        pruneOutsideOnlyFloorsWhenNoRoom();
    }

    bool relieveOverloadIfNeeded() {
        if (isOverloaded() && !passengerWeights.empty()) {
            removePassengers(1);
            return true;
        }
        return false;
    }

    bool updateDoorTimer(int deltaMs) {
        if (!isDoorOpen || isEmergencyStop) {
            return false;
        }
        if (isOverloaded()) {
            relieveOverloadIfNeeded();
            return false;
        }
        if (doorHoldTimerMs > 0) {
            doorHoldTimerMs -= deltaMs;
            if (doorHoldTimerMs <= 0) {
                doorHoldTimerMs = 0;
                isDoorOpen = false;
                return true;
            }
        }
        return false;
    }

    int getClosestFloor() const {
        if (isFull()) {
            int insideTarget = getNextInsideFloorWhenFull();
            if (insideTarget != -1) {
                return insideTarget;
            }
        }

        int closest = floorQueue[0];
        int minDistance = std::abs(closest - currentFloor);

        for (size_t i = 1; i < floorQueue.size(); ++i) {
            int dist = std::abs(floorQueue[i] - currentFloor);
            if (dist < minDistance) {
                minDistance = dist;
                closest = floorQueue[i];
            }
        }
        return closest;
    }

    bool removeFloorIfPresent(int floor) {
        auto it = std::find(floorQueue.begin(), floorQueue.end(), floor);
        if (it != floorQueue.end()) {
            floorQueue.erase(it);
            return true;
        }
        return false;
    }

    bool stepOneFloor(int &directionOut) {
        directionOut = 0;
        pruneOutsideOnlyFloorsWhenNoRoom();

        if (!canMove()) {
            return false;
        }

        resetIdleTimer();

        if (hasCallAtCurrentFloor()) {
            removeFloorIfPresent(currentFloor);
            targetFloor = currentFloor;
            handleArrivalAtCurrentFloor();
            return true;
        }

        targetFloor = getClosestFloor();

        if (currentFloor < targetFloor) {
            currentFloor += 1;
            directionOut = 1;
        } else if (currentFloor > targetFloor) {
            currentFloor -= 1;
            directionOut = -1;
        }

        if (hasCallAtCurrentFloor()) {
            removeFloorIfPresent(currentFloor);
            targetFloor = currentFloor;
            handleArrivalAtCurrentFloor();
            return true;
        }

        return false;
    }

    void holdOpenDoors() {
        resetIdleTimer();
        isDoorOpen = true;
        doorHoldTimerMs = 2500;
    }

    void closeDoors() {
        resetIdleTimer();
        if (!isOverloaded()) {
            isDoorOpen = false;
            doorHoldTimerMs = 0;
        }
    }

    void emergencyStop() {
        resetIdleTimer();
        isEmergencyStop = true;
        floorQueue.clear();
        targetFloor = currentFloor;
        for (int i = MIN_FLOOR; i <= MAX_FLOOR; ++i) {
            outsideCallPending[i] = false;
            insideCallPending[i] = false;
        }
    }

    int getCurrentFloor() const { return currentFloor; }
    int getTargetFloor() const { return targetFloor; }
    int getCurrentWeight() const { return currentWeight; }
    int getMaxWeight() const { return MAX_WEIGHT; }
    int getPassengerCount() const { return passengerCount; }
    bool getIsDoorOpen() const { return isDoorOpen; }
    bool getIsEmergencyStop() const { return isEmergencyStop; }
    int getIdleElapsedMs() const { return idleElapsedMs; }
    const std::vector<int> &getQueue() const { return floorQueue; }
};

#endif
