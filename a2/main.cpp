/*
Skeleton code for storage management
*/

#include <string>
#include <ios>
#include <fstream>
#include <vector>
#include <string>
#include <string.h>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <cmath>
#include "classes.h"
using namespace std;

int main(int argc, char* argv[]) {
    // Initialize the Storage Manager Class with the Binary .dat file name we want to create
    StorageManager manager("EmployeeRelation.dat");

    // Assuming the Employee.CSV file is in the same directory, 
    // we want to read from the Employee.csv and write into the new data_file
    manager.createFromFile("Employee.csv");

    // Searching for Employee IDs Using [manager.findAndPrintEmployee(id)]
    /***TO_DO***/
    string input;
    int id;
    int quit = 0;
    while (!quit)
    {
        cout << "Enter employee ID number to search for, or \"quit\" to quit:\n";
        getline(cin, input);
        stringstream str_stream(input); // string stream to test int versus string
        
        // int
        if (str_stream >> id)
            manager.findAndPrintEmployee(id);
        // "quit"
        else if (input == "quit")
        {
            quit = 1;
            cout << "Have a nice day!" << endl;
        }
        // invalid
        else
            cout << "\"" << input << "\" is not a valid input, please try again." << endl;    
    }

    return 0;
}