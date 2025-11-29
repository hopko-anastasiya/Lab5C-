#include <iostream>
#include <string>
#include <future>
#include <chrono>
#include <thread>
#include <syncstream>
#include <vector>

using namespace std;
using namespace std::chrono;

using ComputationResult = future<void>;
using Clock = high_resolution_clock;

void compute_sync(const string& name, int duration_seconds) {
    this_thread::sleep_for(seconds(duration_seconds));

    osyncstream(cout) << "Completed: " << name << " (" << duration_seconds << "s) in thread: " << this_thread::get_id() << endl;
}

void slow(const string& name) { compute_sync(name, 7); }
void quick(const string& name) { compute_sync(name, 1); }

void work() {
    auto start_time = Clock::now();

    osyncstream(cout) << "Starting work in Main thread ID: " << this_thread::get_id() << endl;

    ComputationResult f_A1 = async(launch::async, [] { slow("A1"); });
    ComputationResult f_A2 = async(launch::async, [] { slow("A2"); });
    ComputationResult f_B1 = async(launch::async, [&f_A1] { f_A1.get(); quick("B1"); });
    ComputationResult f_B3 = async(launch::async, [&f_A2] { f_A2.get(); quick("B3"); });

    this_thread::sleep_for(seconds(7));

    quick("B2");

    f_B1.get();
    quick("C");

    ComputationResult f_D = async(launch::async, [&f_B3] { f_B3.get(); quick("D"); });
    f_D.get();

    auto end_time = Clock::now();
    duration<double> total_duration = end_time - start_time;

    osyncstream(cout) << "\nTotal execution time: " << total_duration.count() << " seconds. Work is done!\n" << endl;
}

int main() {
    try {
        work();
    }
    catch (const future_error& e) {
        cerr << "\nFATAL ERROR (future_error): " << e.what() << endl;
        if (e.code() == future_errc::future_already_retrieved) {
            cerr << "This typically means get() was called more than once on a std::future object." << endl;
        }
    }
    catch (const exception& e) {
        cerr << "\nFATAL ERROR (std::exception): " << e.what() << endl;
    }
    catch (...) {
        cerr << "\nFATAL ERROR: An unknown error occurred." << endl;
    }
    return 0;
}