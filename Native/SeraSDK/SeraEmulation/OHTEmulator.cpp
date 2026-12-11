//
// OHTEmulator.cpp
//
// Library: SeraEmulation
// Package: SeraSDK
// Module:  SeraEmulation
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraEmulation.h"
#include "OHTEmulator.h"

#include <E1Base/E1Consts.h>

#include <SeraBase/SeraLayout.h>

#include <algorithm>
#include <chrono>

using namespace Sera;

OHTEmulator::OHTEmulator()
    : _lock()
    , _layout()
    , _speed(0)
    , _vehicles()
    , _running(false)
    , _thread()
{
}

OHTEmulator::~OHTEmulator()
{
    stop();
}

void OHTEmulator::process(int32 elapsedMilliseconds)
{
    B1AutoLock al(_lock);
    for (auto& vehicle : _vehicles) {
        VehicleState& state = vehicle.second;
        if (state._nextLocationID == Ella::E1Consts::ID_INVALID) {
            state._frontSensor = false;
            continue;
        }
        bool blocked = false;
        for (const auto& other : _vehicles) {
            if (other.first != vehicle.first && other.second._locationID == state._nextLocationID) {
                blocked = true;
                break;
            }
        }
        state._frontSensor = blocked;
        if (blocked) {
            continue;
        }
        state._progress += _speed * elapsedMilliseconds / 1000;
        const SeraLocation* next = _layout->findLocation(state._nextLocationID);
        if (nullptr == next || state._progress >= next->length()) {
            state._locationID = state._nextLocationID;
            state._nextLocationID = Ella::E1Consts::ID_INVALID;
            state._progress = 0;
            for (const auto& other : _vehicles) {
                if (other.first != vehicle.first && other.second._locationID == state._locationID) {
                    B1LOG("overlap: location_id[%d], site_worker_ids[%d, %d]", state._locationID, vehicle.first, other.first);
                }
            }
        }
    }
}

bool OHTEmulator::start(std::shared_ptr<const SeraLayout> layout, int32 speed)
{
    if (_running || nullptr == layout || speed <= 0) {
        return false;
    }
    {
        B1AutoLock al(_lock);
        _layout = layout;
        _speed = speed;
    }
    _running = true;
    _thread = std::thread([this]() {
        auto last = std::chrono::steady_clock::now();
        while (_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(CONSTS_PROCESS_INTERVAL));
            auto now = std::chrono::steady_clock::now();
            process(static_cast<int32>(std::chrono::duration_cast<std::chrono::milliseconds>(now - last).count()));
            last = now;
        }
    });
    return true;
}

void OHTEmulator::stop()
{
    _running = false;
    if (_thread.joinable()) {
        _thread.join();
    }
}

bool OHTEmulator::addVehicle(int32 siteWorkerID, int32 locationID)
{
    B1AutoLock al(_lock);
    if (nullptr == _layout || nullptr == _layout->findLocation(locationID) || _vehicles.find(siteWorkerID) != _vehicles.end()) {
        return false;
    }
    VehicleState state;
    state._locationID = locationID;
    _vehicles[siteWorkerID] = state;
    return true;
}

bool OHTEmulator::moveTo(int32 siteWorkerID, int32 nextLocationID)
{
    B1AutoLock al(_lock);
    auto itr = _vehicles.find(siteWorkerID);
    if (itr == _vehicles.end() || itr->second._nextLocationID != Ella::E1Consts::ID_INVALID) {
        return false;
    }
    const SeraLocation* current = _layout->findLocation(itr->second._locationID);
    if (nullptr == current) {
        return false;
    }
    const auto& nextLocationIDs = current->nextLocationIDs();
    if (std::find(nextLocationIDs.begin(), nextLocationIDs.end(), nextLocationID) == nextLocationIDs.end()) {
        B1LOG("not a next location: site_worker_id[%d], location_id[%d], next_location_id[%d]", siteWorkerID, itr->second._locationID, nextLocationID);
        return false;
    }
    itr->second._nextLocationID = nextLocationID;
    itr->second._progress = 0;
    return true;
}

bool OHTEmulator::vehicleState(int32 siteWorkerID, VehicleState* state) const
{
    B1AutoLock al(_lock);
    auto itr = _vehicles.find(siteWorkerID);
    if (itr == _vehicles.end()) {
        return false;
    }
    *state = itr->second;
    return true;
}

auto OHTEmulator::vehicles() const -> std::map<int32, VehicleState>
{
    B1AutoLock al(_lock);
    return _vehicles;
}
