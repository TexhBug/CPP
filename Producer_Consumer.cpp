#include <bits/stdc++.h>
using namespace std;

class FileWriter {
private:
    mutex mtx;
    thread worker;
    vector<string> buffer;
    int maxBufferCapacity;
    bool isRunning;
    condition_variable dataPersisted;
    condition_variable unloadBuffer;

    void persistToFile() {
        while (true) {
            unique_lock<mutex> lock(mtx);
            unloadBuffer.wait_for(lock, chrono::seconds(2), [this] {
                return !buffer.empty() || !isRunning;
            });

            if (!isRunning && buffer.empty())
                break;

            if (!buffer.empty()) {
                for (auto &data : buffer) {
                    cout << data << endl;
                }
                buffer.clear();
                dataPersisted.notify_all();
            }
        }
    }

public:
    FileWriter(int maxBufferCapacity)
        : maxBufferCapacity(maxBufferCapacity),
          isRunning(true),
          worker(&FileWriter::persistToFile, this) {}

    ~FileWriter() {
        {
            lock_guard<mutex> lock(mtx);
            isRunning = false;
        }
        unloadBuffer.notify_all();
        if (worker.joinable())
            worker.join();
    }

    void writeToFile(vector<string> fileData, int threadNo) {
        unique_lock<mutex> lock(mtx);

        for (auto &data : fileData) {
            buffer.push_back(data);
        }

        if (buffer.size() >= maxBufferCapacity)
            unloadBuffer.notify_one();

        dataPersisted.wait(lock, [this] {
            return buffer.empty();
        });

        cout << "Data persisted in file: " << threadNo << endl;
    }
};

int main() {
    FileWriter fw(10);
    vector<thread> threads;

    for (int i = 0; i < 10; ++i) {
        threads.emplace_back([&fw](int i) {
            vector<string> data;
            for (int j = 0; j < 5; ++j) {
                string s = "Row_" + to_string(i) + "_Col_" + to_string(j);
                data.push_back(s);
            }
            fw.writeToFile(data, i);
        }, i);
    }

    for (auto &t : threads)
        if (t.joinable())
            t.join();

    return 0;
}
