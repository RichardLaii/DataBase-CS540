/* This is a skeleton code for two-pass multi-way sorting. You can make modifications as long as you meet 
   all question requirements. You are also free to change the return type and arguments as needed. */

#include <bits/stdc++.h>
#include <string>
#include "record_class4.h"

using namespace std;

#define buffer_size 250 //defines how many pages are available in the Main Memory 


Records buffers[buffer_size]; 
void WriteSorted(ofstream &out, const Records &record);

/***TODO: You may need to modify the return type and arguments of the following functions based on your implementation.***/
// Write out run to temp file
void Write_Run(int size, int run) {
    stringstream name;
    name << "run" << run;
    fstream runs(name.str(), ios::binary | ios::out | ios::trunc);
    for (int i = 0; i <= size; i++) {
        // Serialize record
        string serialized = buffers[i].serialize();
        // Get size of record
        int size = serialized.size();
        // Write record size, then write serialized record
        runs.write(reinterpret_cast<const char*>(&size), sizeof(size));
        runs.write(serialized.c_str(), size);
    }
    runs.close();
}

// Read run entirely into buffer, for testing serialize/deserialize
int Read_Run(int run) {
    stringstream fileName;
    fileName << "run" << run;
    fstream runs(fileName.str(), ios::binary | ios::in);

    if (!runs.is_open()) {  // Check if the runs file was successfully opened
        cerr << "Failed to open data_file: " << fileName.str() << endl;
        exit(EXIT_FAILURE);  // Exit if the runs filee cannot be opened
    }

    // Read records
    int i = 0;
    while (runs.peek() != EOF) {
        // Read record size into a buffer
        char size_buffer[sizeof(int)];
        runs.read(size_buffer, sizeof(int));
        // Convert size to int
        int rec_size;
        memcpy(&rec_size, size_buffer, sizeof(int));
        // Read in page data
        char pageData[rec_size];
        runs.read(pageData, rec_size);
        // Deserialize data into record, load into buffer
        buffers[i++] = Records::deserialize(pageData);
    }
    // Return how many records were read in
    return i;
}

// Helper function to do swaps for partition
void Swap(int a, int b) {
    Records temp = buffers[a];
    buffers[a] = buffers[b];
    buffers[b] = temp;
}

// Partition from indices l to r, returns final index of pivot
int Partition(int l, int r) {
    if (l == r)
        return l;

    int pivot = buffers[r].emp_record.id;
    int i = l - 1;
    // All items <= pivot moved to the left of it
    // i = current location of pivot
    for (int j = l; j < r; j++) {
        if (buffers[j].emp_record.id <= pivot)
            Swap(++i, j);
    }
    // Swap pivot with i to put it in correct position
    Swap(++i, r);

    return i;
}

// Function to sort the buffers
void Sort_Buffer(int l, int r) {
    if (l < r) {
        int pivot = Partition(l, r);
        Sort_Buffer(l, pivot - 1);
        Sort_Buffer(pivot + 1, r);
    }

    return;
}
// Function for PASS 2
// TODO: Complete the following function to merge the sorted temporary files ('runs') and store the final result in EmpSorted.csv using PrintSorted().
static bool ReadNext(ifstream &in, Records &record){
    int rec_size = 0;

    // read record size into a buffer
    in.read(reinterpret_cast<char*>(&rec_size), sizeof(rec_size));
    if (!in) // Check if end of file is reached
        return false;
    if (rec_size <= 0) { // Check if record size is valid
        cerr << "Invalid record size: " << rec_size << endl;
        exit(EXIT_FAILURE);
    }
    // read payload
    vector<char> buf(rec_size);
    in.read(buf.data(), rec_size);
    if (!in) { // Check if the record was successfully read
        cerr << "Failed to read record data." << endl;
        exit(EXIT_FAILURE);
    }

    // deserialize
    record = Records::deserialize(buf.data());
    return true;
}

void Merge_Runs(int numRuns) {
    // Check we can fit all passes into buffers
    if (numRuns > buffer_size) { // Check if can read all runs into buffer
        cerr << "Cannot 2-pass sort, run count " << numRuns << " > buffer size " << buffer_size << endl;
        exit(EXIT_FAILURE);
    }

    ofstream out("EmpSorted.csv", ios::out | ios::trunc); // Open output file stream for sorted results
    cout << "numRuns = " << numRuns << endl;
    vector<ifstream> runs(numRuns); // Vector to hold input file streams for each run

    // Open each run file
    for (int i = 0; i < numRuns; i++) {
        stringstream name;
        name << "run" << i;
        runs[i].open(name.str(), ios::binary | ios::in);
        if (!runs[i].is_open()) { // Check if the run file was successfully opened
            cerr << "Failed to open run file: " << name.str() << endl;
            exit(EXIT_FAILURE); // Exit if any run file cannot be opened
        }
    }
    // priority queue to hold record id info
    struct Node
    {
        int id;
        int bufId;
    };
    struct CompareNode
    {
        bool operator()(const Node& a, const Node& b) {
            return a.id > b.id; // Min-heap based on id
        }
    };
    priority_queue<Node, vector<Node>, CompareNode> pq;

    // Load first record from each run into the buffer and id info into priority queue
    for (int i = 0; i < numRuns; i++) {
        Records record;
        if (ReadNext(runs[i], record)) {
            buffers[i] = record;
            pq.push(Node{record.emp_record.id, i});
        }
    }

    // Merge process
    while (!pq.empty()) {
        Node curNode = pq.top();
        pq.pop();

        // Write smallest record to output file
        WriteSorted(out, buffers[curNode.bufId]);

        // Read next record from the same run and add to priority queue
        Records nextRecord;
        if (ReadNext(runs[curNode.bufId], nextRecord)) {
            buffers[curNode.bufId] = nextRecord;
            pq.push(Node{ nextRecord.emp_record.id, curNode.bufId});
        }
        else
            runs[curNode.bufId].close(); // File is empty and can be closed
    }
    out.close(); // Close output file stream after writing sorted results

    return;
}

// TODO: Complete the following function to store the sorted results from PASS 2 into EmpSorted.csv.
void WriteSorted(ofstream &out, const Records &record) {
    out << record.emp_record.id << ","
        << record.emp_record.name << ","
        << record.emp_record.bio << ","
        << record.emp_record.manager_id << "\n";
}

// Helper function to delete run files
void DeleteRuns() {
    bool runsLeft = true;
    int i = 0;
    while (runsLeft) {
        stringstream name;
        name << "run" << i++;
        fstream file(name.str(), ios::binary | ios::in);
        if (file.is_open()) {
            file.close();
            remove(name.str().c_str());
        }
        else
            runsLeft = false;
    }
}

int main() {

    fstream empin;     //Open file streams to read and write the Employee_p1.csv

    empin.open("Employee_p1.csv", ios::in);  //Opening out the Employee_p1.csv that we want to sort
   
    fstream SortOut; //Open file streams to read and write the EmpSorted.csv
    SortOut.open("EmpSorted.csv", ios::out | ios::app);  //Creating the EmpSorted.csv file where we will store our sorted results


    //TO DO: PASS 1, Create sorted runs for Employee_p1.csv using Sort_Buffer()
    // Delete all runs when exiting
    atexit(DeleteRuns);
    // Read all records
    int reading = true;
    int numRuns = 0;
    while (reading) {
        // Load buffer
        int i = 0;
        for (; i < buffer_size; i++) {
            buffers[i] = Grab_Emp_Record(empin);
            // Less pages than buffer can hold
            if (buffers[i].no_values == -1) {
                reading = false;
                break;
            }
        }
        // Nothing in buffer
        if (i == 0)
            break;
        // Quicksort buffer
        Sort_Buffer(0, i - 1);
        // Write buffer out as a run
        Write_Run(i - 1, numRuns++);
        //int read_recs = Read_Run(numRuns - 1);
        //cout << "read in " << read_recs << " records" << endl;
    }
    //TO DO: PASS 2, Use Merge_Runs() to sort the runs and generate EmpSorted.csv
    Merge_Runs(numRuns);

    //Please delete the temporary files (runs) after you've sorted the Employee_p1.csv

    return 0;
}
