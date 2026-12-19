#include "models/ParkingLot.h"

#include <algorithm>
#include <sstream>
#include <vector>

namespace {

bool hasForbiddenCsvChar(const std::string& text) {
    return text.find(',') != std::string::npos ||
           text.find('\n') != std::string::npos ||
           text.find('\r') != std::string::npos;
}

std::string sanitizeForCsv(std::string text) {
    for (char& ch : text) {
        if (ch == ',' || ch == '\n' || ch == '\r') {
            ch = ' ';
        }
    }
    return text;
}

bool parseStrictInt(const std::string& text, int& out) {
    if (text.empty()) {
        return false;
    }
    try {
        std::size_t pos = 0;
        int value = std::stoi(text, &pos);
        if (pos != text.size()) {
            return false;
        }
        out = value;
        return true;
    } catch (...) {
        return false;
    }
}

bool isValidLotStatusToken(const std::string& token) {
    return token == "Available" || token == "Full" || token == "Closed";
}

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) {
        parts.push_back(field);
    }
    if (!line.empty() && line.back() == ',') {
        parts.push_back("");
    }
    return parts;
}

ParkingLot makeInvalidLot() {
    return ParkingLot("", "", 0, 0, "", LotStatus::Closed);
}

}  // namespace

ParkingLot::ParkingLot(std::string lotId,
                       std::string name,
                       int capacity,
                       int availableSpaces,
                       std::string zoneType,
                       LotStatus status)
    : lotId_(std::move(lotId)),
      name_(std::move(name)),
      capacity_(capacity > 0 ? capacity : 0),
      availableSpaces_(0),
      zoneType_(std::move(zoneType)),
      status_(status) {
    if (availableSpaces < 0) {
        availableSpaces_ = 0;
    } else if (availableSpaces > capacity_) {
        availableSpaces_ = capacity_;
    } else {
        availableSpaces_ = availableSpaces;
    }

    if (status_ != LotStatus::Closed) {
        status_ = (availableSpaces_ == 0) ? LotStatus::Full : LotStatus::Available;
    }
}

const std::string& ParkingLot::getLotId() const {
    return lotId_;
}

const std::string& ParkingLot::getName() const {
    return name_;
}

int ParkingLot::getCapacity() const {
    return capacity_;
}

int ParkingLot::getAvailableSpaces() const {
    return availableSpaces_;
}

const std::string& ParkingLot::getZoneType() const {
    return zoneType_;
}

LotStatus ParkingLot::getStatus() const {
    return status_;
}

std::string ParkingLot::getId() const {
    return lotId_;
}

bool ParkingLot::updateAvailability(int delta) {
    if (status_ == LotStatus::Closed || delta == 0) {
        return false;
    }
    const long long next = static_cast<long long>(availableSpaces_) +
                           static_cast<long long>(delta);
    if (next < 0 || next > static_cast<long long>(capacity_)) {
        return false;
    }
    availableSpaces_ = static_cast<int>(next);
    status_ = (availableSpaces_ == 0) ? LotStatus::Full : LotStatus::Available;
    return true;
}

bool ParkingLot::correctLotCount(int count) {
    if (count < 0 || count > capacity_) {
        return false;
    }
    availableSpaces_ = count;
    if (status_ != LotStatus::Closed) {
        status_ = (availableSpaces_ == 0) ? LotStatus::Full : LotStatus::Available;
    }
    return true;
}

bool ParkingLot::isFull() const {
    return availableSpaces_ == 0;
}

bool ParkingLot::isClosed() const {
    return status_ == LotStatus::Closed;
}

bool ParkingLot::close() {
    if (status_ == LotStatus::Closed) {
        return false;
    }
    status_ = LotStatus::Closed;
    return true;
}

bool ParkingLot::reopen() {
    if (status_ != LotStatus::Closed) {
        return false;
    }
    status_ = (availableSpaces_ == 0) ? LotStatus::Full : LotStatus::Available;
    return true;
}

std::string ParkingLot::toCsv() const {
    std::ostringstream oss;
    oss << sanitizeForCsv(lotId_) << ','
        << sanitizeForCsv(name_) << ','
        << capacity_ << ','
        << availableSpaces_ << ','
        << sanitizeForCsv(zoneType_) << ','
        << enumName(status_);
    return oss.str();
}

ParkingLot ParkingLot::fromCsv(const std::string& line) {
    std::string cleaned = line;
    if (!cleaned.empty() && cleaned.back() == '\r') {
        cleaned.pop_back();
    }
    if (cleaned.empty() || cleaned.find('\n') != std::string::npos ||
        cleaned.find('\r') != std::string::npos) {
        return makeInvalidLot();
    }

    const std::vector<std::string> fields = splitCsvLine(cleaned);
    if (fields.size() != 6) {
        return makeInvalidLot();
    }

    if (fields[0].empty() || fields[1].empty() || fields[4].empty()) {
        return makeInvalidLot();
    }
    if (hasForbiddenCsvChar(fields[0]) ||
        hasForbiddenCsvChar(fields[1]) ||
        hasForbiddenCsvChar(fields[4]) ||
        hasForbiddenCsvChar(fields[5])) {
        return makeInvalidLot();
    }

    int capacity = 0;
    int available = 0;
    if (!parseStrictInt(fields[2], capacity) ||
        !parseStrictInt(fields[3], available) ||
        capacity <= 0 || available < 0 || available > capacity) {
        return makeInvalidLot();
    }

    if (!isValidLotStatusToken(fields[5])) {
        return makeInvalidLot();
    }

    LotStatus status = LotStatus::Available;
    try {
        status = lotStatusFromString(fields[5]);
    } catch (...) {
        return makeInvalidLot();
    }

    return ParkingLot(fields[0], fields[1], capacity, available, fields[4], status);
}