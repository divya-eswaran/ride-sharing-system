#include<iostream>
#include <vector>
#include <queue>
#include <unordered_map>
#include <string>
#include <cmath>
#include <iomanip>
#include <limits>

using namespace std;

// ────────────────────────────────────────────────
// Helper: Euclidean distance
// ────────────────────────────────────────────────
double distance(pair<double, double> loc1, pair<double, double> loc2) {
    double dx = loc1.first - loc2.first;
    double dy = loc1.second - loc2.second;
    return sqrt(dx * dx + dy * dy);
}

// ────────────────────────────────────────────────
// Driver
// ────────────────────────────────────────────────
class Driver {
public:
    int id;
    string name;
    pair<double, double> current_loc;
    bool is_available;
    int current_ride_id;

    Driver() {}  // Required for unordered_map

    Driver(int id_, string name_, pair<double, double> loc)
        : id(id_), name(name_), current_loc(loc),
          is_available(true), current_ride_id(-1) {}

    void print() const {
        cout << "  Driver " << name << " (ID " << id << ") @ ("
             << fixed << setprecision(1) << current_loc.first << ", "
             << current_loc.second << ")  avail: "
             << (is_available ? "YES" : "NO");

        if (current_ride_id != -1) {
            cout << " (ride #" << current_ride_id << ")";
        }
    }
};

// ────────────────────────────────────────────────
// Ride
// ────────────────────────────────────────────────
class Ride {
public:
    int id;
    string rider_name;
    pair<double, double> pickup;
    pair<double, double> dropoff;
    int driver_id;
    string status;   // REQUESTED, ASSIGNED, COMPLETED, CANCELLED
    double fare;

    Ride() {}  // Required for unordered_map

    Ride(int id_, string rider, pair<double, double> pick, pair<double, double> drop)
        : id(id_), rider_name(rider), pickup(pick), dropoff(drop),
          driver_id(-1), status("REQUESTED"), fare(0.0) {}

    void calculate_fare() {
        double dist = distance(pickup, dropoff);
        fare = 30.0 + dist * 15.0;
        fare = round(fare * 100.0) / 100.0;
    }

    void print() const {
        cout << "  Ride #" << id << " (" << rider_name << "): ("
             << fixed << setprecision(1) << pickup.first << ", " << pickup.second << ") → ("
             << dropoff.first << ", " << dropoff.second << ")  "
             << "Status: " << status;

        if (fare > 0) cout << "  Fare: ₹" << fare;
        if (driver_id != -1) cout << "  Driver: " << driver_id;
        cout << "\n";
    }
};

// ────────────────────────────────────────────────
// RideSharingSystem
// ────────────────────────────────────────────────
class RideSharingSystem {
private:
    unordered_map<int, Driver> drivers;
    unordered_map<int, Ride> rides;

    using pdd = pair<double, int>;
    priority_queue<pdd, vector<pdd>, greater<pdd>> driver_heap;

    int ride_counter = 1;
    int driver_counter = 1;

    void rebuild_heap_for_pickup(pair<double, double> pickup_loc) {
        driver_heap = priority_queue<pdd, vector<pdd>, greater<pdd>>();

        for (const auto& [id, driver] : drivers) {
            if (driver.is_available) {
                double dist = distance(driver.current_loc, pickup_loc);
                driver_heap.push({dist, id});
            }
        }
    }

public:
    void add_driver(const string& name, double x, double y) {
        Driver d(driver_counter, name, {x, y});
        drivers[driver_counter] = d;
        driver_counter++;
        cout << "Driver added successfully!\n";
    }

    bool request_ride(const string& rider_name, double px, double py, double dx, double dy) {
        Ride ride(ride_counter, rider_name, {px, py}, {dx, dy});
        int ride_id = ride_counter++;
        rides[ride_id] = ride;

        cout << "\nRide requested:\n";
        rides[ride_id].print();

        rebuild_heap_for_pickup({px, py});

        if (driver_heap.empty()) {
            cout << "→ Sorry, no drivers available right now!\n";
            return false;
        }

        auto [dist, driver_id] = driver_heap.top();
        driver_heap.pop();

        Driver& driver = drivers[driver_id];
        Ride& r = rides[ride_id];

        r.driver_id = driver_id;
        r.status = "ASSIGNED";
        r.calculate_fare();

        driver.is_available = false;
        driver.current_ride_id = ride_id;
        driver.current_loc = {px, py};

        cout << "→ Ride #" << ride_id << " assigned to Driver " << driver.name
             << " (ID " << driver_id << ")   distance: "
             << fixed << setprecision(2) << dist << " units\n";
        cout << "  Estimated fare: ₹" << r.fare << "\n";

        return true;
    }

    bool complete_ride(int ride_id) {
        auto it = rides.find(ride_id);
        if (it == rides.end()) {
            cout << "Ride #" << ride_id << " not found!\n";
            return false;
        }

        Ride& ride = it->second;

        if (ride.status != "ASSIGNED") {
            cout << "Ride #" << ride_id << " is not in ASSIGNED state.\n";
            return false;
        }

        Driver& driver = drivers[ride.driver_id];
        ride.status = "COMPLETED";
        driver.is_available = true;
        driver.current_ride_id = -1;
        driver.current_loc = ride.dropoff;

        cout << "\nRide #" << ride_id << " marked as COMPLETED!\n";
        cout << "Driver " << driver.name << " is now available at ("
             << fixed << setprecision(1) << driver.current_loc.first << ", "
             << driver.current_loc.second << ")\n";

        return true;
    }

    bool cancel_ride(int ride_id) {
        auto it = rides.find(ride_id);
        if (it == rides.end()) {
            cout << "Ride #" << ride_id << " not found!\n";
            return false;
        }

        Ride& ride = it->second;

        if (ride.status == "COMPLETED") {
            cout << "Ride #" << ride_id << " already completed. Cannot cancel.\n";
            return false;
        }

        if (ride.status == "CANCELLED") {
            cout << "Ride #" << ride_id << " already cancelled.\n";
            return false;
        }

        if (ride.status == "ASSIGNED") {
            Driver& driver = drivers[ride.driver_id];
            driver.is_available = true;
            driver.current_ride_id = -1;
            cout << "Driver " << driver.name << " is now available again.\n";
        }

        ride.status = "CANCELLED";
        cout << "Ride #" << ride_id << " has been CANCELLED successfully.\n";
        return true;
    }

    void show_status() const {
        cout << "\n=================== Current Status ===================\n";

        cout << "Available Drivers:\n";
        for (const auto& [id, d] : drivers) {
            if (d.is_available) {
                d.print();
                cout << "\n";
            }
        }

        cout << "\nActive / Assigned Rides:\n";
        for (const auto& [id, r] : rides) {
            if (r.status == "ASSIGNED") {
                r.print();
            }
        }

        cout << "Total rides created: " << rides.size() << "\n";
        cout << "=======================================================\n";
    }

    bool has_ride(int id) const {
        return rides.find(id) != rides.end();
    }
};

// Helper: Clear input buffer
void clear_input() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// ────────────────────────────────────────────────
// Main Menu
// ────────────────────────────────────────────────
int main() {

    RideSharingSystem system;

    system.add_driver("Arjun", 10.0, 20.0);
    system.add_driver("Priya", 15.0, 35.0);
    system.add_driver("Rahul", 5.0, 10.0);
    system.add_driver("Sneha", 25.0, 5.0);

    while (true) {
        cout << "\nMenu:\n";
        cout << "  1. Add a new driver\n";
        cout << "  2. Request a ride\n";
        cout << "  3. Complete a ride\n";
        cout << "  4. Show current status\n";
        cout << "  5. Cancel a ride\n";
        cout << "  6. Exit\n";
        cout << "Enter choice: ";

        int choice;
        if (!(cin >> choice)) {
            clear_input();
            cout << "Invalid input.\n";
            continue;
        }
        clear_input();

        if (choice == 6) break;

        switch (choice) {

        case 1: {
            string name;
            double x, y;
            cout << "Enter driver name: ";
            getline(cin, name);
            cout << "Enter current location (x y): ";
            if (!(cin >> x >> y)) {
                clear_input();
                cout << "Invalid input.\n";
                break;
            }
            clear_input();
            system.add_driver(name, x, y);
            break;
        }

        case 2: {
            string rider;
            double px, py, dx, dy;
            cout << "Enter your name: ";
            getline(cin, rider);
            cout << "Enter pickup (x y): ";
            if (!(cin >> px >> py)) { clear_input(); break; }
            cout << "Enter dropoff (x y): ";
            if (!(cin >> dx >> dy)) { clear_input(); break; }
            clear_input();
            system.request_ride(rider, px, py, dx, dy);
            break;
        }

        case 3: {
            int ride_id;
            cout << "Enter ride ID to complete: ";
            if (!(cin >> ride_id)) { clear_input(); break; }
            clear_input();
            system.complete_ride(ride_id);
            break;
        }

        case 4:
            system.show_status();
            break;

        case 5: {
            int ride_id;
            cout << "Enter ride ID to cancel: ";
            if (!(cin >> ride_id)) { clear_input(); break; }
            clear_input();
            system.cancel_ride(ride_id);
            break;
        }

        default:
            cout << "Invalid choice.\n";
        }
    }

    cout << "Thank you for using the system!\n";
    return 0;
}