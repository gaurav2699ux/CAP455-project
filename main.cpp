#include <iostream>
#include <string>
#include <new>
#include <list>
#include <ctime>
#include <fstream>
#include <cstring>

using namespace std;

class Bin;
void readSensor(void* sensor, int id, Bin* b);
void saveSensorLog(int id, float fill);

class Bin {
private:
    int binID;
    string area;
    float fillpercentage;
    float maxcapacity;
    int overflowCount;
    bool overflowRecorded;
    float wasteCollected;

public:
    static float totalWasteCollected;

    inline bool validFill(float fill) {
        return fill >= 0 && fill <= 100;
    }

    Bin()
        : binID(0), area("unknown"),
          fillpercentage(0), maxcapacity(100),
          overflowCount(0), overflowRecorded(false),
          wasteCollected(0) {}

    Bin(int id, string a, float fill, float capacity)
        : binID(id), area(a), fillpercentage(0),
          maxcapacity(capacity), overflowCount(0),
          overflowRecorded(false), wasteCollected(0) {

        if (capacity <= 0) {
            maxcapacity = 100;
            cout << "Invalid capacity. Default set to 100 kg." << endl;
        }

        setFill(fill);
    }

    virtual ~Bin() {
        cout << "\nBin " << binID << " destroyed." << endl;
    }

    void endofDaySummary() {
        cout << "\n=== END OF DAY SUMMARY ===" << endl;
        cout << "Total waste collected: "
             << totalWasteCollected << " Kg" << endl;
    }

    void setFill(float fill) {
        if (validFill(fill)) {
            fillpercentage = fill;

            if (fillpercentage < 100)
                overflowRecorded = false;

            recordOverflow();
        }
        else {
            cout << "Invalid fill percentage!" << endl;
        }
    }

    float getFill() const {
        return fillpercentage;
    }

    int getBinID() const {
        return binID;
    }

    string getArea() const {
        return area;
    }

    float getMaxCapacity() const {
        return maxcapacity;
    }

    float getWasteCollected() const {
        return wasteCollected;
    }

    float remainingWaste() const {
        return maxcapacity * fillpercentage / 100;
    }

    int getOverflowCount() const {
        return overflowCount;
    }

    void operator++() {
        if (fillpercentage < 100)
            setFill(fillpercentage + 1);
    }

    bool operator>(const Bin& b) const {
        return fillpercentage > b.fillpercentage;
    }

    bool collectWaste(float waste) {
        float availableWaste = remainingWaste();

        if (waste <= 0 || maxcapacity <= 0 ||
            waste > availableWaste + 0.001f) {
            cout << "Invalid waste collection amount!" << endl;
            return false;
        }

        float newRemainingWaste = availableWaste - waste;

        if (newRemainingWaste < 0.001f)
            newRemainingWaste = 0;

        float newFill = (newRemainingWaste / maxcapacity) * 100;

        if (newFill < 0)
            newFill = 0;

        if (newFill > 100)
            newFill = 100;

        setFill(newFill);

        totalWasteCollected += waste;
        wasteCollected += waste;

        cout << waste << " kg collected successfully." << endl;

        return true;
    }

    void input() {
        cout << "Enter bin ID: ";
        cin >> binID;

        cout << "Enter area: ";
        cin >> area;

        float fill;

        do {
            cout << "Enter fill percentage (0-100): ";
            cin >> fill;

            if (!validFill(fill))
                cout << "Invalid fill percentage!" << endl;

        } while (!validFill(fill));

        do {
            cout << "Enter maximum capacity: ";
            cin >> maxcapacity;

            if (maxcapacity <= 0)
                cout << "Capacity must be greater than zero!" << endl;

        } while (maxcapacity <= 0);

        setFill(fill);
    }

    void display() const {
        cout << "\nBin ID: " << binID << endl;
        cout << "Area: " << area << endl;
        cout << "Fill percentage: " << fillpercentage << "%" << endl;
        cout << "Maximum capacity: " << maxcapacity << " kg" << endl;
        cout << "Remaining waste: " << remainingWaste() << " kg" << endl;
        cout << "Waste collected from bin: " << wasteCollected << " kg" << endl;
        cout << "Overflow count: " << overflowCount << endl;
    }

    virtual void handling() = 0;

    void recordOverflow() {
        if (fillpercentage >= 100 && !overflowRecorded) {
            overflowCount++;
            overflowRecorded = true;
        }
    }
};

float Bin::totalWasteCollected = 0;

int totalBinsVisited = 0;

void saveSensorLog(int id, float fill) {
    ofstream file("sensor_log.txt", ios::app);

    if (!file) {
        cout << "Error opening sensor log file!" << endl;
        return;
    }

    time_t now = time(nullptr);
    tm* dateInfo = localtime(&now);

    char dateTime[50] = "";

    if (dateInfo != nullptr) {
        strftime(dateTime, sizeof(dateTime),
                 "%Y-%m-%d %H:%M:%S", dateInfo);
    }

    file << "Date: " << dateTime
         << " | Bin ID: " << id
         << " | Fill: " << fill << "%" << endl;

    file.close();

    cout << "Sensor reading saved successfully." << endl;
}

void readSensor(void* sensor, int id, Bin* b) {
    if (sensor == nullptr || b == nullptr) {
        cout << "Invalid sensor or bin pointer!" << endl;
        return;
    }

    float* reading = static_cast<float*>(sensor);

    if (*reading < 0 || *reading > 100) {
        cout << "Invalid sensor reading!" << endl;
        return;
    }

    b->setFill(*reading);

    saveSensorLog(id, *reading);

    cout << "Sensor reading updated successfully!" << endl;
    cout << "Bin ID: " << id << endl;
    cout << "New fill percentage: " << b->getFill() << "%" << endl;
}

class WetBin : public Bin {
public:
    using Bin::Bin;

    void handling() override {
        cout << "Wet waste requires separate handling." << endl;
    }
};

class DryBin : public Bin {
public:
    using Bin::Bin;

    void handling() override {
        cout << "Dry waste requires recycling." << endl;
    }
};

class HazardBin : public Bin {
public:
    using Bin::Bin;

    void handling() override {
        cout << "Hazardous waste requires special handling." << endl;
    }
};

class RouteNode {
public:
    Bin* bin;
    RouteNode* next;

    RouteNode(Bin* b) : bin(b), next(nullptr) {}
};

class RouteList {
private:
    RouteNode* head;

public:
    RouteList() : head(nullptr) {}

    void addBin(Bin* b) {
        RouteNode* newNode = new(nothrow) RouteNode(b);

        if (newNode == nullptr) {
            cout << "Memory allocation failed!" << endl;
            return;
        }

        if (head == nullptr) {
            head = newNode;
        }
        else {
            RouteNode* temp = head;

            while (temp->next != nullptr)
                temp = temp->next;

            temp->next = newNode;
        }
    }

    void displayRoute() {
        RouteNode* temp = head;

        cout << "\n===== CUSTOM LINKED ROUTE =====" << endl;

        if (temp == nullptr) {
            cout << "No route available. Generate a route first." << endl;
            return;
        }

        while (temp != nullptr) {
            if (temp->bin != nullptr)
                cout << "Bin ID: " << temp->bin->getBinID() << endl;

            temp = temp->next;
        }
    }

    void clear() {
        while (head != nullptr) {
            RouteNode* temp = head;
            head = head->next;
            delete temp;
        }
    }

    ~RouteList() {
        clear();
        cout << "Route linked list memory released." << endl;
    }
};

void pickupWaste(Bin& b, float waste) {
    b.collectWaste(waste);
}

Bin* findBin(list<Bin*>& allbins, int id) {
    for (Bin* b : allbins) {
        if (b != nullptr && b->getBinID() == id)
            return b;
    }

    return nullptr;
}

void addNewBin(list<Bin*>& allbins) {
    int type;
    Bin* newBin = nullptr;

    cout << "Select bin type:" << endl;
    cout << "1. Wet Bin" << endl;
    cout << "2. Dry Bin" << endl;
    cout << "3. Hazardous Bin" << endl;
    cout << "Enter choice: ";
    cin >> type;

    if (type == 1)
        newBin = new(nothrow) WetBin();
    else if (type == 2)
        newBin = new(nothrow) DryBin();
    else if (type == 3)
        newBin = new(nothrow) HazardBin();
    else {
        cout << "Invalid bin type!" << endl;
        return;
    }

    if (newBin == nullptr) {
        cout << "Memory allocation failed!" << endl;
        return;
    }

    newBin->input();

    if (findBin(allbins, newBin->getBinID()) != nullptr) {
        cout << "Bin ID already exists!" << endl;
        delete newBin;
        return;
    }

    allbins.push_back(newBin);

    cout << "New bin added successfully!" << endl;
}

class Zone {
private:
    string zoneName;
    float wasteCollected;

public:
    Zone(string name, float waste)
        : zoneName(name), wasteCollected(waste) {}

    friend void compareZones(const Zone& z1, const Zone& z2);
};

void compareZones(const Zone& z1, const Zone& z2) {
    cout << "\n===== ZONE COMPARISON =====" << endl;

    cout << z1.zoneName << ": "
         << z1.wasteCollected << " kg" << endl;

    cout << z2.zoneName << ": "
         << z2.wasteCollected << " kg" << endl;

    if (z1.wasteCollected > z2.wasteCollected)
        cout << z1.zoneName << " collected more waste." << endl;
    else if (z2.wasteCollected > z1.wasteCollected)
        cout << z2.zoneName << " collected more waste." << endl;
    else
        cout << "Both zones collected equal waste." << endl;
}

class Truck;

class Routeplanner {
private:
    list<Bin*> route;
    RouteList linkedRoute;

public:
    void buildRoute(Bin* bins[], int count, float threshold) {
        route.clear();
        linkedRoute.clear();

        for (int i = 0; i < count; i++) {
            if (bins[i] != nullptr &&
                bins[i]->getFill() >= threshold) {
                route.push_back(bins[i]);
            }
        }

        route.sort([](Bin* a, Bin* b) {
            return a->getArea() < b->getArea();
        });

        for (Bin* b : route)
            linkedRoute.addBin(b);
    }

    void SaveRouteToFile() {
        time_t now = time(nullptr);
        tm* dateInfo = localtime(&now);

        if (dateInfo == nullptr) {
            cout << "Date error!" << endl;
            return;
        }

        char filename[50];

        strftime(filename, sizeof(filename),
                 "route_%Y-%m-%d.txt", dateInfo);

        ofstream file(filename);

        if (!file) {
            cout << "Error creating route file!" << endl;
            return;
        }

        file << "Today's collection route" << endl;

        for (Bin* b : route) {
            if (b != nullptr) {
                file << "Bin ID: " << b->getBinID()
                     << " | Area: " << b->getArea()
                     << " | Fill: " << b->getFill()
                     << "%" << endl;
            }
        }

        file.close();

        cout << "Route saved successfully in " << filename << endl;
    }

    void collectRoute(Truck& t);

    void displayRoute() {
        cout << "\nToday's collection route" << endl;

        if (route.empty()) {
            cout << "No bins qualify for this route." << endl;
            return;
        }

        for (Bin* b : route) {
            cout << "Bin ID: " << b->getBinID()
                 << " | Area: " << b->getArea()
                 << " | Fill: " << b->getFill()
                 << "%" << endl;
        }
    }

    void displayCustomRoute() {
        linkedRoute.displayRoute();
    }

    int getRouteSize() const {
        return static_cast<int>(route.size());
    }
};

class Truck {
private:
    float maxcapacity;
    float currentload;

public:
    Truck(float capacity) {
        if (capacity > 0)
            maxcapacity = capacity;
        else {
            maxcapacity = 150;
            cout << "Invalid truck capacity. Default capacity set to 150 kg." << endl;
        }

        currentload = 0;
    }

    float availableCapacity() const {
        return maxcapacity - currentload;
    }

    void displayLoad() const {
        cout << "Truck load: " << currentload << " kg" << endl;
        cout << "Available capacity: " << availableCapacity() << " kg" << endl;
    }

    bool collectWaste(float waste) {
        if (waste <= 0) {
            cout << "Invalid waste amount!" << endl;
            return false;
        }

        if (currentload + waste <= maxcapacity + 0.001f) {
            currentload += waste;
            cout << waste << " kg collected by truck." << endl;
            return true;
        }

        cout << "Truck capacity exceeded!" << endl;
        return false;
    }

    void visitDumpYard() {
        cout << "\nTruck reached dump yard." << endl;
        cout << "Waste unloaded: " << currentload << " kg" << endl;

        currentload = 0;

        cout << "Truck returned with empty load." << endl;
    }

    void collectAllFromBin(Bin& b) {
        while (b.remainingWaste() > 0.001f) {
            if (availableCapacity() <= 0.001f)
                visitDumpYard();

            float waste = b.remainingWaste();

            if (waste > availableCapacity())
                waste = availableCapacity();

            if (waste <= 0.001f)
                break;

            if (collectWaste(waste)) {
                if (b.collectWaste(waste)) {
                    cout << "Truck collected " << waste
                         << " kg from bin " << b.getBinID() << endl;
                }
                else {
                    currentload -= waste;
                    break;
                }
            }
            else {
                break;
            }

            if (currentload >= maxcapacity - 0.001f)
                visitDumpYard();
        }
    }
};

void Routeplanner::collectRoute(Truck& t) {
    cout << "\n== Automatic route collection ==" << endl;

    for (Bin* b : route) {
        if (b != nullptr) {
            cout << "\nVisiting bin " << b->getBinID() << endl;
            t.collectAllFromBin(*b);
        }
    }
}

class MonthlyReport {
private:
    float totalWaste;
    int binscollected;
    int totalOverflow;
    float oldRouteDistance;
    float optimizedRouteDistance;
    float fuelSaved;

public:
    MonthlyReport()
        : totalWaste(0), binscollected(0), totalOverflow(0),
          oldRouteDistance(0), optimizedRouteDistance(0),
          fuelSaved(0) {}

    void calculateFuelSavings(int totalBins, int visitedBins) {
        const float distancePerBin = 5.0f;
        const float fuelEfficiency = 10.0f;

        if (visitedBins > totalBins)
            visitedBins = totalBins;

        oldRouteDistance = totalBins * distancePerBin;
        optimizedRouteDistance = visitedBins * distancePerBin;

        fuelSaved = (oldRouteDistance - optimizedRouteDistance)
                    / fuelEfficiency;
    }

    void CalculateReport(Bin* bins[], int count) {
        totalWaste = Bin::totalWasteCollected;
        binscollected = 0;
        totalOverflow = 0;

        for (int i = 0; i < count; i++) {
            if (bins[i] != nullptr) {
                if (bins[i]->getWasteCollected() > 0)
                    binscollected++;

                totalOverflow += bins[i]->getOverflowCount();
            }
        }

        calculateFuelSavings(count, totalBinsVisited);
    }

    void displayReport() {
        cout << "\n==================================" << endl;
        cout << "       MONTHLY WASTE REPORT       " << endl;
        cout << "==================================" << endl;
        cout << "Waste collected in this session: "
             << totalWaste << " kg" << endl;
        cout << "Bins with collection activity: "
             << binscollected << endl;
        cout << "Total overflow incidents: "
             << totalOverflow << endl;
        cout << "Estimated old route distance: "
             << oldRouteDistance << " km" << endl;
        cout << "Estimated optimized route distance: "
             << optimizedRouteDistance << " km" << endl;
        cout << "Estimated fuel saved: "
             << fuelSaved << " litres" << endl;
        cout << "Note: Fuel figures use assumed distance and efficiency." << endl;
        cout << "==================================" << endl;
    }

    void displayOverflowHotspots(Bin* bins[], int count) {
        cout << "\n===== OVERFLOW HOTSPOTS =====" << endl;

        bool found = false;

        for (int i = 0; i < count; i++) {
            if (bins[i] != nullptr &&
                bins[i]->getOverflowCount() > 0) {

                cout << "Bin ID: " << bins[i]->getBinID()
                     << " | Area: " << bins[i]->getArea()
                     << " | Overflow incidents: "
                     << bins[i]->getOverflowCount() << endl;

                found = true;
            }
        }

        if (!found)
            cout << "No overflow hotspots found." << endl;
    }
};

struct BinRecord {
    int binID;
    char area[50];
    float fillpercentage;
    float maxcapacity;
    int overflowCount;
    int binType;
};

BinRecord createBinRecord(Bin* b) {
    BinRecord record{};

    record.binID = b->getBinID();

    strncpy(record.area, b->getArea().c_str(),
            sizeof(record.area) - 1);

    record.fillpercentage = b->getFill();
    record.maxcapacity = b->getMaxCapacity();
    record.overflowCount = b->getOverflowCount();

    if (dynamic_cast<WetBin*>(b))
        record.binType = 1;
    else if (dynamic_cast<DryBin*>(b))
        record.binType = 2;
    else if (dynamic_cast<HazardBin*>(b))
        record.binType = 3;

    return record;
}

void saveAllBins(BinRecord records[], int count) {
    ofstream file("bins.dat", ios::binary);

    if (!file) {
        cout << "Error creating bins.dat!" << endl;
        return;
    }

    file.write(reinterpret_cast<char*>(records),
               sizeof(BinRecord) * count);

    if (file)
        cout << "Bins saved successfully." << endl;
    else
        cout << "Error writing bin records!" << endl;

    file.close();
}

void readBinrecord(int recordNumber) {
    ifstream file("bins.dat", ios::binary);

    if (!file) {
        cout << "Unable to open bins.dat!" << endl;
        return;
    }

    if (recordNumber < 1) {
        cout << "Invalid record number!" << endl;
        return;
    }

    BinRecord record{};

    file.seekg(static_cast<streamoff>(recordNumber - 1) *
               sizeof(BinRecord), ios::beg);

    if (file.read(reinterpret_cast<char*>(&record), sizeof(BinRecord))) {
        cout << "\n===== RANDOM ACCESS RECORD =====" << endl;
        cout << "Bin ID: " << record.binID << endl;
        cout << "Area: " << record.area << endl;
        cout << "Fill percentage: " << record.fillpercentage << "%" << endl;
        cout << "Maximum capacity: " << record.maxcapacity << " kg" << endl;
        cout << "Overflow count: " << record.overflowCount << endl;
        cout << "Bin type: ";

        switch (record.binType) {
            case 1: cout << "Wet Bin"; break;
            case 2: cout << "Dry Bin"; break;
            case 3: cout << "Hazard Bin"; break;
            default: cout << "Unknown";
        }

        cout << endl;
    }
    else {
        cout << "Invalid record number!" << endl;
    }

    file.close();
}

bool updateBinFill(int recordNumber, float newFill) {
    if (recordNumber < 1 || newFill < 0 || newFill > 100) {
        cout << "Invalid record number or fill percentage!" << endl;
        return false;
    }

    fstream file("bins.dat", ios::in | ios::out | ios::binary);

    if (!file) {
        cout << "Unable to open bins.dat!" << endl;
        return false;
    }

    BinRecord record{};

    streamoff position =
        static_cast<streamoff>(recordNumber - 1) * sizeof(BinRecord);

    file.seekg(position, ios::beg);

    if (!file.read(reinterpret_cast<char*>(&record), sizeof(BinRecord))) {
        cout << "Invalid record number!" << endl;
        file.close();
        return false;
    }

    record.fillpercentage = newFill;

    file.clear();
    file.seekp(position, ios::beg);

    if (!file) {
        cout << "Error moving write pointer!" << endl;
        file.close();
        return false;
    }

    file.write(reinterpret_cast<char*>(&record), sizeof(BinRecord));

    bool success = static_cast<bool>(file);

    file.close();

    if (success)
        cout << "Bin record updated successfully!" << endl;
    else
        cout << "Error updating bin record!" << endl;

    return success;
}

void displayZoneReport(Bin* bins[], int count) {
    string* zoneNames = new(nothrow) string[count];
    float* zoneWaste = new(nothrow) float[count]();

    if (zoneNames == nullptr || zoneWaste == nullptr) {
        cout << "Memory allocation failed!" << endl;
        delete[] zoneNames;
        delete[] zoneWaste;
        return;
    }

    int zoneCount = 0;

    Bin** ptr = bins;

    for (int i = 0; i < count; i++, ptr++) {
        if (*ptr == nullptr)
            continue;

        string area = (*ptr)->getArea();

        int position = 0;

        while (position < zoneCount &&
               zoneNames[position] != area) {
            position++;
        }

        if (position == zoneCount) {
            zoneNames[zoneCount] = area;
            zoneWaste[zoneCount] = 0;
            zoneCount++;
        }

        zoneWaste[position] += (*ptr)->getWasteCollected();
    }

    cout << "\n===== ZONE-WISE WASTE COLLECTION =====" << endl;

    for (int i = 0; i < zoneCount; i++) {
        cout << "\nZone: " << zoneNames[i] << endl;
        cout << "Total waste collected: "
             << zoneWaste[i] << " kg" << endl;
    }

    if (zoneCount >= 2) {
        string firstZone, secondZone;
        int first = -1;
        int second = -1;

        cout << "\nEnter first zone name: ";
        cin >> firstZone;

        cout << "Enter second zone name: ";
        cin >> secondZone;

        for (int i = 0; i < zoneCount; i++) {
            if (zoneNames[i] == firstZone)
                first = i;

            if (zoneNames[i] == secondZone)
                second = i;
        }

        if (first == -1 || second == -1) {
            cout << "Invalid zone name!" << endl;
        }
        else if (first == second) {
            cout << "Please select two different zones." << endl;
        }
        else {
            Zone z1(zoneNames[first], zoneWaste[first]);
            Zone z2(zoneNames[second], zoneWaste[second]);

            compareZones(z1, z2);
        }
    }
    else {
        cout << "At least two zones are required for comparison." << endl;
    }

    delete[] zoneNames;
    delete[] zoneWaste;
}

int main() {
    int choice;

    cout << "===== MUNICIPAL WASTE TRACKER =====" << endl;

    list<Bin*> allbins;

    allbins.push_back(new WetBin(101, "North", 50, 100));
    allbins.push_back(new DryBin(102, "South", 40, 80));
    allbins.push_back(new HazardBin(103, "East", 60, 90));
    allbins.push_back(new DryBin(104, "West", 50, 90));

    Routeplanner planner;

    do {
        cout << "\n========== MAIN MENU ==========" << endl;
        cout << "1. Display all bins" << endl;
        cout << "2. Add a new bin" << endl;
        cout << "3. Collect waste from a bin" << endl;
        cout << "4. Display waste handling methods" << endl;
        cout << "5. Increment bin fill percentage" << endl;
        cout << "6. Compare two bins" << endl;
        cout << "7. Generate collection route" << endl;
        cout << "8. Start automatic truck collection" << endl;
        cout << "9. Display overflow hotspots" << endl;
        cout << "10. Generate monthly report" << endl;
        cout << "11. Save sensor reading" << endl;
        cout << "12. Save all bin records" << endl;
        cout << "13. Read bin record" << endl;
        cout << "14. Update bin record" << endl;
        cout << "15. Display custom linked route" << endl;
        cout << "16. Display zone-wise waste collection" << endl;
        cout << "0. Exit" << endl;

        cout << "\nEnter your choice: ";
        cin >> choice;

        switch (choice) {

            case 1:
                cout << "\n=== ALL BIN DETAILS ===" << endl;

                for (Bin* b : allbins) {
                    if (b != nullptr) {
                        b->display();
                        cout << endl;
                    }
                }
                break;

            case 2:
                addNewBin(allbins);
                break;

            case 3: {
                int id;
                float waste;

                cout << "Enter bin ID: ";
                cin >> id;

                Bin* b = findBin(allbins, id);

                if (b == nullptr) {
                    cout << "Bin not found!" << endl;
                    break;
                }

                cout << "Enter waste amount to collect (kg): ";
                cin >> waste;

                pickupWaste(*b, waste);
                break;
            }

            case 4:
                cout << "\n===== WASTE HANDLING METHODS =====" << endl;

                for (Bin* b : allbins) {
                    if (b != nullptr) {
                        cout << "\nBin ID: " << b->getBinID() << endl;
                        b->handling();
                    }
                }
                break;

            case 5: {
                int id;

                cout << "Enter bin ID: ";
                cin >> id;

                Bin* b = findBin(allbins, id);

                if (b == nullptr) {
                    cout << "Bin not found!" << endl;
                    break;
                }

                ++(*b);

                cout << "Bin fill percentage incremented successfully!" << endl;
                b->display();
                break;
            }

            case 6: {
                int id1, id2;

                cout << "Enter first bin ID: ";
                cin >> id1;

                cout << "Enter second bin ID: ";
                cin >> id2;

                Bin* b1 = findBin(allbins, id1);
                Bin* b2 = findBin(allbins, id2);

                if (b1 == nullptr || b2 == nullptr) {
                    cout << "One or both bins not found!" << endl;
                    break;
                }

                if (*b1 > *b2)
                    cout << "Bin " << id1 << " has more waste." << endl;
                else if (*b2 > *b1)
                    cout << "Bin " << id2 << " has more waste." << endl;
                else
                    cout << "Both bins have equal fill percentage." << endl;

                break;
            }

            case 7: {
                float threshold;

                cout << "Enter fill percentage threshold: ";
                cin >> threshold;

                if (threshold < 0 || threshold > 100) {
                    cout << "Invalid threshold!" << endl;
                    break;
                }

                int count = static_cast<int>(allbins.size());

                Bin** binArray = new(nothrow) Bin*[count];

                if (binArray == nullptr) {
                    cout << "Memory allocation failed!" << endl;
                    break;
                }

                int i = 0;

                for (Bin* b : allbins)
                    binArray[i++] = b;

                planner.buildRoute(binArray, count, threshold);
                planner.displayRoute();
                planner.SaveRouteToFile();

                delete[] binArray;
                break;
            }

            case 8: {
                float threshold;

                cout << "Enter fill percentage threshold: ";
                cin >> threshold;

                if (threshold < 0 || threshold > 100) {
                    cout << "Invalid threshold!" << endl;
                    break;
                }

                int count = static_cast<int>(allbins.size());

                Bin** binArray = new(nothrow) Bin*[count];

                if (binArray == nullptr) {
                    cout << "Memory allocation failed!" << endl;
                    break;
                }

                int i = 0;

                for (Bin* b : allbins)
                    binArray[i++] = b;

                planner.buildRoute(binArray, count, threshold);

                Truck truck(150);

                planner.collectRoute(truck);

                totalBinsVisited += planner.getRouteSize();

                truck.displayLoad();

                delete[] binArray;
                break;
            }

            case 9: {
                int count = static_cast<int>(allbins.size());

                Bin** bins = new(nothrow) Bin*[count];

                if (bins == nullptr) {
                    cout << "Memory allocation failed!" << endl;
                    break;
                }

                int i = 0;

                for (Bin* b : allbins)
                    bins[i++] = b;

                MonthlyReport report;
                report.displayOverflowHotspots(bins, count);

                delete[] bins;
                break;
            }

            case 10: {
                int count = static_cast<int>(allbins.size());

                Bin** bins = new(nothrow) Bin*[count];

                if (bins == nullptr) {
                    cout << "Memory allocation failed!" << endl;
                    break;
                }

                int i = 0;

                for (Bin* b : allbins)
                    bins[i++] = b;

                MonthlyReport report;

                report.CalculateReport(bins, count);
                report.displayReport();

                delete[] bins;
                break;
            }

            case 11: {
                int id;
                float sensorValue;

                cout << "Enter bin ID: ";
                cin >> id;

                Bin* b = findBin(allbins, id);

                if (b == nullptr) {
                    cout << "Bin not found!" << endl;
                    break;
                }

                cout << "Enter sensor fill percentage: ";
                cin >> sensorValue;

                readSensor(&sensorValue, id, b);
                break;
            }

            case 12: {
                int count = static_cast<int>(allbins.size());

                BinRecord* records = new(nothrow) BinRecord[count];

                if (records == nullptr) {
                    cout << "Memory allocation failed!" << endl;
                    break;
                }

                int i = 0;

                for (Bin* b : allbins) {
                    if (b != nullptr)
                        records[i++] = createBinRecord(b);
                }

                saveAllBins(records, i);

                delete[] records;
                break;
            }

            case 13: {
                int recordNumber;

                cout << "Enter record number to read (1-"
                     << allbins.size() << "): ";
                cin >> recordNumber;

                readBinrecord(recordNumber);
                break;
            }

            case 14: {
                int recordNumber;
                float newFill;

                cout << "Enter record number to update: ";
                cin >> recordNumber;

                cout << "Enter new fill percentage: ";
                cin >> newFill;

                if (newFill < 0 || newFill > 100) {
                    cout << "Invalid fill percentage!" << endl;
                    break;
                }

                if (updateBinFill(recordNumber, newFill)) {
                    int index = 1;

                    for (Bin* b : allbins) {
                        if (index == recordNumber) {
                            b->setFill(newFill);
                            cout << "Live bin data updated successfully!" << endl;
                            break;
                        }

                        index++;
                    }
                }

                break;
            }

            case 15:
                planner.displayCustomRoute();
                break;

            case 16: {
                int count = static_cast<int>(allbins.size());

                Bin** bins = new(nothrow) Bin*[count];

                if (bins == nullptr) {
                    cout << "Memory allocation failed!" << endl;
                    break;
                }

                int i = 0;

                for (Bin* b : allbins)
                    bins[i++] = b;

                displayZoneReport(bins, count);

                delete[] bins;
                break;
            }

            case 0:
                cout << "\nExiting Municipal Waste Tracker..." << endl;

                if (!allbins.empty() && allbins.front() != nullptr)
                    allbins.front()->endofDaySummary();

                break;

            default:
                cout << "Invalid choice! Try again." << endl;
        }

    } while (choice != 0);

    for (Bin* b : allbins)
        delete b;

    allbins.clear();

    return 0;
}

