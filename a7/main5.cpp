/* This is a skeleton code for Optimized sort-merge join, you can make modifications as long as you meet 
   all question requirements*/  

#include <bits/stdc++.h>
#include "record_class5.h"

using namespace std;

#define buffer_size 500 //defines how many pages are available in the Main Memory 

Records buffers[buffer_size]; 

/***TODO: You may need to modify the return type and arguments of the following functions based on your implementation.***/
// Structs for priority queue
struct Node
{
    int id;
    int buf_idx;
    int run_idx;
};

struct CompareNode
{
    bool operator()(const Node& a, const Node& b) const {
        return a.id > b.id; // Min-heap based on id
    }
};

// Write employee record to csv
void WriteSortedEmp(ofstream& out, const Records& record) {
    out << record.emp_record.id << ","
        << record.emp_record.name << ","
        << record.emp_record.bio << ","
        << record.emp_record.manager_id << "\n";
}

// Write department record to csv
void WriteSortedDept(ofstream& out, const Records& record) {
    out << record.dept_record.did << ","
        << record.dept_record.dname << ","
        << record.dept_record.manager_id << "\n";
}

// Function to create runs for Employee and Dept
// TO DO: Complete the following function to sort the buffers in main memory and store the sorted records into temporary files (Runs).
void Sort_Buffer(int type, int rec_count, int num_runs){

    // priority queue to hold record id info
    priority_queue<Node, vector<Node>, CompareNode> pq;
    for (int i = 0; i < rec_count; i++) {
        if (type == 0) {
            pq.push(Node{ buffers[i].emp_record.id, i, -1 }); // -1 for run_idx as not used here
        }
        else {
            pq.push(Node{ buffers[i].dept_record.manager_id, i, -1 }); // -1 for run_idx as not used here
        }
    }

    // Name run file
    stringstream name;
    vector<string> run_types = {"emp", "dept"};
    name << run_types[type] << "_run" << num_runs <<".csv";

    // Create run file
    ofstream out(name.str(), ios::out | ios::trunc);

    // Write sorted records to run file
    for (int i = 0; i < rec_count; i++) {
        Node lowest = pq.top();
        pq.pop();
        if (type == 0)
            WriteSortedEmp(out, buffers[lowest.buf_idx]);
        else
            WriteSortedDept(out, buffers[lowest.buf_idx]);
    }
    out.close();
    return;
}

// Loads next record from run into buffer and its index/run info into the priority queue
void Load_Next(int type, int buf_idx, int run_idx, priority_queue<Node, vector<Node>, CompareNode>& pq, fstream& run) {
    Records r;
    // Employee record
    if (type == 0)
        r = Grab_Emp_Record(run);
    // Department Record
    else
        r = Grab_Dept_Record(run);

    // Check that values were read
    if (r.no_values != -1) {
        Node node;
        if (type == 0)
            node.id = r.emp_record.id; // join key
        else
            node.id = r.dept_record.manager_id; // join key
        node.buf_idx = buf_idx;
        node.run_idx = run_idx;
        // Update buffer and prio queue
        buffers[buf_idx] = r;
        pq.push(node);
    }
    else {
        //cout << "run " << run_idx << " it out of values, closing" << endl;
        run.close();
    }
}

// Helper func to close run files in run vectors
void Close_Runs(vector<fstream>& runs, int numRuns) {
    for (int i = 0; i < numRuns; i++)
        if (runs[i].is_open())
            runs[i].close();
}

// TODO: Complete the following function to store the sorted results from Merge_Join_Runs into Join.csv.
void PrintJoin(int emp_idx, int dept_idx, ofstream& out) {
    Records emp_r = buffers[emp_idx];
    Records dept_r = buffers[dept_idx];
    //cout << "Joining Dept Manager ID " << dept_r.dept_record.manager_id << " with employee id " << emp_r.emp_record.id << endl;
    out << dept_r.dept_record.did << ","
        << dept_r.dept_record.dname << ","
        << emp_r.emp_record.id << ","
        << emp_r.emp_record.name << ","
        << emp_r.emp_record.bio << ","
        << emp_r.emp_record.manager_id << "\n";
    return;
}

// Function to merge sorted runs of Employee and Dept at the same time using main memory
// TODO: Complete the following function to merge the sorted temporary files ('runs') of Employee and Dept, and store the final result in Join.csv using PrintJoin().
void Merge_Join_Runs(int* numRuns){

    // Open run files and store runs in vectors
    vector<fstream> emp_runs(numRuns[0]);
    vector<fstream> dept_runs(numRuns[1]);

    // priority queues to hold current record from each run
    priority_queue<Node, vector<Node>, CompareNode> empHeap;
    priority_queue<Node, vector<Node>, CompareNode> deptHeap;

    // Open out file
    ofstream joinout("Join.csv", ios::out | ios::trunc);

    // Open all employee runs and load first record of each run into empHeap
    int buffer_index = 0;
    for (int i = 0; i < numRuns[0]; i++) {
        stringstream name;
        name << "emp_run" << i << ".csv";
        emp_runs[i].open(name.str(), ios::in);

        if (emp_runs[i].is_open()) {
            Load_Next(0, buffer_index++, i, empHeap, emp_runs[i]);
        }
    }

    // Open all dept runs and load first record of each run into deptHeap
    for (int i = 0; i < numRuns[1]; i++){
        stringstream name;
        name << "dept_run" << i << ".csv";
        dept_runs[i].open(name.str(), ios::in);

        if (dept_runs[i].is_open()) {
            Load_Next(1, buffer_index++, i, deptHeap, dept_runs[i]);
        }
    }

    // Optimized sort-merge join
    while (!empHeap.empty() && !deptHeap.empty()) {
        Node empTop = empHeap.top();
        Node deptTop = deptHeap.top();

        int empKey = empTop.id;
        int deptKey = deptTop.id;

        if (empKey < deptKey) {
            empHeap.pop();
            //cout << "empKey " << empKey << " is less than deptKey " << deptKey << endl;
            Load_Next(0, empTop.buf_idx, empTop.run_idx, empHeap, emp_runs[empTop.run_idx]);
        }
        else if (deptKey < empKey) {
            deptHeap.pop();
            //cout << "deptKey " << deptKey << " is less than empKey " << empKey << endl;
            Load_Next(1, deptTop.buf_idx, deptTop.run_idx, deptHeap, dept_runs[deptTop.run_idx]);
        }
        else if (empKey == deptKey) {
            int matchKey = empKey; // or deptKey, they are the same

            // Join employee with all departments managed by them
            while (!deptHeap.empty() && deptHeap.top().id == matchKey) {
                Node curDept = deptHeap.top();

                // Join
                PrintJoin(empTop.buf_idx, curDept.buf_idx, joinout);

                // Check next department
                deptHeap.pop();
                Load_Next(1, curDept.buf_idx, curDept.run_idx, deptHeap, dept_runs[curDept.run_idx]);
            }
            // Update employee once found all departments they manage
            empHeap.pop();
            Load_Next(0, empTop.buf_idx, empTop.run_idx, empHeap, emp_runs[empTop.run_idx]);
        }
    }
    Close_Runs(emp_runs, numRuns[0]);
    Close_Runs(dept_runs, numRuns[1]);
    joinout.close();
    return;
}

// Helper function to delete run files
void Delete_Runs() {
    vector<string> run_types = { "emp", "dept" };
    bool runsLeft = true;
    int i = 0;
    while (runsLeft) {
        runsLeft = false;
        for (int j = 0; j < run_types.size(); j++) {
            stringstream name;
            name << run_types[j] << "_run" << i << ".csv";
            fstream file(name.str(), ios::binary | ios::in);
            if (file.is_open()) {
                file.close();
                remove(name.str().c_str());
                runsLeft = true;
            }
        }
        i++;
    }
}

int main() {

    fstream empin; //Open file streams to read and write Employee_p2.csv
    fstream deptin; //Open file streams to read and write Dept_p2.csv

    empin.open("Employee_p2.csv", ios::in);
    deptin.open("Dept_p2.csv", ios::in);

    fstream joinout;
    joinout.open("Join.csv", ios::out | ios::app); //Creating the Join.csv file where we will store our joined results

    // Delete runs when program exits
    atexit(Delete_Runs);
    //TODO: Create sorted runs for Dept and Employee using Sort_Buffer()
    // Read all records
    int num_runs[2] = {0, 0};
    bool reading;
    for (int i = 0; i < 2; i++) {
        reading = true;
        while (reading) {
            // Load buffer
            int j = 0;
            for (; j < buffer_size; j++) {
                if (i == 0)
                    buffers[j] = Grab_Emp_Record(empin);
                else
                    buffers[j] = Grab_Dept_Record(deptin);
                // Less pages than buffer can hold
                if (buffers[j].no_values == -1) {
                    reading = false;
                    break;
                }
            }
            // Nothing in buffer
            if (j == 0)
                break;
            Sort_Buffer(i, j, num_runs[i]++);
        }
    }

    //TODO: Use Merge_Join_Runs() to Join the runs of Dept and Employee relations and generate Join.csv
    Merge_Join_Runs(num_runs);

    //TODO: Please delete the temporary files (runs) after you've joined both Employee_p2.csv and Dept_p2.csv

    return 0;
}