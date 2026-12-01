#pragma once
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "distance.h"

enum class OpType { Insert, Delete };

struct LogRecord {
    long seq;
    OpType op;
    int id;
    Vector vec;
};

class WriteAheadLog {
public:
    explicit WriteAheadLog(const std::string& path) : path_(path) {
        // If the file already exists, find the last sequence number so that new entries continue from there
        for (const LogRecord& r : readAll()) {
            lastSeq_ = r.seq;
        }

        out_.open(path_, std::ios::app);
        if (!out_) {
            throw std::runtime_error("cannot open log file: " + path_);
        }
        // 17 digits lets a double be written and read back EXACTLY.
        out_ << std::setprecision(17);
    }

    ~WriteAheadLog() {
        if (out_.is_open()) {
            out_.flush();
            out_.close();
        }
    }

    WriteAheadLog(const WriteAheadLog&) = delete;
    WriteAheadLog& operator=(const WriteAheadLog&) = delete;

    void logInsert(int id, const Vector& v) {
        long seq = lastSeq_ + 1;
        out_ << seq << " INSERT " << id << " " << v.size();
        for (double x : v) {
            out_ << " " << x;
        }
        out_ << "\n";
        finishLine(seq);
    }

    void logDelete(int id) {
        long seq = lastSeq_ + 1;
        out_ << seq << " DELETE " << id << "\n";
        finishLine(seq);
    }

    std::vector<LogRecord> readAll() const {
        std::vector<LogRecord> records;
        std::ifstream in(path_);
        if (!in) {
            return records;
        }

        std::string line;
        while (std::getline(in, line)) {
            std::istringstream iss(line);
            LogRecord rec;
            std::string opName;
            if (!(iss >> rec.seq >> opName >> rec.id)) {
                break;
            }

            if (opName == "INSERT") {
                size_t n = 0;
                if (!(iss >> n)) break;
                rec.op = OpType::Insert;
                for (size_t i = 0; i < n; ++i) {
                    double x;
                    if (!(iss >> x)) return records;
                    rec.vec.push_back(x);
                }
            } else if (opName == "DELETE") {
                rec.op = OpType::Delete;
            } else {
                break;
            }
            records.push_back(rec);
        }
        return records;
    }

private:
    void finishLine(long seq) {
        out_.flush();
        if (!out_) {
            throw std::runtime_error("failed to write to log file: " + path_);
        }
        lastSeq_ = seq;
    }
    std::string path_;
    std::ofstream out_;
    long lastSeq_ = 0;
};
